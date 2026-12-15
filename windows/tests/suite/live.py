import os,pathlib,time,sys,subprocess as s,threading
base=pathlib.Path(os.environ['Q']);name=sys.argv[1]if len(sys.argv)>1 else 'sim'
def echo(p):
 for line in p.stdout:print(line.strip(),flush=True)
def play(what):return s.Popen(['paplay','--latency-msec=35',str(base/(what+'.wav'))])
with s.Popen(['java','-Xmx40m','-cp',str(base/'sim'),'tr.tini.usb.PhoneService',name],stdout=s.PIPE,text=True,cwd=base) as server:
 assert 'READY' in server.stdout.readline()
 snd=play('sound');run=s.Popen(['wine64',str(base/'live.exe'),'012345',name],stdout=s.PIPE,text=True);t=threading.Thread(target=echo,args=(run,));t.start();
 try:
  for line in server.stdout:
   print(line.strip(),flush=True)
   if line.startswith('LIVE 2')and name=='sim':
    time.sleep(.7);snd.terminate();snd.wait();snd=play('noise');snd.wait();snd=play('sound')
  server.wait(6);run.wait(5);t.join();print('exit',server.returncode,run.returncode)
  assert server.returncode==0 and run.returncode==0
 finally:
  if snd.poll() is None:snd.terminate()
  if server.poll() is None:server.terminate()
  if run.poll() is None:run.terminate()
