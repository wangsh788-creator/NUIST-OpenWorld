"""Stereo mix. One linear gain curve is used on every master stem.

Run python -B src/render.py for a clean render. --reuse only accepts
synthesis results whose note data and instrument source hashes match.
"""
import argparse
from scipy.ndimage import maximum_filter1d, uniform_filter1d
from performance import *

MASTER='Cloudbreak'
SECTIONS=[0,8,24,40,48,64,72,80,86,88,90]
LEVEL={'lead':-1.4,'piano':-2.58,'guitar':-2.82,'strings':.79,
       'air':1.21,'bass':-3.56,'drums':-.78}


def energy(x):
    # 48 kHz K weighting and overlapping 400 ms gates.
    a=signal.lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],
                     [1,-1.69065929318241,.73248077421585],x,axis=0)
    b=signal.lfilter([1,-2,1],[1,-1.99004745483398,.99007225036621],a,axis=0)
    block=np.sum(b.reshape(-1,SR//10,2)**2,axis=(1,2))/(SR//10)
    return np.convolve(block,np.ones(4)/4.,mode='valid')


def lufs(block):
    x=block[block>10.**((-70+.691)/10)]
    if not len(x):
        return -99.
    x=x[x>.1*x.mean()]
    return -.691+10*np.log10(max(x.mean(),1.e-10))


def ramp(knots):
    sec,values=np.array(knots).T
    return np.interp(np.arange(LEN),np.round(sec*SR),values).astype('f4')


def prepare(part,name,notes):
    # Headroom beneath key game cues, long releases after the final chord.
    if name=='bass':
        for ev in notes:
            if ev.style!='k':
                continue
            start=round(ev.start*SR)
            t=times(.219)
            part[start:start+len(t)]*=1.-(.21*np.exp(-t/.063))[:,None]
    # Keep the upper hammer transient soft. Distinct players are spread
    # across the room with a mild side lift only above the bass range.
    if name=='lead':
        part=bell(part,836,-1.22,.97)
        part=bell(part,2790,-1.41,.83)
        part=bell(part,3880,-.73,1.07)
        # A faint diffused return behind the last note of each phrase.
        ambience=colour(part,314,3380,2)
        for ch in (0,1):
            offset=round((.118+ch*.021)*SR)
            part[offset:,ch]+=.094*ambience[:-offset,1-ch]
    if name=='guitar':
        part=bell(part,2630,-1.477,.65)
    if name=='drums':
        part=bell(part,1690,-1.54,.826)
        part=bell(part,4910,-1.16,.79)
    if name not in ('bass',):
        side=colour((part[:,0]-part[:,1])*.5,187,0)*np.float32(.288)
        part[:,0]+=side
        part[:,1]-=side
    vol=LEVEL[name]
    if name=='lead':
        ride=[(0,-.6),(7.5,-.31),(9,-.18),(24,.04),(36,-.52),(40,-.87),
              (47,-.7),(48,-.21),(63,.12),(67,-.29),(71,.13),(72,-.28),(85,.02),(90,-.24)]
    elif name=='strings':
        ride=[(0,0),(24,.35),(36,.56),(40,-1.),(45,-.9),(48,0),(67,.02),
              (71,.21),(72,-.73),(86,-.96),(90,-.85)]
    else:
        ride=[(0.,.0),(90.,.0)]
    part*=amp(ramp(ride)+vol)[:,None]
    part=colour(part,30,19500)
    part=bell(part,2550,-1.03,.82)
    # Each instrument keeps its stereo image in the master and the stems.
    return part


def headroom(x,goal):
    env=energy(x)
    trim=goal-lufs(env)
    x=x*np.float32(amp(trim))
    peak=np.max(np.abs(x).reshape(-1,48,2),axis=(1,2))
    peak=maximum_filter1d(peak,7,mode='nearest')
    attenuation=np.minimum(0.,-2.55-db(peak))
    # Anticipate the rare loud attacks and let the whole stereo bus recover
    # smoothly. Shares precisely the same envelope across tracks.
    for i in range(len(attenuation)-2,-1,-1):
        attenuation[i]=min(attenuation[i],attenuation[i+1]*.76)
    for i in range(1,len(attenuation)):
        attenuation[i]=min(attenuation[i],attenuation[i-1]*.984)
    print(f'trim {trim:+.2f} dB   peak reduction {abs(attenuation.min()):.2f} dB',
          f' >0.5 dB for {sum(attenuation<-.5)/1000:.3f} s')
    g=amp(np.interp(np.arange(LEN),np.arange(0,LEN,48),attenuation)+trim).astype('f4')
    return g[:,None]


def finish(parts,events,master=True,draft=False):
    note='Main' if master else 'Underscore'
    # Music without dialogue and an alternate balance for live game sound.
    offset={'lead':-3.7,'piano':-.85,'guitar':-.58,'strings':-.66,
            'bass':-.91,'air':-2.54,'drums':-2.77}
    track=np.zeros((LEN,2),dtype='f4')
    for name,x in parts.items():
        track+=x*(1. if master else np.float32(amp(offset[name])))
    if not master:
        track=bell(track,2120,-1.75,.72)
        # Preserve headroom for the live sport, driving and impact cues.
        bed=ramp([(0.,0.),(45.,0.),(47.94,-1.8),(61.,-1.95),(70.8,-2.32),
                  (72.99,-.51),(76.,0.),(90.,0.)])
        track*=amp(bed)[:,None]
    # 1.20 s decay into exact silence. No clicks at either file boundary.
    ending=ramp([(0,0),(.021,1),(87.72,1),(89.39,0),(90.,0)])
    ending=ending**2*(3.-2*ending)
    common=ending[:,None]
    common=common*headroom(track*common,-18.7 if master else -23.7)
    track*=common
    blocks=energy(track)
    print(f'{note:12} {lufs(blocks):.2f} LUFS   peak {db(abs(track).max()):.2f} dBFS')
    print('sections', [round(float(lufs(blocks[a*10:b*10-3])),2) for a,b in zip(SECTIONS,SECTIONS[1:])])
    assert np.isfinite(track).all() and abs(track).max()<.899
    if draft:
        pcm(HOME/'tmp/listen.wav',track,True,16)
        return
    pcm(HOME/'mix'/f'{MASTER}-{note}.wav',track)
    if master:
        groups={'01-Keys':['lead','piano'],'02-Guitar-Air':['guitar','air'],
                '03-Strings':['strings'],'04-Pulse':['bass','drums']}
        for k,names in groups.items():
            stem=np.sum(np.stack([parts[n] for n in names]),axis=0)*common
            pcm(HOME/'stems'/f'{k}.wav',stem,False)


def main():
    opts=argparse.ArgumentParser()
    opts.add_argument('--draft',action='store_true',help='Render only tmp/listen.wav')
    opts.add_argument('--reuse',action='store_true',help='Reuse verified local synth cache')
    args=opts.parse_args()
    for directory in ('mix','tmp','stems','review'):
        (HOME/directory).mkdir(exist_ok=True)
    events=build()
    parts={}
    for name in ORDER:
        parts[name]=prepare(render_part(name,events,clean=not args.reuse),name,events)
    print('RMS by cue, after track faders')
    for key,x in parts.items():
        print(f'{key:9}', ' '.join(f'{db(rms(x[SR*a:SR*b])):5.1f}' for a,b in zip(SECTIONS,SECTIONS[1:])))
    finish(parts,events,True,args.draft)
    if not args.draft:
        finish(parts,events,False,args.draft)


if __name__=='__main__':
    main()
