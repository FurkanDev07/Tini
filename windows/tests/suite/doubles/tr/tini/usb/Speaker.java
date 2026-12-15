package tr.tini.usb;
import java.io.*;
class Speaker implements AutoCloseable {
 static final class Unavailable extends IOException {Unavailable(String s){super(s);}}
 final PhoneService service;
 Speaker(PhoneService app){service=app;}void start(){}public void close(){}
 class Stream implements Runnable {
  Reservoir ring=new Reservoir();Thread thread=new Thread(this);
  volatile int fault;volatile boolean started,shaky,end;volatile long lastIssue;
  void stop(){end=true;ring.close();}
  public void run(){int count=0;int num=++service.pipes;
   try(FileOutputStream raw=new FileOutputStream(service.test+"-"+num+".pcm")){
    byte[] p=new byte[1920];
    while(!end){int n=ring.take(p,started?1:5);if(n<=0)continue;started=true;
      raw.write(p);count++;service.samples+=480;Thread.sleep(9);
    }
   }catch(Exception e){e.printStackTrace();fault=Wire.BUFFER;}
   System.out.println("END gen="+num+" frames="+count+" dropped="+ring.lost());
  }
 }
}
