# Original procedural PCM instruments; no commercial soundbank or firmware.
import wave, math, numpy as np
from pathlib import Path
p=Path(__file__).parent/'wav';p.mkdir(exist_ok=True)
sr=44100
rng=np.random.default_rng(4000)
f=261.625565
# All samples recorded at middle C, rendered offline for the emulated sampler.
def render(name,seconds,fn):
 t=np.arange(int(seconds*sr))/sr; w=2*np.pi*f*t
 y=fn(t,w);y=np.asarray(y,dtype=float)
 y*=np.minimum(1,t/.004)*np.minimum(1,(seconds-t)/.035)
 y*=.78/max(1e-10,np.max(np.abs(y)))
 with wave.open(str(p/(name+'.WAV')),'wb') as out:
  out.setnchannels(1);out.setsampwidth(2);out.setframerate(sr);out.writeframes(np.int16(np.clip(y,-1,1)*32767).tobytes())
def harmonics(w,n,tilt=1):return sum(np.sin(w*k)/k**tilt for k in range(1,n+1))
render('EPKEYS',2.4,lambda t,w: .7*np.sin(w+1.6*np.exp(-t*3)*np.sin(w*2))*np.exp(-t*1.3)+.22*np.sin(w*7)*np.exp(-t*8))
render('FMKEYS',2.2,lambda t,w: np.sin(w+(2.2*np.exp(-t*2)+.4)*np.sin(2*w))*np.exp(-t*1.8))
render('BASS',1.8,lambda t,w: (.75*np.sin(w)+.3*harmonics(w,8,1.3)*np.exp(-t*5))*np.exp(-t*1.8))
render('SUBBASS',2.4,lambda t,w: (.88*np.sin(w)+.12*np.sin(2*w))*np.exp(-t*.6))
render('MARIMBA',1.6,lambda t,w: (np.sin(w)*np.exp(-t*4)+.45*np.sin(4*w)*np.exp(-t*12)+.15*np.sin(9.2*w)*np.exp(-t*22)))
render('BELLS',3.2,lambda t,w: sum(a*np.sin(w*k)*np.exp(-t*d) for a,k,d in [(1,1,1),(.38,2.01,1.6),(.27,3,2.4),(.19,4.16,3),(.11,6.4,4)]))
render('STRINGS',3.0,lambda t,w: (harmonics(w*.998,12,1.15)+harmonics(w*1.002,12,1.15))*.5*np.minimum(1,t/.4)*(.8+.2*np.sin(t*7)))
render('ORGAN',3.0,lambda t,w: .9*np.sin(w)+.38*np.sin(w*2)+.28*np.sin(w*3)+.18*np.sin(w*4)+.1*np.sin(w*6))
render('PLUCK',2.1,lambda t,w: sum(np.sin(k*w+.17*k)/k*np.exp(-t*(2+k*.8)) for k in range(1,20)))
render('PAD',3.5,lambda t,w: (np.sin(w*.997)+np.sin(w*1.003)+.25*np.sin(2*w)+.15*np.sin(3*w))*np.minimum(1,t/.6)*(.8+.2*np.sin(t*5)))
