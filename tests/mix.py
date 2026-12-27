"""How a song sounds in numbers: loudness by section, the balance of the bands, width, holes. python3 tests/mix.py SEED..."""
import subprocess, sys, re, numpy as np, scipy.io.wavfile as w
from scipy.signal import lfilter, stft
SR=44100
def K(x): return lfilter([1,-2,1],[1,-1.99004745483398,.99007225036621],lfilter([1.53512485958697,-2.69169618940638,1.19839281085285],[1,-1.69065929318241,.73248077421585],x))
B=[(20,60),(60,120),(120,250),(250,500),(500,2000),(2000,6000),(6000,16000)]
for s in sys.argv[1:]:
    o=subprocess.check_output(['/tmp/wav',s,'/tmp/m.wav']).decode(); print(o.strip()); _,x=w.read('/tmp/m.wav'); x=x/32768.; bpm=int(re.search(r'(\d+) bpm',o)[1]); bar=240/bpm
    secs=re.findall(r'([IGBUDXO])(\d+)\.(\d+)',o.split('\n')[1]); at=0; m=x.mean(1); sd=(x[:,0]-x[:,1])/2; k=K(m)**2+K(sd)**2
    print('   sec   LUFS  peak |  '+' '.join('%5d'%b[1] for b in B)+' | side')
    for t,n,e in secs:
        a,b=int(at*SR),int((at+int(n)*bar)*SR); at+=int(n)*bar; y=m[a:b]
        P=np.abs(np.fft.rfft(y[:len(y)//2*2]))**2; f=np.fft.rfftfreq(len(y)//2*2,1/SR); tot=P.sum()+1e-9
        print('   %s%-3s %6.1f %5.1f |  '%(t,n,-.7+10*np.log10(k[a:b].mean()*1+1e-9),20*np.log10(abs(x[a:b]).max()+1e-9))+' '.join('%5.1f'%(10*np.log10(P[(f>=u)&(f<v)].sum()/tot+1e-9)) for u,v in B)+' | %5.1f'%(10*np.log10((sd[a:b]**2).mean()/(y**2).mean()+1e-9)))
