import os,re,sys,time,pathlib,subprocess as s
from PIL import ImageGrab, Image
P=pathlib.Path;Q=P(os.environ['Q']);R=Q.parent;V=P(os.environ['V']);L=P(os.environ['L']);pr=os.environ.get('NAME','base')
def x(*a):return s.check_output(['xdotool',*map(str,a)],text=True,stderr=s.DEVNULL).strip()
class Window:
 def __init__(self,exe):
  self.proc=s.Popen(['wine64',str(exe)])
  try:
   self.id=s.check_output(['xdotool','search','--sync','--onlyvisible','--name','USB ses|T.n.'],timeout=25,text=True).splitlines()[-1]
  except Exception as e:
   print(s.run(['xwininfo','-root','-tree'],stdout=s.PIPE,text=True).stdout[:1500],self.proc.poll());raise
  time.sleep(.45);data=x('getwindowgeometry','--shell',self.id);print(data)
  t=dict([v.split('=',1)for v in data.splitlines() if '=' in v]);self.x=int(t['X']);self.y=int(t['Y']);self.w=int(t['WIDTH']);self.h=int(t['HEIGHT']);x('windowfocus',self.id)
 def shot(self,name):
  time.sleep(.15);im=ImageGrab.grab(xdisplay=os.environ['DISPLAY']).crop((self.x,self.y,self.x+self.w,self.y+self.h));f=V/(pr+'-'+name+'.png');im.save(f);return im
 def click(self,xp,yp):x('mousemove','--window',self.id,xp,yp,'click',1);time.sleep(.22)
 def key(self,*ks):x('key','--window',self.id,*ks);time.sleep(.1)
 def close(self):
  try:
   x('windowclose',self.id);time.sleep(.5)
   if self.proc.poll() is None:x('windowclose',self.id)
   self.proc.wait(3)
  except:self.proc.terminate()
if __name__=='__main__':
 app=Window(sys.argv[1]);app.shot('first');app.close()
