package tr.tini.usb;

import android.app.*;
import android.content.*;
import android.content.pm.ServiceInfo;
import android.os.*;
import android.view.KeyEvent;
import java.io.*;
import java.net.*;
import java.security.*;
import java.util.Locale;

/** Kullanıcı tarafından başlatılan tek seferlik, ön planda USB alıcısı. */
public final class PhoneService extends Service {
    static final String APP_VERSION="1.0.1";
    static final String OPEN="tr.tini.usb.OPEN",STOP="tr.tini.usb.STOP",BUTTON="tr.tini.usb.BUTTON.";
    static final int IDLE=0,STARTING=1,WAIT=2,VERIFY=3,LIVE=4,ENDING=5,RENEW=6;
    static final long PAIR_TIME=180000;
    static final String CHANNEL="tini.usb.1",REFRESHING="Port yenileniyor, lütfen bekleyin!";
    static final int NOTIFICATION=143;
    static final class State {
        final int stage;final String pin,note;final long time;
        State(int s,String p,String n,long t){stage=s;pin=p;note=n;time=t;}
    }
    static volatile State state=new State(IDLE,"","",0);
    static volatile int gain=76,level,activeOutput;
    static volatile long lastSound,noticeUntil;
    static volatile String notice="";
    static volatile boolean paused,visible;
    private static volatile PhoneService running;
    private final Handler handler=new Handler(Looper.getMainLooper());
    private volatile boolean stopped,confirmedPause;
    private volatile String stopReason="";
    private volatile ServerSocket listener;
    private volatile Socket socket;
    private volatile Session session;
    private MediaPad pad;
    private Thread network;
    private NotificationManager notifications;
    private PowerManager.WakeLock lock;
    @Override public IBinder onBind(Intent intent){return null;}
    static void requestStop(){PhoneService s=running;if(s!=null)s.halt("");}
    static void requestRenew(){PhoneService s=running;if(s!=null&&state.stage==LIVE){Session pipe=s.session;if(pipe!=null)pipe.request();}}
    static void button(int key){PhoneService s=running;if(s!=null)s.command(key,0);}
    static boolean key(KeyEvent key){PhoneService s=running;return s!=null && s.pad!=null && s.pad.handle(key);}
    boolean cancelled(){return stopped;}
    void command(int key,int arg){
        Session p=session;
        if(p==null||stopped||!(state.stage==LIVE||state.stage==RENEW))return;
        if(!p.queue(key,arg))return;
        if(key==Wire.PLAY || key==Wire.PAUSE || key==Wire.TOGGLE || key==Wire.STOP_MEDIA){
            paused=key==Wire.TOGGLE?!paused:key!=Wire.PLAY;notifyState();
        }
    }
    void playState(int p){
        if(p!=1&&p!=2)return;
        confirmedPause=p==2;
        if(paused!=confirmedPause){paused=confirmedPause;notifyState();}
    }
    // Ses çıkışının kendi kayıtlı ses düzeyini bir düğme olayı sayma.
    void routeChanging(){if(pad!=null)pad.changing();}
    private static void flash(String text){notice=text;noticeUntil=SystemClock.elapsedRealtime()+2500;}
    void result(int cmd,int value){
        if(cmd==Wire.PLAY||cmd==Wire.PAUSE||cmd==Wire.TOGGLE||cmd==Wire.STOP_MEDIA){
            if(value>=0)confirmedPause=paused;
            else{paused=confirmedPause;notifyState();}
        }
        if(value<0){flash(value==-2?"PC’de kulaklık denetimi kapalı.":"Oynatıcı bu komutu kabul etmedi.");return;}
        String[] actions={"","Oynat / Duraklat","Oynat","Duraklat","Sonraki parça","Önceki parça","Oynatmayı durdur","Ses düzeyi: %"+value,"İleri sar","Geri sar"};
        if(cmd>0&&cmd<actions.length)flash("Windows  ·  "+actions[cmd]);
    }
    private PendingIntent intent(String action,int code){
        return PendingIntent.getService(this,code,new Intent(this,PhoneService.class).setAction(action),PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT);
    }
    private Notification.Action action(int icon,String title,int cmd){
        return new Notification.Action.Builder(icon,title,intent(BUTTON+cmd,10+cmd)).build();
    }
    private Notification notification(int stage){
        Intent show=new Intent(this,MainActivity.class).setFlags(Intent.FLAG_ACTIVITY_SINGLE_TOP|Intent.FLAG_ACTIVITY_CLEAR_TOP);
        PendingIntent open=PendingIntent.getActivity(this,0,show,PendingIntent.FLAG_IMMUTABLE|PendingIntent.FLAG_UPDATE_CURRENT);
        PendingIntent stop=intent(STOP,1);boolean live=stage==LIVE,recover=stage==RENEW;
        Notification.Builder b=new Notification.Builder(this,CHANNEL).setSmallIcon(R.drawable.status)
                .setContentTitle(recover?REFRESHING:live?"Ses aktarılıyor":"Bilgisayar bekleniyor")
                .setContentText(recover?"Ses kısa süreliğine durdu. Aktarım otomatik sürecek.":live?"Ses çıkışı: "+MediaRoute.label(activeOutput):"Eşleştirme kodunu görmek için dokun.")
                .setContentIntent(open).setOngoing(true).setOnlyAlertOnce(true).setShowWhen(false)
                .setVisibility(Notification.VISIBILITY_PRIVATE).setCategory(Notification.CATEGORY_TRANSPORT).setColor(0xff6ebb30);
        if(pad!=null && live){
            b.addAction(action(android.R.drawable.ic_media_previous,"Önceki",Wire.PREV));
            b.addAction(action(paused?android.R.drawable.ic_media_play:android.R.drawable.ic_media_pause,paused?"Oynat":"Duraklat",Wire.TOGGLE));
            b.addAction(action(android.R.drawable.ic_media_next,"Sonraki",Wire.NEXT));
            b.setStyle(new Notification.MediaStyle().setMediaSession(pad.token()).setShowActionsInCompactView(0,1,2));
        }
        return b.addAction(new Notification.Action.Builder(android.R.drawable.ic_menu_close_clear_cancel,
                        live||recover?"Aktarımı durdur":"İptal et",stop).build()).build();
    }
    private final Runnable updateNotification=()->{
        int stage=state.stage;
        if(running!=this||stopped||(stage!=LIVE&&stage!=RENEW))return;
        try{if(pad==null && stage==LIVE)pad=new MediaPad(this);else if(pad!=null)pad.update();}catch(RuntimeException ignored){}
        try{notifications.notify(NOTIFICATION,notification(stage));}catch(Exception ignored){}
    };
    private void notifyState(){handler.removeCallbacks(updateNotification);handler.post(updateNotification);}
    void output(int type){
        if(type==activeOutput||stopped||running!=this)return;activeOutput=type;
        if(state.stage==LIVE){handler.removeCallbacks(updateNotification);handler.postDelayed(updateNotification,150);}
    }
    @Override public void onCreate(){
        super.onCreate();notifications=getSystemService(NotificationManager.class);
        NotificationChannel c=new NotificationChannel(CHANNEL,"USB ses aktarımı",NotificationManager.IMPORTANCE_LOW);
        c.setDescription("Tını çalışırken ses çıkışı ve denetimler");c.setShowBadge(false);c.setSound(null,null);
        notifications.createNotificationChannel(c);
    }
    @Override public int onStartCommand(Intent intent,int flags,int startId){
        String action=intent==null?null:intent.getAction();
        if(action!=null&&action.startsWith(BUTTON)){
            if(network==null)stopSelf();
            else for(int k:new int[]{Wire.TOGGLE,Wire.PREV,Wire.NEXT})if(action.equals(BUTTON+k)){command(k,0);break;}
            return START_NOT_STICKY;
        }
        if(!OPEN.equals(action)){
            if(network!=null)halt("");else stopSelf();return START_NOT_STICKY;
        }
        if(network!=null)return START_NOT_STICKY;
        try{
            if(Build.VERSION.SDK_INT>=29)startForeground(NOTIFICATION,notification(WAIT),ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK);
            else startForeground(NOTIFICATION,notification(WAIT));
            state=new State(STARTING,"","",0);activeOutput=0;stopped=false;stopReason="";running=this;
            level=0;lastSound=noticeUntil=0;confirmedPause=paused=false;notice="";
            gain=Math.max(0,Math.min(100,getSharedPreferences("sound",MODE_PRIVATE).getInt("gain",76)));
            network=new Thread(this::receive,"Tini-Control");network.start();
        }catch(Exception e){running=null;state=new State(IDLE,"","Arka planda oynatma başlatılamadı. Tını’yı açık tutup yeniden dene.",0);stopSelf();}
        return START_NOT_STICKY;
    }
    private void hold(){
        try{
            PowerManager pm=getSystemService(PowerManager.class);
            lock=pm.newWakeLock(PowerManager.PARTIAL_WAKE_LOCK,"Tini:Ses");lock.setReferenceCounted(false);lock.acquire(12L*3600*1000);
        }catch(Exception ignored){}
    }
    private void release(){try{if(lock!=null&&lock.isHeld())lock.release();}catch(Exception ignored){}lock=null;}
    private static void close(Closeable c){if(c!=null)try{c.close();}catch(Exception ignored){}}
    synchronized void halt(String text){
        if(stopped)return;
        stopReason=text;stopped=true;
        if(this==running)state=new State(ENDING,"","",0);
        close(listener);Socket current=socket;
        if(session!=null)handler.postDelayed(()->close(current),1250);else close(current);
    }
    void playing(long since,boolean resumed){
        if(resumed)flash("Port yenilendi. Ses aktarımı sürüyor.");
        publish(LIVE,"","",since);notifyState();
    }
    void recover(int cause,long time){
        String note=cause==Wire.NOISE?"Cızırtı belirtisi algılandı.":cause==Wire.BUFFER?"Ses tamponu yenileniyor.":
                cause==Wire.CAPTURE?"Windows ses akışı yeniden açılıyor.":cause==Wire.MANUAL?"Ses kısa süreliğine durdu.":"Ses hattında kesinti algılandı.";
        boolean entering=state.stage!=RENEW;
        publish(RENEW,"",note,time);notifyState();
        if(entering)handler.post(()->{
            if(!visible&&!stopped&&state.stage==RENEW){
                try{android.widget.Toast.makeText(this,REFRESHING,android.widget.Toast.LENGTH_SHORT).show();}
                catch(RuntimeException ignored){}
            }
        });
    }
    private synchronized void publish(int stage,String pin,String note,long time){
        if(!stopped && running==this)state=new State(stage,pin,note,time);
    }
    private String listen()throws Exception{
        String code=String.format(Locale.ROOT,"%06d",new SecureRandom().nextInt(1000000));
        InetAddress selected=UsbRoute.usbAddress();
        ServerSocket server=listener=new ServerSocket();server.setReuseAddress(true);
        server.bind(new InetSocketAddress(selected!=null?selected:InetAddress.getByAddress(new byte[4]),Wire.PORT),2);
        server.setSoTimeout(650);
        long until=SystemClock.elapsedRealtime()+PAIR_TIME;
        publish(WAIT,code,"",until);int failed=0;
        while(!stopped){
            if(SystemClock.elapsedRealtime()>=until)return "Kodun süresi doldu. Yeni bir kod alabilirsin.";
            Socket peer;
            try{peer=server.accept();}catch(SocketTimeoutException e){continue;}
            socket=peer;
            try{
                if(stopped)break;
                if(!UsbRoute.accepts(peer,selected))continue;
                try(Wire wire=new Wire(peer)){
                    try{wire.verify(code);}
                    catch(Wire.OldVersion e){publish(WAIT,code,"Bilgisayarda Tını "+APP_VERSION+" sürümünü aç.",until);continue;}
                    catch(Wire.BadCode e){
                        if(++failed>=3)return "Üç kez yanlış kod girildi. Yeni bir kod al.";
                        publish(WAIT,code,"Kod uyuşmadı. Bilgisayarda tekrar dene.",until);continue;
                    }catch(IOException|GeneralSecurityException e){continue;}
                    if(stopped)break;
                    if(SystemClock.elapsedRealtime()>=until)return "Kodun süresi doldu. Yeni bir kod alabilirsin.";
                    publish(VERIFY,"","",0);close(server);listener=null;hold();
                    session=new Session(this,wire,peer);session.run();
                    return "Bilgisayar aktarımı sonlandırdı.";
                }
            }finally{close(peer);socket=null;session=null;}
        }
        return "";
    }
    private void receive(){
        String result;
        try{result=listen();}
        catch(Speaker.Unavailable e){result=e.getMessage();}
        catch(BindException e){result="USB alıcısı açılamadı. Paylaşımı açtıktan sonra yeniden dene.";}
        catch(SocketTimeoutException e){result="Bilgisayar yanıt vermedi. Bağlantıyı yeniden kur.";}
        catch(GeneralSecurityException e){result="Ses bağlantısı doğrulanamadı. Tekrar eşleştir.";}
        catch(IOException e){result="Bağlantı kesildi. Kabloyu ve USB paylaşımını kontrol et.";}
        catch(Exception e){result="Alıcı açılamadı. USB bağlantısını ve Android ses çıkışını kontrol et.";}
        finally{close(listener);close(socket);listener=null;socket=null;release();}
        final String message=result;
        handler.post(()->{
            if(PhoneService.this!=running)return;
            String note=stopped?stopReason:message;
            clearMedia();running=null;level=0;network=null;stopForeground(STOP_FOREGROUND_REMOVE);stopSelf();
            state=new State(IDLE,"",note,0);
        });
    }
    private void clearMedia(){
        handler.removeCallbacks(updateNotification);if(pad!=null){pad.close();pad=null;}
    }
    @Override public void onTaskRemoved(Intent root){halt("");super.onTaskRemoved(root);}
    @Override public void onDestroy(){
        clearMedia();if(running==this){halt("");running=null;state=new State(IDLE,"","",0);}super.onDestroy();
    }
}
