from release import *
import threading

def start_server(key):
 server=s.Popen(['java','-Xmx52m','-cp',str(Q/'sim'),'tr.tini.usb.PhoneService',key],stdout=s.PIPE,stderr=None,text=True,cwd=Q)
 assert 'READY' in server.stdout.readline()
 logs=[]
 def get():
  for line in server.stdout:
   logs.append(line.strip()); print(line.strip(),flush=True)
 threading.Thread(target=get,daemon=True).start()
 return server,logs

def wait(logs,what,ms=4500):
 start=time.monotonic()
 while not any(i.startswith(what)for i in logs):
  if (time.monotonic()-start)*1000>ms:raise TimeoutError(what)
  time.sleep(.025)

def play(k):return s.Popen(['paplay','--latency-msec=35',str(Q/(k+'.wav'))])

def run(app,mode):
 server,logs=start_server(mode);song=None
 try:
  if mode=='gui':song=play('sound')
  cmd('active','reset','paste');app.shot('paste');cmd('enter');wait(logs,'LIVE 1',8700)
  if mode=='gui':
   time.sleep(.17);app.shot('song');wait(logs,'Result: 7=37',5000);app.shot('volume');
   cmd('378,464',delay=.10);wait(logs,'REFRESH reason=4');app.shot('manual');wait(logs,'LIVE 2');time.sleep(.15);app.shot('again')
   song.terminate();song.wait(3);song=play('noise');wait(logs,'REFRESH reason=1',6500);app.shot('auto');wait(logs,'LIVE 3');time.sleep(.1);app.shot('again2');song.wait(4);song=play('sound');time.sleep(.4)
   cmd('378,464','mini',delay=.11);wait(logs,'END gen=3');box=cmd('banner').stdout.strip();print('banner',box,flush=True);box=tuple(map(int,box.split()));assert len(box)==4
   ImageGrab.grab(xdisplay=os.environ['DISPLAY']).crop(box).save(V/(pr+'-banner.png'));wait(logs,'LIVE 4');time.sleep(.3);assert cmd('banner',check=False).returncode==7
   cmd('open','active','452,390');app.shot('toggled');cmd('452,390');cmd('180,571');assert server.wait(8)==0;time.sleep(.5);app.shot('stopped');assert any(i.startswith('RESULT gui') for i in logs)
  elif mode=='guicable':
   cmd('453,390');wait(logs,'Result: 7=-2');app.shot('disabled');server.kill();server.wait(2);time.sleep(1.2);app.shot('broken')
  elif mode=='guichime':
   cmd('453,390');cmd('138,463');app.shot('chime');time.sleep(1.60);cmd('close','close');print('Exit',app.proc.wait(7));assert server.wait(6)==0
 finally:
  if song is not None and song.poll() is None:song.terminate()
  if server.poll() is None:server.terminate()

if __name__=='__main__':
 app=Window(Q/'usb-fixture.exe')
 try:
  app.shot('first');run(app,'gui');run(app,'guicable');run(app,'guichime')
 finally:
  if app.proc.poll() is None:app.close()
