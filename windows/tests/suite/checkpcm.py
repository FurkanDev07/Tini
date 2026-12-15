import numpy as np
from pathlib import Path
import sys
for f in sorted(Path(__import__('os').environ.get('Q','qa')).glob(sys.argv[1]+'-*.pcm')):
 b=np.fromfile(f,'<i2').reshape(-1,2).astype(float)
 peaks=[]
 for n in range(0,len(b)-24000,24000):
  part=b[n:n+24000];y=np.abs(np.fft.rfft(part*np.hanning(24000)[:,None],axis=0));peaks.append(tuple(y.argmax(axis=0)*2))
 print(f,len(b)/48000,'s peak',abs(b).max(axis=0),'RMS',np.sqrt((b**2).mean(axis=0)).astype(int),'FFT pairs',list(dict.fromkeys([tuple(map(int,fs))for fs in peaks])))
