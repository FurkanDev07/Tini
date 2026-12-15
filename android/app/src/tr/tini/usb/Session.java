package tr.tini.usb;

import android.os.SystemClock;
import java.io.*;
import java.net.*;
import java.security.GeneralSecurityException;
import java.util.concurrent.ArrayBlockingQueue;
import java.util.concurrent.atomic.AtomicInteger;
import static tr.tini.usb.Wire.*;

/** Denetim hattı kesilirse oturum sonlanır. Ses portu ise aynı eşleşme ve aynı
 * USB arayüzüyle yenilenir; yeni port, kuyruk, dönem anahtarı ve AudioTrack. */
final class Session {
    private final PhoneService app;
    private final Wire ctrl;
    private final Socket socket;
    private final AtomicInteger manual=new AtomicInteger();
    private final ArrayBlockingQueue<Integer> commands=new ArrayBlockingQueue<>(20);
    private final AtomicInteger volume=new AtomicInteger(-1);
    private int epoch,port,ack;
    private long lastSwitch,lastAuto,startedAt,stableSince,lastTx;
    private int attempts;
    private boolean live,remoteEnd,awaitingHealthyBuffer;
    private DataPipe current;
    private int refresh;
    private static long now(){return SystemClock.elapsedRealtime();}
    private static void close(Closeable c){if(c!=null)try{c.close();}catch(IOException ignored){}}
    Session(PhoneService service,Wire wire,Socket control){app=service;ctrl=wire;socket=control;}
    boolean queue(int key,int arg){
        if(app.cancelled())return false;
        if(key==VOLUME){volume.set(Math.min(100,Math.max(0,arg)));return true;}
        return key>=TOGGLE && key<=REWIND && commands.offer(key);
    }
    void request(){manual.set(MANUAL);}
    private final class DataPipe implements Runnable {
        final ServerSocket listen;
        final Speaker.Stream player;
        final Wire.Ticket ticket;
        final SignalWatch watch=new SignalWatch();
        final Thread reader=new Thread(this,"Tini-PCM");
        volatile int received,fault;
        volatile boolean closed,noisy;
        volatile Socket client;
        DataPipe(Speaker sound,int id,int oldPort,boolean suppressNoise)throws Exception{
            ticket=ctrl.new Ticket(id);player=sound.new Stream();
            if(suppressNoise)watch.restarted();
            InetAddress local=socket.getLocalAddress();
            ServerSocket bound=null;
            try{
                for(int i=0;i<8;i++){
                    bound=new ServerSocket();bound.bind(new InetSocketAddress(local,0),2);
                    if(bound.getLocalPort()!=oldPort && bound.getLocalPort()!=Wire.PORT)break;
                    close(bound);bound=null;
                }
                if(bound==null)throw new IOException();
                bound.setSoTimeout(12000);listen=bound;
            }catch(Exception e){close(bound);throw e;}
        }
        @Override public void run(){
            try{
                long until=now()+12500;
                while(!closed && !app.cancelled() && now()<until){
                    Socket peer=listen.accept();client=peer;
                    if(closed || app.cancelled())break;
                    if(!socket.getInetAddress().equals(peer.getInetAddress()) || !UsbRoute.accepts(peer,socket.getLocalAddress())){
                        close(peer);continue;
                    }
                    peer.setSoTimeout(2400);peer.setTcpNoDelay(true);
                    DataInputStream input=new DataInputStream(new BufferedInputStream(peer.getInputStream(),16384));
                    try{if(!ticket.allow(input,peer.getOutputStream())){close(peer);continue;}}
                    catch(IOException e){close(peer);continue;}
                    close(listen);ticket.erase();peer.setSoTimeout(8500);
                    byte[] sealed=new byte[AUDIO_BYTES+16],pcm=new byte[AUDIO_BYTES];
                    if(closed||app.cancelled())break;
                    player.thread.start();
                    while(!closed&&!app.cancelled()){
                        input.readFully(sealed);ticket.audio.apply(false,sealed,pcm);
                        if(closed || app.cancelled())return;
                        if(watch.scan(pcm))noisy=true;
                        int level=watch.peak;PhoneService.level=level;
                        if(level>28)PhoneService.lastSound=now();
                        player.ring.put(pcm);
                        if(++received==1)peer.setSoTimeout(3700);
                    }
                    return;
                }
            }catch(GeneralSecurityException corrupted){if(!closed)fault=INTERRUPTED;}
            catch(Exception ignored){}
            finally{
                ticket.erase();close(listen);
                // Yerel durdurmada önce denetim hattına BYE yazılır. Aksi halde
                // bilgisayarın son ses paketi, kullanıcının isteğini arıza sanabilir.
                if(closed||!app.cancelled())close(client);
                if(!closed && !app.cancelled())fault=INTERRUPTED;
            }
        }
        void dispose(){
            closed=true;player.stop();close(listen);close(client);
            try{reader.join(230);player.thread.join(420);}catch(InterruptedException e){Thread.currentThread().interrupt();}
        }
    }
    private void switchPort(Speaker speaker,int why)throws Exception{
        long time=now();
        if(why!=START){
            if((live && time-stableSince>=9000)||why==MANUAL)attempts=0;
            if(++attempts>3)throw new Speaker.Unavailable("Ses hattı yenilenemedi. USB bağlantısını ve ses çıkışını kontrol edip tekrar bağlan.");
            if(why==NOISE||why==BUFFER)lastAuto=time;
            if(why==BUFFER)awaitingHealthyBuffer=true;
            live=false;app.recover(why,startedAt);
            if(current!=null)current.dispose();
            PhoneService.level=0;PhoneService.lastSound=0;
            if(app.cancelled())return;
        }
        current=new DataPipe(speaker,++epoch,port,why==NOISE||(lastAuto!=0&&time-lastAuto<30000));
        ack=0;refresh=0;port=current.listen.getLocalPort();lastTx=lastSwitch=now();
        current.reader.start();ctrl.send(OFFER,epoch,port,why);
    }
    private void fromComputer(int[] m)throws Exception{
        if(m[0]==BYE){remoteEnd=true;return;}
        if(m[1]>epoch||m[1]<0)throw new ProtocolError();
        if(m[1]!=epoch)return;
        switch(m[0]){
            case STATUS:app.playState(m[2]);break;
            case RESULT:app.result(m[2],m[3]);break;
            case RENEW:if(m[2]>=NOISE&&m[2]<=CAPTURE)refresh=m[2];break;
            default:throw new ProtocolError();
        }
    }
    private void exchange(Speaker speaker)throws Exception{
        int[] msg=new int[4];long lastRx=now();
        switchPort(speaker,START);
        while(!app.cancelled()){
            for(int i=0;i<32&&ctrl.read(msg);i++){
                lastRx=now();fromComputer(msg);if(remoteEnd)return;
            }
            long t=now();DataPipe p=current;
            if(t-lastRx>(live?5300:15000))throw new SocketTimeoutException();
            if(manual.getAndSet(0)!=0 && live)refresh=MANUAL;
            if(p.fault!=0)refresh=p.fault;
            if(p.player.fault!=0)refresh=p.player.fault;
            // Sürekli ağır sistem yükünde aynı arıza için döngü oluşturma.
            // Yeni bir tampon sıfırlamasından önce sağlıklı çalmaya dönüşü bekle.
            if(live && awaitingHealthyBuffer && t-stableSince>=16000 && t-p.player.lastIssue>=15000)
                awaitingHealthyBuffer=false;
            if((p.noisy||p.player.shaky) && live){
                if(refresh==0 && (lastAuto==0||t-lastAuto>35000) && (p.noisy||!awaitingHealthyBuffer))
                    refresh=p.noisy?NOISE:BUFFER;
                p.noisy=false;p.player.shaky=false;
            }
            if(!live && t-lastSwitch>15500)refresh=INTERRUPTED;
            if(refresh!=0){switchPort(speaker,refresh);continue;}
            int n=p.received;
            if(!live && n>0 && p.player.started && (epoch==1||t-lastSwitch>=1550)){
                live=true;stableSince=t;
                if(startedAt==0)startedAt=t;
                app.playing(startedAt,epoch>1);
            }
            if(n>ack && (ack==0||n-ack>=3||t-lastTx>=50)){
                ctrl.send(ACK,epoch,n,live?1:0);ack=n;lastTx=t;
            }else if(t-lastTx>=260){ctrl.send(PING,epoch,n,live?1:0);lastTx=t;}
            if(live){
                Integer key=commands.poll();if(key!=null)ctrl.send(MEDIA,epoch,key,0);
                int v=volume.getAndSet(-1);if(v>=0)ctrl.send(MEDIA,epoch,VOLUME,v);
            }
            SystemClock.sleep(7);
        }
    }
    void run()throws Exception{
        try(Speaker speaker=new Speaker(app)){
            try{speaker.start();}catch(Exception e){try{ctrl.ready(false);}catch(Exception ignored){}throw e;}
            ctrl.ready(true);
            try{exchange(speaker);}
            finally{
                boolean local=app.cancelled()&&!remoteEnd;
                if(current!=null)current.player.stop();
                if(local||remoteEnd)try{ctrl.send(BYE,epoch,0,0);}catch(Exception ignored){}
                if(current!=null)current.dispose();
                // Bekleyen durum paketlerini tüket, iki ucun da kapanış bildirimini
                // okumasına fırsat ver. USB çıkarılmışsa en fazla yarım saniye.
                if(local){
                    long until=now()+480;int[] response=new int[4];
                    try{while(now()<until){
                        if(!ctrl.read(response))SystemClock.sleep(6);
                        else if(response[0]==BYE)break;
                    }}catch(Exception ignored){}
                }
            }
        }
    }
}
