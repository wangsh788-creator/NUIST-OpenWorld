"""Compare UE5.9 offline mixer samples with the actual 30 Hz gameplay events."""
import argparse
from pathlib import Path
import re
import numpy as np
from scipy.io import wavfile
from scipy.signal import correlate, resample_poly

root=Path(__file__).resolve().parents[1]
def read(path):
    hz, pcm=wavfile.read(path)
    pcm=pcm.astype(np.float64)/32768.
    return hz, pcm.mean(axis=1) if pcm.ndim>1 else pcm

def check(tag):
    path=root/'.work'/('audio-'+tag)/'mix.wav'
    rate,mix=read(path)
    log=(root/'.work/ue-logs'/('audio-'+tag+'.log')).read_text(encoding='utf-8',errors='replace')
    assert 'AUDIO PROBE DONE' in log and "'NonRealtime'" in log
    assert rate==48000 and abs(len(mix)/rate-590/30)<.016
    events=re.findall(r'AUDIO SYNC (\d+) (\w+)(?: pitch ([.0-9]+))?',log)
    assert {'shutter','next','arrive','door','close','swish','bounce'}.issubset({x[1] for x in events})
    assert sum(name in ('step','step_alt','grass') for _,name,_ in events)>=7
    delays=[]
    def match(frame,name,pitch='1',index=0.,length=.36):
        sr,clip=read(root/'Play/sound'/(name+'.wav'))
        pitch=float(pitch or 1.)
        clip=resample_poly(clip,rate,round(sr*pitch))
        i=round(index*rate)
        cue=clip[i:i+round(length*rate)]
        expected=round((frame-1)*rate/30)+i
        window=round(.095*rate)
        segment=mix[expected-window:expected+window+len(cue)]
        values=correlate(segment,cue,mode='valid',method='fft')
        k=int(np.argmax(values))
        observed=segment[k:k+len(cue)]
        similarity=values[k]/np.sqrt((observed@observed)*(cue@cue)+1.e-16)
        delay=1000.*(k-window)/rate
        print(f'{frame:4}  {name:9} {delay:+6.2f} ms  similarity {similarity:.3f}')
        assert similarity>.10,(name,similarity)
        assert -.5<=delay<=16.,(name,delay)
        delays.append(delay)
    for frame,name,pitch in events:
        match(int(frame),name,pitch,length=.74 if name in ('next','arrive','close','door') else .27)
    # The first announcement is paused for exactly 30 game frames. Verify a
    # later segment at the resumed offset, long before the replacement cue.
    match(36+30,'next',index=1.56,length=.68)
    print(f'{len(delays)} mixer matches. Range {min(delays):.2f}..{max(delays):.2f} ms. Peak {max(abs(mix)):.3f}.')
    assert max(abs(mix))<.995
if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('tag')
    check(parser.parse_args().tag)
