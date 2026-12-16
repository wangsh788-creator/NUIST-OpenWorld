"""Generate original PCM audio for Ningliu Road 219, entirely offline.

Usage:
  python tools/audio_build.py --missing    # generate missing tracks only
  python tools/audio_build.py --check      # validate all files and example mixes
  python tools/audio_build.py car train    # rebuild only selected stems
  python tools/audio_build.py              # rebuild the entire sound set

The five announcements use the locally installed Simplified Chinese voice.
No output is played through the user's speakers. No network access.
"""
import argparse
import base64
import json
import math
from pathlib import Path
import subprocess
import tempfile
import wave
import zlib

import numpy as np
from scipy import signal
from scipy.ndimage import uniform_filter1d

OUT = Path(__file__).resolve().parents[1] / 'Play' / 'sound'
SR = 24_000
TAU = 2 * np.pi
VOICE = 'Microsoft Huihui Desktop'
LINES = {
    'next': '本次列车开往金牛湖，下一站，信息工程大学。',
    'arrive': '信息工程大学站，到了。请带好随身物品，有序下车。',
    'pass': '下一站，卸甲甸。',
    'xie': '卸甲甸站，到了。',
    'return': '下一站，信息工程大学。',
}
LOOPS = {'train', 'campus', 'rain', 'bike', 'car', 'bus', 'music'}
rng = np.random.default_rng(219)

def samples(seconds):
    return round(SR * seconds)

def time(seconds):
    return np.arange(samples(seconds), dtype=np.float64) / SR

def rms(y):
    return np.sqrt(np.mean(y*y))

def db(x):
    return 20 * np.log10(max(float(x), 1.e-10))

def unit(x):
    return x / max(rms(x), 1.e-10)

def gain_db(x):
    return 10.**(x / 20.)

def edge(t, start, end):
    q = np.clip((t-start)/(end-start), 0., 1.)
    return q*q*(3.-2.*q)

def envelope(t, attack, release, hold=0.):
    return edge(t, 0., attack)*np.exp(-np.maximum(t-attack-hold, 0.)/release)

def pan_window(t, start, stop, fade):
    return edge(t, start, start+fade)*edge(t, stop, stop-fade)

def partial(t, hz, phase=0):
    """Phase is in cycles. Periodic loops use whole numbers of cycles."""
    return np.sin(TAU*(hz*t + phase))

def oscillator(freqs):
    return np.sin(TAU * np.cumsum(freqs) / SR)

def put(mix, seconds, src, gain=1.):
    """Place an event on a circular timeline so its tail can cross the seam."""
    start = samples(seconds) % len(mix)
    assert len(src) <= len(mix)
    n = min(len(mix)-start,len(src))
    mix[start:start+n] += gain*src[:n]
    if n < len(src):
        mix[:len(src)-n] += gain*src[n:]

def filter_band(x, lo, hi, periodic=False, order=2):
    if not lo or not hi:
        sos = signal.butter(order, lo or hi, fs=SR, btype='highpass' if lo else 'lowpass', output='sos')
    else:
        sos = signal.butter(order, [lo,hi], fs=SR, btype='bandpass', output='sos')
    if not periodic:
        return signal.sosfilt(sos,x)
    # Re-run the filter over the end of the same loop for a periodic state.
    n = min(len(x), SR)
    return signal.sosfilt(sos,np.r_[x[-n:], x])[n:]

def band(t, lo, hi):
    return unit(filter_band(rng.standard_normal(len(t)),lo,hi,periodic=True))

def room(x, seconds=.38, send=.11, loop=False):
    """Small original synthetic room, with four early and a diffuse late return."""
    impulse_time = time(seconds)
    ir = band(impulse_time,220.,5100.)*np.exp(-impulse_time*6./seconds)*edge(impulse_time,.013,.032)
    ir *= .64/np.linalg.norm(ir)
    for start,gain in ((.0094,.53),(.0196,-.33),(.0296,.317),(.0449,.216)):
        ir[samples(start)] += gain
    wet = signal.fftconvolve(x,ir)
    if loop:
        wet[:len(wet)-len(x)] += wet[len(x):]
    return x + send*wet[:len(x)]

def master(x, target=-18., loop=False):
    """Preserve a little headroom even when a driver changes playback rate."""
    x = np.asarray(x,dtype=float)
    assert np.isfinite(x).all() and rms(x)>1.e-7
    x -= x.mean()
    if not loop:
        n=min(samples(.012),len(x)//2)
        fade=edge(np.arange(n),0,n-1)
        x[:n] *= fade
        x[-n:] *= fade[::-1]
    x *= gain_db(target) / rms(x)
    # Soft knee. Preserve quiet material and transient timing.
    a = np.abs(x)
    return np.sign(x) * (np.minimum(a,.58) + .30*np.tanh(np.maximum(a-.58,0.)/.30))

def load(path):
    with wave.open(str(path),'rb') as wav:
        fs = wav.getframerate()
        assert wav.getsampwidth()==2 and wav.getcomptype()=='NONE'
        y = np.frombuffer(wav.readframes(wav.getnframes()),dtype='<i2') / 32768.
        return y.reshape(-1,wav.getnchannels()), fs

def check(name, path=None):
    y, fs = load(path if path is not None else OUT/(name+'.wav'))
    assert fs==SR and y.shape[1]==1 and len(y)>SR//6
    y=y[:,0]
    loudness,peak=db(rms(y)),db(np.abs(y).max())
    assert -32<loudness<-11 and -25<peak<-.9, (name,loudness,peak)
    assert abs(y.mean())<.002
    # Catch inter-sample overflows that can arise during pitch changes.
    tp = db(np.abs(signal.resample_poly(y, 4, 1, window=('kaiser',9.0))).max())
    assert tp < -.95, (name, tp)
    tag='event'
    if name in LOOPS:
        seam = abs(y[0]-y[-1]) / rms(np.diff(y))
        curvature = abs((y[1]-y[0])-(y[0]-y[-1])) / rms(np.diff(y,2))
        assert seam<7 and curvature<7,(name,seam,curvature)
        tag=f'loop join delta/RMS {seam:4.2f}, curvature/RMS {curvature:4.2f}'
    else:
        assert y[0]==0 and y[-1]==0
    print(f'{name:>9}.wav  {len(y)/SR:5.2f}s  {loudness:5.1f} dB RMS  {peak:5.1f} dB peak  {tag}')

def save(name, x, target):
    x = master(x,target,loop=name in LOOPS)
    pcm = np.rint(x*32767).astype('<i2')
    tmp=OUT/(name+'.building')
    with wave.open(str(tmp),'wb') as wav:
        wav.setnchannels(1)
        wav.setsampwidth(2)
        wav.setframerate(SR)
        wav.writeframes(pcm.tobytes())
    check(name, tmp)
    tmp.replace(OUT/(name+'.wav'))

def bell(freq, length=.77, decay=.165):
    t=time(length)
    y=np.zeros_like(t)
    for ratio,vol,rel in ((1.,1.,1.),(2.0015,.17,.47),(2.976,.083,.28),(4.135,.016,.25)):
        y += vol * partial(t,freq*ratio) * envelope(t,.007,rel*decay)
    return y*edge(t,length,length-.047)

def speech(name):
    # Force the local desktop SAPI engine. No SSML, Web Speech or cloud voices.
    with tempfile.TemporaryDirectory(dir=OUT) as folder:
        raw = Path(folder)/'utterance.wav'
        spec = {'message':LINES[name], 'voice':VOICE, 'path':str(raw)}
        args = base64.b64encode(json.dumps(spec,ensure_ascii=False).encode()).decode('ascii')
        commands = r"""
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Speech
$spec = [System.Text.Encoding]::UTF8.GetString([System.Convert]::FromBase64String('__ARGS__')) | ConvertFrom-Json
$voice = New-Object -TypeName System.Speech.Synthesis.SpeechSynthesizer
try {
  $voice.SelectVoice($spec.voice)
  if ($voice.Voice.Name -ne $spec.voice) { throw 'The requested local voice is unavailable' }
  $voice.Rate = 0
  $voice.Volume = 94
  $voice.SetOutputToWaveFile($spec.path)
  $voice.Speak($spec.message)
  $voice.SetOutputToNull()
} finally {
  $voice.Dispose()
}
""".replace('__ARGS__',args)
        subprocess.run(['powershell.exe','-NoProfile','-NonInteractive','-Command',commands],
                       check=True, creationflags=getattr(subprocess,'CREATE_NO_WINDOW',0))
        y, rate = load(raw)
    y=y.mean(1)
    if rate!=SR:
        divisor=math.gcd(rate,SR)
        y=signal.resample_poly(y,SR//divisor,rate//divisor)
    # Cut the variable lead and release time generated by Windows Speech.
    active = np.flatnonzero(np.abs(y)>.008*np.max(np.abs(y)))
    y=y[max(0,active[0]-samples(.035)):active[-1]+samples(.085)]
    y=filter_band(y,148.,7170.,order=3)
    y += .21*filter_band(y,1240.,3740.)
    power=np.maximum(uniform_filter1d(y*y,size=samples(.064)),1.e-10)
    y *= np.power(power+.11*rms(y)**2,-.24)
    y=np.tanh(.322*unit(y))
    lead=.681 if name in ('next','return','pass') else .038
    mix=np.zeros(samples(lead+.245)+len(y))
    put(mix,lead,y)
    if lead>.2:
        put(mix,.034,bell(659.255),.328)
        put(mix,.216,bell(987.767),.267)
    return room(mix,.21,.14)

def cycle(t, hz, phase=0.):
    """Periodic sine, with phase modulation in cycles. No crossfade needed."""
    period = len(t)/SR
    return partial(t, round(hz*period)/period, phase)


def constant_variation(t, rate):
    """Slow smooth periodic variation with no LFO reset."""
    period = len(t)/SR
    reps = max(1,round(rate * period))
    pts = rng.uniform(-1.,1.,reps)
    s = t * reps / period
    i = s.astype(np.int64)
    return pts[i%reps] + (pts[(i+1)%reps]-pts[i%reps]) * edge(s-i,0.,1.)


def transient(length,lo,hi,decay,attack=.002):
    t=time(length)
    return band(t,lo,hi)*envelope(t,attack,decay)*edge(t,length,length-.014)


def thump(root, length=.25, weight=.08):
    """Contact impulse with decaying, pitch-dropping modal resonances."""
    t=time(length)
    return ((oscillator(root*(1.+.55*np.exp(-t/.012))) + .38*partial(t,root*1.83))
            *envelope(t,.0023,weight)*edge(t,length,length-.026))


def door_shuttle(closing=False):
    onset=.84 if closing else .25
    t=time(onset+1.61)
    mix=np.zeros_like(t)
    if not closing:
        put(mix,.01,bell(698.456),.44)
        put(mix,.147,bell(932.328),.37)
    else:
        for start in (.012,.239,.466,.693):
            pulse=time(.172)
            note=(partial(pulse,962.)+.128*partial(pulse,1924.)) * \
                edge(pulse,.002,.012)*edge(pulse,.14,.117)
            put(mix,start,note,.24)
    put(mix,onset-.067,thump(153.),.55)
    put(mix,onset-.086,transient(.51,1230,6240,.105,.021),.21)
    s=t-onset
    glide=edge(s,0.,.236)*edge(s,1.204,.948)
    wheel=oscillator((68.+94.*glide + 2.7*partial(t,7.3))*3.8)
    mix += glide*(.067*wheel+.10*band(t,404.,1520.)+.155*band(t,73.,490.))
    mix += .054*band(t,1460.,5400.)*glide*(.82+.18*partial(t,28.))
    put(mix,onset+1.16,thump(94.,weight=.049),.71 if closing else .44)
    put(mix,onset+1.177,transient(.19,402.,3310.,.022),.33)
    put(mix,onset+1.235,thump(177.,weight=.032),.49)
    if closing:
        put(mix,onset+1.284,transient(.187,1630.,5832.,.021),.29)
    return room(mix,.27,.195)


def train():
    t=time(16.)
    speed=constant_variation(t,.51)
    rumble=.51*band(t,39.,108.)+.435*band(t,111.,258.)+.255*band(t,245.,523.)
    mix=rumble*(1.+.13*speed)
    mix+=.24*band(t,530.,1140.)+.124*band(t,1170.,3240.)+.065*band(t,3100.,6900.)
    mix+=.17*band(t,179.,186.)+.16*band(t,64.,70.)
    for signal_hz, strength in [(83.5,.185),(167.,.19),(339.,.083),(517.,.056),(835.,.059)]:
        phase=.18*cycle(t,.43)+.04*constant_variation(t,11.)
        mix+=strength*cycle(t,signal_hz,phase)*(1.+.26*constant_variation(t,1.7))
    for distance in [0.,2.98,5.11,8.96,13.24,15.32]:
        gain=rng.uniform(.49,.95)
        for k in [0.,.146,.855,1.001]:
            stamp=distance+k
            g=gain*rng.uniform(.61,1.)
            put(mix,stamp,thump(rng.uniform(61.,76.),.368,.097),g*1.31)
            put(mix,stamp,transient(.283,109.,834.,.056,.009),g*.574)
            put(mix,stamp+.01,transient(.179,891.,3980.,.027,.004),g*.226)
    for stamp in [4.45,12.68]:
        # Two short sections of higher wheel noise.
        curve=time(1.48)
        motor=oscillator(1320.+22.*partial(curve,.72)+3.*band(curve,.6,8.))
        squeal=.028*motor+.051*band(curve,1240.,1552.)+.115*band(curve,280.,2298.)
        put(mix,stamp,squeal*pan_window(curve,0.,1.46,.481),1.)
    return room(mix,.198,.217,loop=True)


def vehicle(name):
    """Reference pitch at light throttle. The game shifts this by wheel speed."""
    t=time(6.)
    body=.17*band(t,55.,145.)+.12*band(t,146.,373.)
    tyres=.062*band(t,381.,1490.)+.027*band(t,1300.,3850.)
    low=constant_variation(t,.83)
    wobble=.021*cycle(t,2.2)+.016*constant_variation(t,7.7)+.005*cycle(t,9.8)
    if name=='car':
        # Four-stroke inline four. Vary each cylinder slightly over two turns.
        root=18.      # 2160 RPM
        mix=body+tyres
        orders=((2,.125),(3,.071),(4,.612),(5,.073),(6,.114),(7,.036),
                (8,.242),(10,.046),(12,.143),(14,.041),(16,.092),(20,.063),
                (24,.053),(28,.036),(32,.031),(40,.024),(48,.011))
        for h,strength in orders:
            mix += strength * cycle(t,root*h,rng.random()+h*wobble/4.)
        pulses=((1.+cycle(t,root*4.,wobble))*.5)**3
        mix += pulses*(.296*band(t,154.,458.)+.12*band(t,461.,1789.))
        mix += .041*cycle(t,1332.,.053*low)
        mix = np.tanh(mix*1.09)
    else:
        bike = name=='bike'
        mix=(body*.37+tyres*.88) if bike else body*1.22+tyres*.80
        root=48. if bike else 41.
        orders = ((1,.034),(2,.049),(4,.062),(6,.038),(8,.025),(12,.021),
                  (16,.011),(24,.008),(48,.004)) if bike else \
                 ((1,.056),(2,.122),(3,.088),(4,.107),(6,.064),(9,.049),
                  (12,.049),(16,.053),(18,.038),(24,.031),(32,.018),(48,.006))
        for h,strength in orders:
            mix+=strength * cycle(t,root*h,rng.random()+h*wobble/5.)
        if bike:
            mix+=.061*band(t,761.,3570.)*(.76+.14*cycle(t,2.8))
            mix+=.015*cycle(t,1160.,cycle(t,55.)*.034)
        else:
            mix+=.105*band(t,256.,622.)+.057*band(t,490.,1383.)
            mix+=.063*band(t,81.,96.) * (1.+.27*cycle(t,1.42))
    return mix*(1.+low*.068)


def ignition():
    t=time(1.74)
    rpm=(5.+2.*partial(t,3.1))*(1.-edge(t,.348,.488)) \
         +edge(t,.338,.641)*(46.-18.*edge(t,.641,1.47))
    mix=np.zeros_like(t)
    put(mix,.01,thump(119.),.41)
    put(mix,.035,transient(.192,641.,4231.,.044),.19)
    starter=oscillator(rpm*55.)*.059+band(t,54.,310.)*.183
    mix+=starter*pan_window(t,.079,.519,.066)
    for h,v in [(1.,.109),(2.,.53),(3.,.096),(4.,.24),(6.,.1),(8.,.05),(10.,.026)]:
        mix+=oscillator(h*rpm)*v*edge(t,.315,.52)
    mix+=(.135*band(t,70.,302.)+.064*band(t,330.,1561.))*edge(t,.303,.521)
    return np.tanh(mix)*edge(t,1.718,1.213)


def car_latch():
    mix=time(.614)*0.
    put(mix,.014,transient(.181,663.,4350.,.052),.23)
    put(mix,.045,thump(211.,.23,.038),.43)
    put(mix,.179,transient(.342,53.,282.,.083),.42)
    put(mix,.209,thump(77.,.373,.093),1.04)
    put(mix,.222,transient(.222,488.,2650.,.038),.36)
    put(mix,.246,thump(147.,.266,.057),.47)
    return room(mix,.188,.104)


def horn():
    t=time(.618)
    mix=np.zeros_like(t)
    for hz,amp in [(410.,1.),(512.,.8)]:
        phase=.051*partial(t,8.)+.13*edge(t,0.,.029)-.21*edge(t,.28,.374)
        for h in range(1,10):
            mix+=amp*partial(t,hz*h,phase*h+.234*h)/(h**1.05)
    mix=np.tanh(.87*mix)*pan_window(t,.014,.374,.042)
    return room(mix,.31,.193)

def call_bird(glide, length, pitch):
    """Breathy pitch sweep with independent micro-vibrato for each syllable."""
    t=time(length)
    knots=np.linspace(0.,length,len(glide))
    f=pitch*np.interp(t,knots,glide)
    f+=21.*partial(t,rng.uniform(9.,16.))+9.*band(t,14.,65.)
    phase=np.cumsum(f)/SR
    chirp=np.sin(TAU*phase)+.145*np.sin(2*TAU*phase)+.038*band(t,1900.,5640.)
    return chirp*pan_window(t,0.,length,min(.024,length*.32))*(.875+.125*partial(t,28.))


def campus():
    t=time(28.)
    distant=.21*band(t,70.,163.)+.096*band(t,139.,465.)+.078*band(t,497.,1130.)
    leaves=.091*band(t,470.,1530.)+.053*band(t,1420.,4150.)+.021*band(t,3480.,7260.)
    gusts=1.+.44*constant_variation(t,.35)+.18*constant_variation(t,1.76)
    high=(1.+.16*constant_variation(t,3.72)+.14*constant_variation(t,6.78))
    mix=distant*(1.+.14*constant_variation(t,.338))+leaves*gusts*high
    # Low distant motor with Doppler, below the birds and broad leaf wash.
    pass_t=time(8.76)
    p=(pass_t-4.42)/1.77
    freq=116.*(1.-.052*p/np.sqrt(1.+p*p))
    pass_by=.108*oscillator(freq)+.055*oscillator(2.*freq)+.071*band(pass_t,139.,853.)
    put(mix,9.25,pass_by/(1.+p*p)*pan_window(pass_t,.0,8.76,.79))
    phrases=[
        ((.0,.19,(1860.,2030.,2940.,2800.,2110.)),
         (.244,.102,(2360.,2690.,2280.,2260.)),
         (.415,.17,(1670.,2200.,3030.,2590.,2260.))),
        ((.0,.174,(3100.,2860.,2260.,2100.)),
         (.238,.112,(2720.,3390.,3540.,2970.)),
         (.415,.188,(2620.,2890.,2830.,2050.))),
        ((.0,.18,(2230.,2430.,2150.,1720.)),
         (.272,.14,(2270.,2650.,2530.,2180.)),
         (.475,.179,(1990.,2220.,2030.,1440.)),
         (.728,.089,(1880.,2150.,2050.,1670.))),
        ((.0,.081,(3610.,3980.,3130.)),
         (.138,.103,(3150.,4100.,3790.)),
         (.269,.079,(3060.,3930.,3370.))),
    ]
    for start,phrase,pitch,gain in [
        (.85,2,.91,.206),(2.09,2,.935,.137),(4.82,1,.82,.119),
        (7.55,0,1.045,.164),(8.53,3,.87,.079),(10.11,0,1.022,.139),
        (14.18,3,.84,.101),(17.46,1,.87,.129),(18.81,2,1.02,.238),
        (20.06,2,1.028,.159),(22.37,3,.85,.108),(26.37,0,1.064,.169)]:
        for onset,duration,glide in phrases[phrase]:
            y=call_bird(glide,duration,pitch*rng.uniform(.956,1.045))
            put(mix,start+onset,y,gain*rng.uniform(.8,1.05))
            put(mix,start+onset+.079,y,.124*gain)
    # Barely audible flutter in a nearby canopy.
    for onset in (3.6,12.5,24.25):
        for j in range(13):
            put(mix,onset+rng.uniform(.0,.87),transient(.21,1240.,5260.,.041,.008),rng.uniform(.012,.052))
    return room(mix,.485,.061,loop=True)


def rain():
    t=time(18.)
    gust=constant_variation(t,.314)
    wash=.145*band(t,69.,258.)+.235*band(t,320.,1220.)+.226*band(t,1200.,3820.)
    fine=.192*band(t,3290.,7540.)+.068*band(t,7310.,9620.)
    mix=wash*(1.+.146*gust)+fine*(1.+.14*gust+.082*constant_variation(t,2.87))
    # Non-uniform shot noise through a bank of impact resonators: leaves, roofs, asphalt.
    for low,high,rate,gain in [
        (330.,1630.,1020.,.067),(1300.,2680.,2170.,.093),
        (2010.,3870.,1340.,.105),(3520.,7560.,1818.,.099),
        (205.,680.,610.,.062)]:
        impulses=np.zeros_like(t)
        indices=rng.integers(0,len(t),round(rate*18.))
        impulses[indices]=rng.normal(size=len(indices))
        mix+=gain*unit(filter_band(impulses,low,high,periodic=True))
    for i in range(280):
        stamp=rng.uniform(0.,18.)
        low=rng.uniform(220.,1830.)
        y=transient(.138,low,low*2.61,rng.uniform(.006,.024),rng.uniform(.001,.003))
        put(mix,stamp,y,rng.uniform(.148,.51))
    dript=time(.139)
    for i in range(41):
        f=rng.uniform(538.,1590.)*(1.+.385*edge(dript,.0,.024))
        droplet=oscillator(f)*envelope(dript,.0023,.014)*edge(dript,.139,.08)
        put(mix,rng.uniform(0.,18.),droplet,rng.uniform(.188,.68))
    return mix


def footstep(floor='road'):
    """One step with separated heel, grit, and ball-of-foot transients."""
    soft=floor=='grass'
    mix=np.zeros(samples(.352))
    put(mix,.011,transient(.205,62.,227.,.044,.009),.43 if not soft else .211)
    put(mix,.014,thump(rng.uniform(81.,105.),.136,.036),.41 if not soft else .22)
    put(mix,.022,transient(.133,424.,1990.,.018,.003),.196)
    put(mix,.061,transient(.214,75.,345.,.052,.009),.403)
    put(mix,.091,transient(.167,738.,2864.,.022,.003),.114)
    put(mix,.016,transient(.263,1500.,5760.,.093,.022),.069 if not soft else .134)
    put(mix,.116,transient(.171,359.,1100.,.036,.009),.091)
    for i in range(27 if soft else 13):
        s=rng.uniform(.012,.193)
        put(mix,s,transient(.059,1540.,5630.,.011,.0018),rng.uniform(.023,.089))
    return room(mix,.151,.068 if soft else .162)


def splash():
    t=time(.817)
    mix=np.zeros_like(t)
    put(mix,.019,thump(61.,.321,.055),.582)
    put(mix,.021,transient(.387,79.,459.,.079,.019),.557)
    put(mix,.022,transient(.558,326.,2150.,.151,.05),.314)
    put(mix,.041,transient(.711,1360.,5540.,.188,.053),.29)
    for i in range(84):
        drop=time(.126)
        freq=rng.uniform(301.,2440.)
        f=freq*(1.+rng.uniform(.1,.93)*edge(drop,0.,.031))
        bubble=oscillator(f)*envelope(drop,.0017,rng.uniform(.009,.021))
        start=.08+.55*rng.random()**1.76
        put(mix,start,bubble*edge(drop,.12,.094),rng.uniform(.083,.42)*(1.-start))
    return room(mix,.336,.094)


def message():
    mix=np.zeros(samples(.813))
    put(mix,.015,bell(830.609,.611,.098),.76)
    put(mix,.126,bell(1244.508,.639,.113),.65)
    return room(mix,.226,.125)


def shutter():
    mix=np.zeros(samples(.364))
    for when,hz,vol in [(.017,470.,.348),(.035,824.,.131),(.087,290.,.434),
                         (.111,340.,.289),(.147,467.,.135)]:
        put(mix,when,transient(.13,560.,6450.,.0094,.001),vol)
        put(mix,when+.001,thump(hz,.103,.016),vol*.762)
    put(mix,.028,transient(.169,1100.,4630.,.044,.006),.154)
    return room(mix,.143,.097)


def clock_bell():
    # A single large bronze chime. Keep the tail uncut even for hourly repetitions.
    t=time(6.25)
    mix=np.zeros_like(t)
    for mult,strength,tau in [(.497,.329,1.64),(1.,.708,1.46),(1.204,.342,.99),
                              (1.504,.196,.79),(2.015,.743,.981),(2.677,.327,.621),
                              (3.010,.167,.767),(3.653,.239,.497),(4.39,.119,.32),
                              (5.48,.087,.294),(6.098,.068,.138),(8.771,.041,.101)]:
        f=293.665*mult
        mod=.77+.23*partial(t,rng.uniform(.81,2.3),rng.random())
        mix+=strength*partial(t,f,rng.random())*envelope(t,.007,tau)*mod
    put(mix,.006,transient(.263,540.,4620.,.032,.002),.136)
    return room(mix,1.88,.54)*edge(t,6.22,5.75)

def midi(key):
    return 440.*2.**((key-69)/12.)


def felt(key, hold, upper=False):
    """Damped electric piano with a short tine attack and two detuned strings."""
    hz=midi(key)
    t=time(hold+1.31)
    life=.88*(440./hz)**.259
    stretch=.000073*(hz/440.)**.6
    detune=rng.uniform(.00083,.00154)
    dry=np.zeros_like(t)
    harmonics=[1.,.325,.264,.132,.081,.061,.024,.011]
    if upper:
        harmonics=[1.,.156,.105,.074,.048,.025,.019]
    for i,amp in enumerate(harmonics,1):
        freq=hz*i*np.sqrt(1.+stretch*i*i)
        if freq>9300.: break
        tone=partial(t,freq)+.48*partial(t,freq*(1.+detune),.037)
        dry+=tone*amp*envelope(t,.008,life/(i**.84))
    dry+=.042*band(t,540.,4060.)*envelope(t,.003,.014)
    if upper:
        dry+=.077*partial(t,hz*2.986)*envelope(t,.007,.044)
    return dry*(.817 if hz>600. else 1.)*envelope(t,.006,.221,hold)*edge(t,t[-1],t[-1]-.176)


def muted(key, hold):
    """Short nylon pluck with string inharmonicity and a quiet pick noise."""
    hz=midi(key)
    t=time(hold+.187)
    tone=np.zeros_like(t)
    for i in range(1,16):
        freq=hz*i*(1.+.000041*i*i)
        if freq>9100.:break
        inv=i**1.31
        v=math.sin(math.pi*.294*i)/inv
        phase=.002*i*(1.-np.exp(-t/.011))
        tone+=v*partial(t,freq,phase)*envelope(t,.003,.449/(i**.75))
    tone+=.064*band(t,830.,4360.)*envelope(t,.0015,.009)
    return tone*envelope(t,.002,.041,hold)*edge(t,t[-1],t[-1]-.034)


def low_note(key, duration):
    hz=midi(key)
    t=time(duration+.263)
    note=oscillator(hz*(1.+.026*np.exp(-t/.021)))
    note+=.36*partial(t,hz*2.)*np.exp(-t*2.3)+.139*partial(t,hz*3.)*np.exp(-t*4.9)
    return np.tanh(note)*envelope(t,.017,.886)*envelope(t,.011,.051,duration)*edge(t,t[-1],t[-1]-.064)


def bowed(key, duration):
    hz=midi(key)
    t=time(duration+1.321)
    out=np.zeros_like(t)
    vib=.018*partial(t,rng.uniform(3.3,4.2))
    for j,detune in enumerate([-.0023,-.0008,.0012,.0026]):
        base=hz*(1.+detune)
        phase=rng.random()+vib+ .023*partial(t,rng.uniform(.67,1.19))
        for i,amp in enumerate([1.,.272,.106,.057],1):
            out+=amp*partial(t,base*i,phase*i)
    return out*.242*edge(t,.017,.991)*edge(t,duration+1.301,duration-.311)


def percussion(track, beat, bar, energy):
    """Sparse brushed rim, felt kick, and syncopated seed shaker."""
    if energy<=0.:return
    start=4*beat*bar
    for p,v in [(0.,.181),(2.5,.126)]:
        tk=time(.442)
        kick=oscillator(51.+79.*np.exp(-tk/.032))*envelope(tk,.006,.104)
        put(track,start+p*beat,kick*edge(tk,.442,.376),energy*v)
    for p,v in [(1.01,.045),(3.014,.052)]:
        i=time(.261)
        rim=.52*band(i,1080.,5430.)*envelope(i,.004,.045)
        rim+=partial(i,719.)*envelope(i,.002,.027)+.42*partial(i,1763.)*envelope(i,.002,.016)
        put(track,start+p*beat,rim*edge(i,.261,.201),v*energy)
    for j in range(8):
        p=j*.5+(j%2)*.027
        shake=transient(.151,3670.,7650.,.026,.008)
        put(track,start+p*beat+rng.uniform(-.008,.008),shake,
            (.011 if j%2==0 else .022)*rng.uniform(.851,1.07)*energy)


def music():
    """Original 24-bar instrumental 'Sixteen Thirty-Two', 80 bpm, 4/4."""
    beat=.75
    # Bass and four upper voices, written for the moving S8 opening.
    progression=[
        (38,54,57,61,64), (37,52,57,61,66), (35,50,54,57,61), (40,52,57,59,64),
        (31,50,54,59,62), (30,50,57,62,64), (40,52,55,59,66), (33,52,55,59,62),
        (31,54,57,59,62), (30,50,57,61,64), (40,50,55,59,64), (33,52,57,61,64),
        (35,54,57,61,62), (33,52,57,59,64), (31,50,55,59,64), (33,52,55,57,62),
        (30,50,57,61,64), (31,54,57,59,62), (35,50,54,57,61), (33,52,57,59,64),
        (40,50,55,59,66), (31,50,54,59,62), (30,50,57,62,64), (33,52,55,59,62),
    ]
    # Each tuple holds offset in beats, pitch and held beats. Phrases breathe
    # through the bar lines, with a two-bar answer on the upper register.
    melody=[
        [(0.,69,1.), (1.53,73,.42), (2.,76,.83), (3.27,74,.47)],
        [(.53,69,1.1), (2.,66,1.48)],
        [(0.,62,.78), (1.,66,.42), (1.52,71,1.44), (3.26,73,.46)],
        [(0.,69,1.65), (2.51,64,.92)],
        [(.04,66,.72), (1.01,67,.42), (1.53,69,.78), (2.77,71,1.36)],
        [(.54,69,1.31), (2.52,66,.59), (3.25,64,.47)],
        [(.0,62,.78), (1.,64,.82), (2.,66,1.4)],
        [(.02,64,2.), (3.,69,.44), (3.52,71,.37)],
        [(0.,74,.93), (1.52,78,1.38), (3.04,76,.71)],
        [(.0,73,.95), (1.22,74,.73), (2.55,69,1.41)],
        [(.24,67,.62), (1.,71,.92), (2.52,74,.77), (3.49,76,.36)],
        [(0.,73,1.52), (2.,69,.76), (3.28,66,.48)],
        [(0.,71,.8), (1.,73,.44), (1.53,74,1.31), (3.21,78,.69)],
        [(0.,76,1.56), (2.,73,.42), (2.57,69,1.02)],
        [(.19,71,.65), (1.,69,.4), (1.51,67,1.21), (3.,66,.76)],
        [(0.,64,1.86), (2.51,62,.54), (3.21,64,.49)],
        [(.01,66,1.), (1.55,69,.57), (2.51,74,.81), (3.49,73,.31)],
        [(.0,71,1.7), (2.18,69,.56), (3.,66,.71)],
        [(.0,62,.91), (1.51,66,.49), (2.,71,1.), (3.51,73,.33)],
        [(.0,69,1.73), (2.51,64,1.)],
        [(.03,67,1.), (1.51,71,.6), (2.53,74,1.2)],
        [(.02,69,1.1), (1.53,66,.81), (3.22,64,.48)],
        [(.0,62,1.52), (2.24,66,.51), (3.05,64,.72)],
        [(.0,62,1.69), (2.04,64,1.46)],
    ]
    assert len(melody)==len(progression)
    count=samples(len(progression)*4*beat)
    lead,accomp,pad,pluck,drums=(np.zeros(count) for _ in range(5))
    for bar,(bass,*notes) in enumerate(progression):
        start=bar*4.*beat
        energy=(0. if bar<4 or bar>=22 else .62 if bar<8 or bar>=20 else 1.)
        for i,(offset,note,hold) in enumerate(melody[bar]):
            speed=rng.uniform(.91,1.02)*(.79 if hold<.65 else 1.)
            stamp=start+offset*beat+rng.uniform(-.008,.007)
            put(lead,stamp,felt(note,hold*beat,True),speed*.24)
        put(accomp,start+.018,low_note(bass,1.961),.341)
        if energy>.5:
            put(accomp,start+2.52*beat,low_note(bass+12,.69),.182)
        for j,n in enumerate(notes):
            put(accomp,start+j*.021,felt(n,2.15),.076 if j<2 else .062)
            if j>0:
                put(pad,start-.321,bowed(n,2.82),.104 if energy else .065)
        if bar in [3,7,11,15,19,23]:
            order=[(1.,0),(1.52,1),(2.,2),(2.54,3),(3.21,1),(3.56,0)]
        else:
            order=[(.51,1),(1.,2),(1.53,3),(2.02,2),(2.53,1),(3.03,2),(3.53,0)]
        for pos,j in order:
            put(pluck,start+pos*beat+rng.uniform(-.009,.009),muted(notes[j],.317),
                (.112 if energy>.5 else .076)*rng.uniform(.83,1.04))
        percussion(drums,beat,bar,energy)
    # A filtered dotted-eighth delay and a diffuse tail both wrap around the
    # musical phrase. This keeps the loop continuous at the first downbeat.
    lead+=.15*np.roll(filter_band(lead,380.,2940.,periodic=True),samples(beat*.75))
    keyboard=room(lead+accomp+pluck,1.92,.398,loop=True)
    backing=room(pad,2.32,.537,loop=True)
    mix=keyboard+backing+drums
    mix=filter_band(mix,35.,9390.,periodic=True)
    return np.tanh(1.12*mix)

def action_fx(name):
    """Short mono Foley events synthesized for the campus and sports hall."""
    if name=='swing':
        t=time(.254)
        return (band(t,270,690)*pan_window(t,.0,.171,.074)
               +.42*band(t,830,2450)*pan_window(t,.035,.23,.093)
               +.16*band(t,3600,5700)*pan_window(t,.046,.164,.05))
    if name in ('touch','guard'):
        soft=name=='guard'
        t=time(.31)
        y=thump(181. if soft else 108.,.31,.041)
        y+=transient(.31,137 if soft else 70,822,.036)*.47
        y+=transient(.31,680,5270,.021,.0007)*(.42 if soft else .20)
        put(y,.031,transient(.14,816,1580,.015),.14 if soft else .046)
        return room(y,.18,.067)
    if name=='stamp':
        y=time(.46)*0.
        for at,f,vol in ((.0,491.,.21),(.083,140.,1.),(.111,315.,.55),(.208,698.,.14)):
            put(y,at,thump(f,.176,.036)+.67*transient(.176,700,5900,.012),vol)
        return room(y,.247,.061)
    if name=='bounce':
        t=time(.42)
        y=.73*thump(95.,.42,.055)+.48*thump(157.,.42,.066)
        y+=(.25*partial(t,536.)+.22*partial(t,313.))*envelope(t,.0021,.046)
        y+=transient(.42,350.,1120.,.023,.00068)*.44
        y+=transient(.42,1870.,4860.,.012)*.26
        return room(y,.35,.24)
    t=time(.528)
    y=band(t,760.,1360.)*pan_window(t,.009,.218,.077)*.42
    for i in range(45):
        put(y,.033+.304*rng.beta(1.8,3.51),transient(.139,1500.,6850.,rng.uniform(.007,.021)),rng.uniform(.14,.33))
    return room(y,.32,.135)


def impact_fx(kind):
    """Contact sounds, synthesized with separate normal and tangent components."""
    if kind=='scuff':
        t=time(.56)
        rough=band(t,180.,750.)*.62+band(t,870.,4260.)*.44
        tremolo=np.maximum(.08,.7+.22*partial(t,32.)+.22*band(t,18.,62.))
        return rough*tremolo*envelope(t,.012,.083,.066)*edge(t,.51,.42)
    length=.74
    t=time(length)
    if kind=='timber':
        modes=[(145.,.056,1.),(327.,.035,.68),(719.,.019,.26),(1221.,.015,.1)]
        y=.26*transient(length,244.,4270.,.025,.0008)
        for at in rng.uniform(.082,.499,24):
            put(y,at,transient(.14,1600.,7390.,rng.uniform(.006,.022)),rng.uniform(.033,.101))
    elif kind=='panel':
        modes=[(87.,.11,.63),(234.,.098,.63),(367.,.094,.28),(636.,.168,.16),(1365.,.107,.14)]
        y=.37*transient(length,680.,3260.,.021,.0008)
        for at,pitch,vol in [(.018,493.,.36),(.053,655.,.18),(.091,519.,.24),(.173,318.,.131)]:
            put(y,at,thump(pitch,.183,.028)+.47*transient(.183,1220.,7240.,.021),vol)
    else:
        modes=[(72.,.093,1.),(126.,.071,.54),(187.,.042,.41),(261.,.021,.35)]
        y=.48*transient(length,125.,1990.,.031,.00083)
        y+=.32*transient(length,2640.,7810.,.014,.0011)
        for at in rng.uniform(.017,.28,13):
            put(y,at,transient(.105,400,4200,.009),rng.uniform(.055,.143))
    for freq,decay,level in modes:
        y+=level*oscillator(freq*(1.+.31*np.exp(-t/.008)))*envelope(t,.0016,decay)
    return room(y,.22,.083)*edge(t,length,length-.064)


EFFECTS = {
    **{key:(lambda key=key:impact_fx(key),-23. if key=='scuff' else -21.5)
       for key in ['scuff','timber','panel','masonry']},
    **{key:(lambda key=key:action_fx(key),-21. if key!='swing' else -24.)
       for key in ['swing','touch','guard','stamp','bounce','swish']},
    'music': (music, -20.0),
    'campus': (campus, -24.0),
    'rain': (rain, -24.0),
    'step': (footstep, -21.0),
    'step_alt': (footstep, -21.0),
    'grass': (lambda: footstep('grass'), -21.5),
    'message': (message, -23.0),
    'shutter': (shutter, -21.5),
    'bell': (clock_bell, -23.0),
    'splash': (splash, -21.0),
    'train': (train, -21.0),
    'door': (door_shuttle, -19.0),
    'close': (lambda: door_shuttle(True), -19.0),
    'car': (lambda: vehicle('car'), -21.0),
    'bike': (lambda: vehicle('bike'), -23.0),
    'bus': (lambda: vehicle('bus'), -21.0),
    'start': (ignition, -20.0),
    'latch': (car_latch, -20.0),
    'horn': (horn, -20.0),
}

def verify_mixes():
    """Reference gains for three offline composite scenes, without writing or playing them."""
    bank={f.stem:load(f)[0][:,0] for f in (OUT/(name+'.wav') for name in [*LINES,*EFFECTS])}
    def mix_check(name,duration,layers):
        mix=np.zeros(samples(duration))
        for track,onset,volume in layers:
            y=bank[track]
            if track in LOOPS:
                start=samples(onset)
                mix[start:]+=np.resize(y,len(mix)-start)*volume
            else:
                assert onset*SR+len(y)<=len(mix)
                put(mix,onset,y,volume)
        tp=db(np.max(np.abs(signal.resample_poly(mix,4,1,window=('kaiser',9.0)))))
        assert tp < -1., (name,tp)
        print(f'{name:>12}  {db(rms(mix)):.2f} dB RMS  {tp:.2f} dB TP (4x)')
    mix_check('train mix',26.,[('next',.2,.79),('arrive',8.,.79),('door',9.5,.46),
        ('close',21.,.5),('train',0.,.55),('music',0.,.18)])
    mix_check('campus mix',13.,[('campus',0.,.66),('music',0.,.26),('bell',1.,.42),
        ('step',2.,.59),('step_alt',2.39,.59),('grass',3.013,.54),('message',6.39,.58),
        ('shutter',7.33,.45)])
    mix_check('car mix',12.,[('latch',.13,.62),('start',.5,.58),('car',1.31,.67),
        ('rain',0.,.41),('horn',6.95,.44),('music',0.,.31),('splash',7.1,.57)])


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('tracks',nargs='*',help='File stems to process. With none given rebuild all.')
    method=parser.add_mutually_exclusive_group()
    method.add_argument('--check',action='store_true',help='Only inspect existing audio files.')
    method.add_argument('--missing',action='store_true',help='Retain existing audio files.')
    options=parser.parse_args()
    names=options.tracks or [*LINES,*EFFECTS]
    OUT.mkdir(exist_ok=True,parents=True)
    global rng
    for name in names:
        if name not in LINES and name not in EFFECTS:
            parser.error('Unknown stem '+name)
        if options.check or (options.missing and (OUT/(name+'.wav')).is_file()):
            check(name)
            continue
        rng=np.random.default_rng(zlib.crc32(name.encode('ascii'),219))
        if name in LINES:
            save(name,speech(name),-16.)
        else:
            fn,target=EFFECTS[name]
            save(name,fn(),target)
    if options.check and not options.tracks:
        verify_mixes()
    print('PCM 24 kHz mono, 16-bit, {:.2f} MiB'.format(sum((OUT/(s+'.wav')).stat().st_size for s in names)/1048576))

if __name__=='__main__':
    main()
