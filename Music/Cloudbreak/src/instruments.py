"""Original acoustic and electronic instruments. No read path for sample audio."""
from math import pi, sin, cos, log2
from pathlib import Path
import wave
import numpy as np
from scipy import signal

SR = 48000
BPM = 120
BEAT = 60/BPM
BARS = 45
LEN = SR*90
TAU = 2*pi
HOME = Path(__file__).resolve().parents[1]


def amp(db):
    return 10.**(np.asarray(db)/20.)


def db(x):
    return 20*np.log10(np.maximum(1e-10,x))


def count(seconds):
    return max(1,round(seconds*SR))


def times(duration):
    return np.arange(count(duration),dtype='f4')/SR


def hz(m):
    return 440*2.**((m-69)/12.)


def smooth(t,a,b):
    val = np.clip((t-a)/(b-a),0.,1.)
    return val*val*(3-2*val)


def rms(x):
    return np.sqrt(np.mean(x.astype('f8')**2))


def normal(x):
    return x/np.float32(max(1.e-8,rms(x)))


def fade(x,seconds=.008):
    n=min(len(x)//2,count(seconds))
    x[-n:] *= .5+.5*np.cos(np.linspace(0,pi,n))
    return x


def colour(x,lo=0,hi=0,n=2):
    if lo:
        x=signal.sosfilt(signal.butter(n,lo,'highpass',fs=SR,output='sos'),x,axis=0)
    if hi:
        x=signal.sosfilt(signal.butter(n,hi,'lowpass',fs=SR,output='sos'),x,axis=0)
    return x.astype('f4')


def bandnoise(rng,t,lo,hi,order=2):
    return normal(colour(rng.standard_normal(t.shape,dtype='f4'),lo,hi,order))


def curve(rng,t,rate=7):
    """Unit-scale smooth, aperiodic motion at an approximate event rate."""
    pts=2+int(rate*t[-1])
    v=rng.uniform(-1,1,pts)
    return np.interp(t,np.linspace(0,t[-1],pts),v).astype('f4')


def lobe(f,center,octaves):
    return np.exp(-.5*(np.log2(f/center)/octaves)**2)


def transient(x,rng,gain,lo,hi,d,t0=0.,attack=.0009):
    offset=max(0,round(t0*SR))
    t=times(6*d+attack)[:len(x)-offset]
    if len(t)<12:
        return
    env=np.exp(-t/d)*smooth(t,0.,attack)
    x[offset:offset+len(t)] += gain*env*bandnoise(rng,t,lo,hi)


def piano(m,v,sustain,rng):
    """Felt hammer, energy transfer to two or three lightly mistuned strings.

    Each partial beats at its own rate, initially dissipates rapidly and then
    rings more quietly through the bridge. A per-key damper follows the pedal.
    """
    f=hz(m+np.sign(m-60)*.000034*(m-60)**2+rng.uniform(-.012,.012))
    t=times(sustain+.47)
    y=np.zeros_like(t)
    n=min(37,max(6,int(10500/f)))
    b=.000132*2**((m-57)/17)+.00003*2**((44-m)/8)
    bend=.00032*(1.0-np.exp(-t/.041))
    key=np.random.default_rng(421+int(m))
    gain=(0.,1.23,.98,.68,.49,.54,.42,.27,.21,.47,.74,.75,.73,.6)
    pos=.124+rng.uniform(-.012,.009)+.012*(m-60)/24
    detune=rng.uniform(.00027,.00067)*(1+.26*lobe(f,225.,.88))
    lam=.83*(311/f)**.398
    bass=np.clip((54-m)/18,0.,1.)
    for k in range(1,n+1):
        fk=f*k*((1+b*k*k)/(1+b))**.5
        if fk>13700:
            break
        # Hammer contact width, strike position, board radiation resistance.
        contact=(.4+.6*abs(sin(pi*k*pos))**.74)
        roll=np.exp(-fk/(2210+4230*v))
        bridge=(1+.23*lobe(fk,188,.18)+.19*lobe(fk,384,.12)
                +.21*lobe(fk,762,.22)+.15*lobe(fk,1560,.30))
        peak=gain[min(k,len(gain)-1)]*key.uniform(.94,1.06)
        if k==1:
            peak*=1.-.58*bass
        elif k<5:
            peak*=1+.27*bass
        elif k>8:
            peak*=1.17
        w=peak*contact*roll*bridge*rng.uniform(.94,1.06)/(k**(1.21-.25*v))
        # Slightly different speaking lengths and polarizations.
        a=TAU*fk*t + TAU*fk*.11*bend+key.uniform(-pi,pi)+rng.uniform(-.07,.08)
        beat=TAU*(fk*detune+.016)*t
        if k<=11:
            wavelet=(np.sin(a)*.559+np.sin(a+beat+.031*k)*.241
                     +np.sin(a-.86*beat-.027*k)*.2)
        else:
            wavelet=np.sin(a)*(.57+.43*np.cos(beat))
        early=lam/(1+.24*k+.00049*fk)
        late=1.81*lam/(1+.17*k+.000081*fk)
        env=.56*np.exp(-t/early)+.32*np.exp(-t/late)+(.119+.526*min(1.,k/7))*np.exp(-t/.056)
        y += np.float32(w)*wavelet*env
    # Short, pitch-independent bridge modes and very quiet non-speaking
    # string lengths. They colour only the attack and decay rapidly.
    q=t[:count(.351)]
    r=t[:count(.243)]
    for i,mode in enumerate((104,171,220,313,344,438,579,692,775,989,1420,2448)):
        ring=(.038+.026*rng.random())*(427/mode)**.189
        shape=np.exp(-q/ring)*smooth(q,.0001,.0021+.0008*i)
        y[:len(q)] += np.float32(.0293*(1.2-.44*v))*np.sin(TAU*mode*q+key.uniform(-2.9,2.9))*shape
    for j in (2.29,3.079,4.63,6.324,7.652,9.411):
        freq=f*j
        if freq<10450:
            y[:len(r)] += (.022+.009*v)*np.sin(TAU*freq*r+key.uniform(-pi,pi))*np.exp(-r/.059)
    y *= smooth(t,.00061,.0031+.0027*(1-v))
    release=np.maximum(0,t-sustain)
    y *= np.exp(-release*(14+5*lobe(f,500,.65)))
    transient(y,rng,.086+.027*v,107,592,.037,.0002,.0028)
    transient(y,rng,.024+.023*v,597,1820,.019,.0007,.0024)
    transient(y,rng,.027+.054*v,1450,3230+3800*v,.009)
    transient(y,rng,.016,82,740,.035,sustain,.006)
    return fade(y)*np.float32(v**1.16*.824*(325/f)**.069)


def guitar(m,v,sustain,rng,muted=False,harmonic=False):
    """Finger displacement on nylon strings with a moving pick point."""
    f=hz(m+rng.uniform(-.028,.024))
    t=times(sustain+(.19 if muted else .35))
    pos=rng.uniform(.154,.241)
    y=np.zeros_like(t)
    bend=.000199*(1.-np.exp(-t/.037))*rng.uniform(.57,1.2)
    wave=(t+bend)*TAU*f
    if f>=287 and not muted:
        wave+=.078*smooth(t,.12,.34)*np.sin(t*TAU*4.6)
    for k in range(1,min(34,int(12500/f))+1):
        fk=k*f
        if harmonic:
            col=(1.,.32,.12,.046)[min(k-1,3)]*(1/k**.53)
        else:
            col=sin(pi*k*pos)/(sin(pi*pos)*k**1.41)
        board=(.72+.28*lobe(fk,107,.22)+.46*lobe(fk,205,.22)
               +.31*lobe(fk,383,.24)+.15*lobe(fk,668,.33))
        w=col*board*rng.uniform(.92,1.08)*np.exp(-fk/(3900+2670*v))
        life=(.069 if muted else .58 if not harmonic else 1.22)*(236/f)**.19
        phase=wave*k*(1+.000012*k*k)+rng.uniform(-.5,.5)+.61*k
        envelope=np.exp(-t*(1+.24*(k-1))/life)
        env2=np.exp(-t/(.015+.51/max(1,k)))
        y += np.float32(w)*(.83*envelope+.17*env2)*np.sin(phase)
    y *= smooth(t,.00034,.0029)
    y *= np.exp(-np.maximum(0,t-sustain)*(29 if muted else 19))
    # A noisy pluck reflected from bridge to nut. The high partials die first.
    one=times(1./f)
    string=bandnoise(rng,one,830,7440)
    light=np.resize(string,count(.179))
    a=t[:len(light)]
    y[:len(a)] += .061*light[:len(a)]*np.exp(-a/.026)*smooth(a,0,.001)
    transient(y,rng,.073,1730,6740,.0084)
    transient(y,rng,.085,629,1410,.014)

    transient(y,rng,.098 if muted else .072,161,527,.029)
    if not harmonic and rng.random()<.31:
        transient(y,rng,.005,680,3450,.018,sustain,.011)
    return fade(y)*np.float32(.93*v**1.15)


def bow(m,v,dur,rng,chair,carry=None,slur=False):
    """One player, played under a single bow. Chair 0 .. 3 goes high to low."""
    f=hz(m)
    t=times(dur+(.14 if slur else .31))
    deep=chair>=2
    vibrato=5.12+rng.uniform(-.34,1.16)-.47*deep
    vibrato_depth=rng.uniform(.093,.173)*(.61 if deep else 1.)*smooth(t,.091,.434)
    cents=curve(rng,t,4.6)*.045+curve(rng,t,31)*.019+rng.uniform(-.043,.043)
    drift=.411*curve(rng,t,1.21)
    cents+=vibrato_depth*np.sin(TAU*t*vibrato+drift+rng.uniform(-2,2))
    if carry is not None and abs(m-carry)<=5:
        cents += .26*(carry-m)*np.exp(-t/.032)
    else:
        cents -= rng.uniform(.05,.24)*np.exp(-t/.036)
    phase=np.remainder(np.cumsum((f*TAU/SR)*np.exp2(cents/12),dtype=np.float64),TAU)
    phase=phase.astype('f4')+np.float32(rng.uniform(0,TAU))
    y=np.zeros_like(t)
    body=[1.,.93,.8,.563][chair]*rng.uniform(.976,1.025)
    contact=rng.uniform(.049,.119)
    pressure=curve(rng,t,3.2)*.18+curve(rng,t,29)*.057
    brilliance=.91+.359*np.exp(-t/.165)+pressure
    # Different body resonances per player and register. Tops round off
    # around 7 kHz. Gentle bow friction sits underneath the pitched sound.
    for k in range(1,min(42,int(11600/f))+1):
        h=f*k
        col=(.56+.46*lobe(h,302*body,.173)+.62*lobe(h,476*body,.173)
             +.27*lobe(h,975*body,.317)+.84*lobe(h,2670*body,.335)
             +.23*lobe(h,3690*body,.236))
        w=col*(.57+.53*abs(sin(pi*contact*k)))*rng.uniform(.79,1.1)
        w=w*np.exp(-h/(4340+v*1440))/(k**(1.229-.165*v))
        friction=np.float32(.006*k)*pressure
        partial=np.float32(w)*np.sin(k*phase+rng.uniform(-1.24,1.72)+friction)
        y += partial if h<1050 else partial*brilliance
    y += (.021+.008*v)*bandnoise(rng,t,1050,6150)
    y += .009*bandnoise(rng,t,180,1230)
    transient(y,rng,.054,890,4370,.047,.001,.023)
    onset=rng.uniform(.106,.187)*(.64 if carry is not None else 1.)
    end=.16 if slur else .243
    env=smooth(t,.001,min(onset,dur*.63))*(1-smooth(t,dur-.019,dur+end))
    env*=.776+.189*np.sin(pi*t/dur)+.091*curve(rng,t,3.1)
    env*=.724+.321*smooth(t,0.,dur*.61)+.171*np.exp(-t/.22)
    if dur<.53:
        env*=.71+.58*np.exp(-t/.137)
    return fade(y*env)*np.float32(v**1.14*.67)


def bass(m,v,sustain,rng,plucked=True):
    f=hz(m+rng.uniform(-.007,.007))
    t=times(sustain+.139)
    phase=TAU*f*(t+.0011*(1.-np.exp(-t/.019)))
    body=np.sin(phase)+.33*np.sin(phase*2.00007)+.139*np.sin(phase*3.0004+.3)
    upper=.093*np.sin(phase*4.002)+.048*np.sin(phase*5.007)
    y=np.tanh(.91*(body+np.exp(-t/.192)*upper))
    y*=.68*np.exp(-t/.786)+.32*np.exp(-t/1.93)
    y*=smooth(t,.0005,.007 if plucked else .029)*np.exp(-np.maximum(0,t-sustain)*30)
    transient(y,rng,.047 if plucked else .009,314,1840,.014)
    return fade(y)*np.float32(v**1.06)


def halo(m,v,dur,rng):
    # A single high flageolet and its faint afterimage, like diffuse skylight.
    t=times(dur+.65)
    f=hz(m)
    p=TAU*f*t
    y=(.67*np.sin(p)+.33*np.sin(p*1.0019+.58))*.68
    y+=(.15*np.sin(p*2.001)+.068*np.sin(p*3.009)+.057*np.sin(p*4.21))*np.exp(-t/.56)
    y*=smooth(t,.001,.024)*np.exp(-t/.907)
    y*=1-smooth(t,dur,dur+.63)
    return y*np.float32(v*.62)


def membrane(kind,v,t,rng):
    """Coupled skin, air volume and shell modes. No sample triggering."""
    kick=kind=='k'
    rim=kind=='r'
    fundamental={'k':65.2,'s':194.,'r':408.,'t1':129.,'t2':98.}[kind]
    fundamental*=rng.uniform(.981,1.023)
    contact=rng.uniform(.0029,.0041)
    # The contact and decay change with stick speed. Randomize the
    # frequencies lightly to avoid identical attacks on successive hits.
    ratios=(1,1.49,1.59,2.11,2.315,2.654,2.914,3.15,3.60,3.96,4.32,5.057)
    if kick:
        weights=(.82,.11,.27,.19,.105,.089,.076,.05,.043,.016,.012,.009)
        life=.129
    elif rim:
        weights=(.21,.14,.173,.113,.096,.102,.14,.08,.053,.049,.03,.028)
        life=.031
    else:
        weights=(.46,.22,.217,.116,.109,.09,.076,.056,.042,.038,.028,.024)
        life=.092
    y=np.zeros_like(t)
    for i,(r,w) in enumerate(zip(ratios,weights)):
        reson=fundamental*r*rng.uniform(.974,1.019)
        decay=life*rng.uniform(.81,1.08)/r**.73
        a=rng.uniform(-.91,1.19) if i>0 else .087
        sweep=(.44 if kick else .18)*.021*reson*(1.-np.exp(-t/.021))
        y+=np.float32(w)*np.sin(TAU*(reson*t+sweep)+a)*np.exp(-t/decay)
    if kick:
        # Front head blooms just behind the foot strike. The felt click
        # is audible at small speaker sizes without a huge sub drop.
        y+=.36*np.sin(TAU*t*53.3-.55)*np.exp(-t/.117)*smooth(t,0,.014)
        y+=.16*bandnoise(rng,t,103,372,3)*np.exp(-t/.048)
        transient(y,rng,.169,541,2310,.012)
        transient(y,rng,.067,1760,4090,.008)
        y=np.tanh(y*1.22)
    elif kind=='s':
        # Wires respond in bursts, with a quieter delayed response on the
        # bottom head. The stick and the body decay at different rates.
        wire=.26*bandnoise(rng,t,1720,8270)+.172*bandnoise(rng,t,840,3670)
        grain=1.+.41*curve(rng,t,422)+.23*curve(rng,t,87)
        y+=wire*grain*np.exp(-t/.077)*smooth(t,0,.0061)
        transient(y,rng,.316,430,2140,.016)
        transient(y,rng,.163,1560,4620,.027,.016,.0093)
        transient(y,rng,.092,5540,8810,.102,.016,.014)
        y=np.tanh(y*1.31)
    elif rim:
        transient(y,rng,.296,693,2680,.009)
        transient(y,rng,.112,2080,7420,.013)
        transient(y,rng,.154,331,861,.014,.006,.005)
    else:
        transient(y,rng,.105,460,3700,.027)
    return y*smooth(t,.00003,contact*.46)


def grains(t,rng,count0,kind):
    # Stereo shakers are made from short grains, each with a different
    # decay and contact angle. The envelope follows the hand reversal.
    g=np.zeros_like(t)
    mean=.026 if kind=='sh' else .0073
    for _ in range(count0):
        start=count(abs(rng.normal(mean,mean*.82)))
        if start>len(t)-8:
            continue
        q=t[:count(rng.uniform(.0014,.0057))][:len(t)-start]
        f=rng.uniform(1800,9530)
        g[start:start+len(q)] += (np.exp(-q*1132)*np.sin(TAU*q*f+rng.uniform(-1,1))
                                   *rng.uniform(.29,1.))
    g=colour(g,3270,12580)
    return normal(g)


def drums(kind,v,rng):
    if kind in ('k','s','r','t1','t2'):
        t=times(.61 if kind!='r' else .27)
        x=membrane(kind,v,t,rng)
    elif kind=='cl':
        t=times(.348)
        x=np.zeros_like(t)
        for i in range(3):
            transient(x,rng,.198,641,3420,.014,.008*i+rng.uniform(0,.004))
        transient(x,rng,.101,663,5660,.056,.019,.021)
    elif kind in ('h','o','sh'):
        dur={'h':.197,'o':.583,'sh':.128}[kind]
        t=times(dur)
        if kind=='sh':
            x=.103*grains(t,rng,316,kind)
            x+=.143*bandnoise(rng,t,3100,8960)*smooth(t,0,.034)*(1-smooth(t,.049,.124))
        else:
            x=.055*grains(t,rng,182,kind)
            z=np.zeros_like(t)
            for j in range(16):
                f=rng.uniform(2520,11700)
                z+=.054*np.sin(TAU*f*t+rng.uniform(0,TAU))*np.exp(-t/rng.uniform(.025,.137))
            x+=(z+.31*bandnoise(rng,t,3900,13020))*np.exp(-t/(.100 if kind=='o' else .027))
            transient(x,rng,.152,1120,3410,.013)
        x*=smooth(t,.00001,.0014)
    elif kind=='c':
        t=times(1.89)
        x=(bandnoise(rng,t,2880,9330)*.183+
           bandnoise(rng,t,1430,4990)*.094*np.exp(-t/.183))
        x*=smooth(t,0,.014)*np.exp(-t/.377)
    else:
        raise ValueError(kind)
    return fade(x)*np.float32(v)


def wind(dur,rng):
    # Softly bowed noise in two lengths of resonating air column.
    t=times(dur)
    y=bandnoise(rng,t,275,1040)*.42+bandnoise(rng,t,1220,5740)*smooth(t,0,dur)*.36
    y+=bandnoise(rng,t,3620,9410)*.083
    return fade(y*smooth(t,0,dur)**1.7*(1-smooth(t,.893*dur,dur)))


def pcm(path,a,dither=True,bits=24):
    """Header and interleaved little-endian signed integer PCM."""
    path=Path(path)
    path.parent.mkdir(exist_ok=True,parents=True)
    assert bits in (16,24) and a.ndim==2 and a.shape[1]==2
    assert np.isfinite(a).all() and abs(a).max()<.99999
    source=np.random.default_rng(219)
    with wave.open(str(path),'wb') as f:
        f.setparams((2,bits//8,SR,len(a),'NONE','NONE'))
        for offset in range(0,len(a),SR):
            block=a[offset:offset+SR].astype('f8').reshape(-1)
            q=block*float(1<<(bits-1))
            if dither:
                q+=(source.random(q.shape)-source.random(q.shape))*(abs(block)>2.e-7)
            if bits==16:
                data=np.clip(np.rint(q),-32768,32767).astype('<i2').tobytes()
            else:
                q=np.clip(np.rint(q),-8388608,8388607).astype('<i4')
                data=q.view('u1').reshape(-1,4)[:,:3].tobytes()
            f.writeframesraw(data)
