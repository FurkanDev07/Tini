from gui import *
from PIL import ImageChops

def cmd(*events,delay=.16,check=True):
 r=s.run(['wine64',str(Q/'winkey.exe'),*events],stdout=s.PIPE,timeout=8,text=True,check=check);time.sleep(delay);return r

def open_release(exe):
 app=Window(exe)
 try:
  assert app.w==558 and app.h==658
  cmd('active');first=app.shot('idle')
  cmd('0123','back','345');inp=app.shot('code')
  cmd('reset');idle=app.shot('reset')
  cmd('paste');add=app.shot('added')
  cmd('help');help1=app.shot('help');cmd('reset');app.shot('again')
  cmd('reset','invalid');app.shot('invalid')
  cmd('reset','enter');app.shot('nousb');cmd('reset');
  def part(im):return im.crop((47,422,512,505))
  def eq(a,b):return not ImageChops.difference(part(a),part(b)).getbbox()
  print('typed vs pasted',eq(add,inp),'clear',eq(idle,first),'modified',not eq(first,inp),'help',not eq(help1,first))
  assert eq(add,inp) and eq(idle,first)and not eq(first,inp)and not eq(first,help1)
  second=s.run(['wine64',str(exe)],timeout=7);print('second instance',second.returncode)
  cmd('close');time.sleep(.5);assert app.proc.poll() is None,'pencere simge durumuna geçmedi'
  second=s.run(['wine64',str(exe)],timeout=7);print('second instance from tray',second.returncode);assert second.returncode==0
  cmd('close');assert app.proc.poll() is None,'kapatma pencereyi simgeye taşımalı'
  cmd('close');print('close',app.proc.wait(5));assert app.proc.returncode==0
 finally:
  if app.proc.poll() is None:app.close()
if __name__=='__main__':open_release(sys.argv[1])
