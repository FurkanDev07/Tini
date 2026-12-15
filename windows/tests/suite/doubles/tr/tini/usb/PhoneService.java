package tr.tini.usb;
import java.net.*;import java.util.*;import static tr.tini.usb.Wire.*;
class PhoneService {
 static volatile int level;static volatile long lastSound;volatile int pipes=0,samples=0;
 volatile boolean stop=false;volatile int got=0,ack=0,vol=-99;volatile long began=0;
 Session session;String test; long start=System.currentTimeMillis();volatile int live=0;
 boolean cancelled(){return stop;}
 void result(int key,int v){System.out.println("Result: "+key+"="+v);if(v>=0)ack++;if(key==VOLUME)vol=v;}
 void playState(int n){}
 void recover(int reason,long b){System.out.println("REFRESH reason="+reason+" ms="+(System.currentTimeMillis()-start));got|=1<<reason;}
 void playing(long b,boolean renew){live++;System.out.println("LIVE "+live+" at ms="+(System.currentTimeMillis()-start));if(live==1){began=b;new Thread(()->{
  try{
   for(int key:new int[]{TOGGLE,NEXT,PREV,PLAY,PAUSE,STOP_MEDIA,VOLUME}){Thread.sleep(255);session.queue(key,key==VOLUME?37:0);}
   if(test.equals("sim")){
     Thread.sleep(1350);session.request();Thread.sleep(12000);stop=true;
   }
   else if(test.equals("cut")){Thread.sleep(380);stop=true;}
  }catch(Exception e){}
 }).start();}}
 void serve(String name)throws Exception{
  test=name;try(ServerSocket server=new ServerSocket(45172,1,InetAddress.getByName("127.0.0.1"))){
   server.setSoTimeout(45000);System.out.println("READY");try(Socket sock=server.accept();Wire w=new Wire(sock)){
    w.verify("012345");session=new Session(this,w,sock);session.run();
   }
  }
  System.out.printf("RESULT %s seconds=%.2f phases=%d reasons=%d commands=%d volume=%d%n",test,samples/48000.,live,got,ack,vol);
  if(test.equals("sim")&&(live<3 || ack!=7 || vol!=37 || (got&(1<<MANUAL))==0 || (got&(1<<NOISE))==0))throw new AssertionError();
 }
 public static void main(String[] args)throws Exception{new PhoneService().serve(args[0]);}
}
