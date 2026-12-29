# How far a waveshaper alone gets: published Lavry curve vs Crest's own characters, best knee.
import numpy as np
from scipy.optimize import brentq, minimize_scalar
db=lambda v:20*np.log10(np.maximum(np.abs(v),1e-12))
def lavry(u,G):
    g=10**(G/20);T=10**(-2*G/20)
    f=lambda A:g*T+A*(1-np.exp(-g*(1-T)/A))-1
    A=brentq(f,1e-3,1e3); a=np.minimum(np.abs(u),1)
    return np.sign(u)*np.where(a<=T,g*a,g*T+A*(1-np.exp(-g*(a-T)/A)))
K=dict(glass=lambda u:np.where(u>=np.pi/2,1,np.sin(np.minimum(u,np.pi/2))),edge=lambda u:np.where(u>=1.5,1,u-4/27*u**3),silk=np.tanh,tube=lambda u:2/np.pi*np.arctan(np.pi/2*u))
def crest(u,m,k):
    t=max(.05,10**(-k/20));a=np.abs(u);r=max(1-t,1e-6)
    return np.sign(u)*np.where(a<=t,a,t+r*K[m](np.maximum(a-t,0)/r))
def harm(f,lev):
    n=4096;x=10**(lev/20)*np.sin(2*np.pi*np.arange(n)/n);m=np.abs(np.fft.rfft(f(x)));return [round(float(db(m[k]/m[1])),1) for k in(2,3,5,7)]
for G in(3,6):
    u=10**(np.linspace(-40,0,400)/20);ref=lavry(u,G)
    print('Lavry soft sat +%d: '%G,{l:round(float(db(lavry(10**(l/20),G))),2) for l in(-20,-12,-9,-6,-3,0)},'harm 2/3/5/7 op 0 dBFS',harm(lambda x:lavry(x,G),0),'-3:',harm(lambda x:lavry(x,G),-3))
    for m in K:
        e=lambda k:np.max(np.abs(db(crest(u*10**(G/20),m,k))-db(ref)))
        ks=np.linspace(0,24,241);b=min(ks,key=e);print('   beste',m,'knee %.1f'%b,'max afwijking %.2f dB'%e(b), harm(lambda x:crest(x*10**(G/20),m,b),0))
print('Crest zelf, knee 6, sinus 6 dB over het plafond: harm 2/3/5/7, en niveau op het plafond')
for m in K: print('  ',m,harm(lambda x:crest(x,m,6),6),'bij input = plafond: %.2f dB'%db(crest(np.array(1.),m,6)))
