from pathlib import Path
import math,struct,random,wave,sys
r=random.Random(314)
for filename,duration,mode in [('noise',3,1),('sound',36,0)]:
 with wave.open(str(Path(sys.argv[1])/(filename+'.wav')),'wb')as f:
  f.setparams((2,2,48000,0,'NONE','not compressed'))
  hz=math.pi*2/48000
  if mode==1:f.writeframes(b''.join(struct.pack('<h',r.randrange(-5000,5001)) for x in range(96000*duration)))
  else:
   stereo=b''.join(struct.pack('<hh',int(15700*math.sin(i*440*hz)),int(14800*math.sin(i*660*hz)))for i in range(48000))
   f.writeframes(stereo*duration)
