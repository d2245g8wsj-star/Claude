import numpy as np
N=16384; fs=48000.; db=lambda x:20*np.log10(np.maximum(x,1e-12))
def up(x,L):
    X=np.fft.rfft(x); Y=np.zeros(len(x)*L//2+1,complex); Y[:len(X)-1]=X[:-1]; return np.fft.irfft(Y,len(x)*L)*L
def lp(y,L):                      # what the way down leaves: flat to 20k, gone at 24k
    Y=np.fft.rfft(y); f=np.fft.rfftfreq(len(y),1/(fs*L)); Y*=np.clip(.5+.5*np.cos(np.pi*(f-20000)/4000),0,1)*(f<24000)+(f<20000)*(1-np.clip(.5+.5*np.cos(np.pi*(f-20000)/4000),0,1)); return np.fft.irfft(Y,len(y))
clip=lambda x:np.clip(x,-1,1)
# residual r = clip(x) - x and its first two integrals, zero inside the ceiling
def F2(x): a=np.abs(x)-1; return -np.sign(x)*np.where(a>0,a**3/6,0)
def F1(x): a=np.abs(x)-1; return -np.where(a>0,a**2/2,0)
def D(a,b):
    d=a-b; s=np.abs(d)<1e-5; return np.where(s,F1((a+b)/2),(F2(a)-F2(b))/np.where(s,1,d))
def adaa(x):                      # second order, on what is removed only: untouched signal stays bit exact
    x1,x2=np.roll(x,1),np.roll(x,2); d=x-x2; s=np.abs(d)<1e-4
    xb=(x+x2)/2; e=xb-x1; se=np.abs(e)<1e-4
    alt=np.where(se,(clip((xb+x1)/2)-(xb+x1)/2),2/np.where(se,1,e)*(F1(xb)+(F2(x1)-F2(xb))/np.where(se,1,e)))
    r=np.where(s,alt,2/np.where(s,1,d)*(D(x,x1)-D(x1,x2)))
    return x1+r
def overs(y,L,it):                # take the overshoot off again, band limited, in the oversampled domain
    for _ in range(it): y=y-1.6*lp(y-clip(y),L)
    return y
def alias(x,b):
    m=np.abs(np.fft.rfft(x))*2/len(x); k=np.arange(len(m)); s=(k>=8)&(k<20000/fs*N)&(k%b!=0); return 10*np.log10((m[s]**2).sum()+1e-30)-db(m[b])
tp=lambda x:db(np.abs(up(x,16)).max())
b=1709; sn=2*np.sin(2*np.pi*b*np.arange(N)/N)
r=np.random.default_rng(5); t=(np.arange(N)/fs)%.25; n=np.cumsum(0*t); w=r.uniform(-1,1,N); l=np.zeros(N)
for i in range(1,N): l[i]=l[i-1]+.6*(w[i]-l[i-1])
dr=2*(.9*np.exp(-t*12)*np.sin(2*np.pi*(55*t+6*(1-np.exp(-t*40))))+.8*np.exp(-t*30)*l+.25*l)
print("              aliasing dBc | true peak over ceiling, dB | cost vs clean clip: change in 20 Hz-20 kHz, dB")
for name,L,f,it in (("4x plain, clamp at 48k",4,clip,-1),("4x plain",4,clip,0),("4x ADAA",4,adaa,0),("8x ADAA",8,adaa,0),("4x ADAA + overshoot x4",4,adaa,4),("8x ADAA + overshoot x4",8,adaa,4),("8x ADAA + overshoot x8",8,adaa,8)):
    out=[]
    for x in (sn,dr):
        y=lp(f(up(x,L)),L)
        if it>0: y=overs(y,L,it)
        y=y[::L]; 
        if it<0: y=clip(y)
        out.append(y)
    ref=lp(clip(up(dr,64)),64)[::64]; a,c=np.abs(np.fft.rfft(out[1])),np.abs(np.fft.rfft(ref)); k=slice(8,int(20000/fs*N)); print(f"{name:26s} {alias(out[0],b):7.1f}   | {tp(out[1]):+.2f} | {10*np.log10((a[k]**2).sum()/(c[k]**2).sum()):+.3f}")
# dither: the sign of the error feedback
q=2.0**-15; z=np.zeros(3); 
for name,c in (("as it is, 15 bit",(1.5,-.5,4*q/2)),("sign right, 16 bit",(-1.5,.5,q)),("TPDF, 16 bit",(0,0,q)),):
    e1=e2=0; o=np.zeros(65536); u=r.uniform(-.5,.5,(65536,2)).sum(1)
    for i in range(65536):
        s=c[0]*e1+c[1]*e2; y=np.round((s+c[2]*u[i])/c[2])*c[2]; e2=e1; e1=y-s; o[i]=y
    p=np.abs(np.fft.rfft(o))**2*2/65536**2; f=np.fft.rfftfreq(65536,1/fs); g=lambda a,b:10*np.log10(p[(f>a)&(f<b)].sum()); print(f"{name:20s} 20-4k {g(20,4000):.1f}  4-16k {g(4000,16000):.1f}  16-24k {g(16000,24000):.1f}")
