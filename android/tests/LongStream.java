package tr.tini.usb;
import java.util.*;
import java.util.concurrent.locks.LockSupport;
import java.nio.charset.StandardCharsets;
/** 48 kHz iki farklı saat, 10 ms bloklar, banko gecikme değişimi ve GCM sıra sayacı. */
public final class LongStream {
    static void check(boolean b,String error){if(!b)throw new AssertionError(error);}
    static void sample(byte[] in,int t,int hz,int amp){
        for(int i=0;i<480;i++){
            int v=(int)(amp*Math.sin((t*480.0+i)*hz*2*Math.PI/48000));
            Reservoir.Clock.write(in,4*i,v);Reservoir.Clock.write(in,4*i+2,(v*9)/10);
        }
    }
    static int noise(int type){
        int hits=0;SignalWatch sw=new SignalWatch();Random r=new Random(933425);
        byte[] b=new byte[1920];
        for(int p=0;p<850;p++){
            if(type<0)sample(b,p,-type,16000);
            else if(type==0)Arrays.fill(b,(byte)0);
            else if(type==1)for(int k=0;k<1920;k+=2)Reservoir.Clock.write(b,k,r.nextInt(8200)-4100);
            else if(type==2){sample(b,p,310,2800);for(int i=0;i<3;i++)for(int k=i*600;k<i*600+4;k+=2)Reservoir.Clock.write(b,k,i==1?-28500:28500);}
            else if(type==3){sample(b,p,330,15000);if(p%22==1)r.nextBytes(b);}
            else if(type==4){sample(b,p,400,29000);for(int k=0;k<1920;k+=2)Reservoir.Clock.write(b,k,Math.max(-32768,Math.min(32767,2*Reservoir.Clock.sample(b,k))));}
            else if(type==5||type==6){sample(b,p,550,24200);for(int k=type==5?0:2;k<1920;k+=4)Reservoir.Clock.write(b,k,r.nextInt(7900)-3950);}
            else if(type==7){sample(b,p,440,20000);if(p>=46&&p<120)r.nextBytes(b);}
            else if(type==8){sample(b,p,523,7400);for(int k=0;k<1920;k+=4){int j=(p%50)*480+k/4;
                int v=(int)(4900*Math.sin(j*261.6*Math.PI/24000)+3200*Math.sin(j*660*Math.PI/24000)+16000*Math.sin(j*.009)*Math.exp(-j/3500.0));
                Reservoir.Clock.write(b,k,v);}}
            else if(type==9){if(p<190||p>=570)r.nextBytes(b);else sample(b,p,440,9000);}
            if(sw.scan(b))hits++;
        }
        return hits;
    }
    public static void main(String[] a)throws Exception{
        for(int kind:new int[]{1,2,0,3,4,5,6,7,8,9,-440,-7000,-11000,-13500,-16000,-18500,-20000}){
            int hits=noise(kind);System.out.println("case "+kind+" refresh="+hits);check(hits==(kind==9?2:kind==1||kind==2||kind==5||kind==6?1:0),"case="+kind);
        }
        if(a.length==0)return;
        int minutes=Integer.parseInt(a[0]);boolean realtime=a.length>1;
        byte[] source=new byte[1920],copy=new byte[1920],encrypted=new byte[1936],warped=new byte[1936];
        byte[] secret=new byte[32];new Random(7).nextBytes(secret);
        Wire.Box enc=new Wire.Box(secret.clone()),dec=new Wire.Box(secret.clone());
        Reservoir.Clock pace=new Reservoir.Clock();SignalWatch watch=new SignalWatch();
        Random jitter=new Random(79);
        byte[][] loop=new byte[100][1920];for(int i=0;i<loop.length;i++)sample(loop[i],i,440,13000);
        double buffered=2880;double low=buffered,hi=buffered;
        long bytes=0;long start=System.nanoTime();
        for(int i=0;i<minutes*6000;i++){
            if(realtime){long ns=start+(i+1L)*10000000L-System.nanoTime();if(ns>0)LockSupport.parkNanos(ns);}
            System.arraycopy(loop[i%100],0,source,0,1920);
            enc.apply(true,source,encrypted);dec.apply(false,encrypted,copy);check(Arrays.equals(copy,source),"crypto");
            check(!watch.scan(copy),"bad refresh");
            int want=pace.count((int)buffered+(jitter.nextInt(3)-1)*480);check(want>=477&&want<=483,"speed");
            Reservoir.Clock.render(copy,warped,want);buffered+=want-480*(i%40000<20000?.99978:1.00031);
            low=Math.min(buffered,low);hi=Math.max(buffered,hi);check(buffered>960&&buffered<5760,"under/overflow");
            bytes+=1920;
            if(i%60000==59999)System.out.println("elapsed PCM="+(i+1)/6000+" min bytes="+bytes);
        }
        System.out.printf(Locale.ROOT,"PASS %d min %s | %d bytes | clock %.2f to %.2f ms | %.2f seconds wall%n",minutes,(realtime?"wall":"accelerated"),bytes,low/48,hi/48,(System.nanoTime()-start)/1e9);
    }
}
