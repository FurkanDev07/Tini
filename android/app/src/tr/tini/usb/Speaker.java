package tr.tini.usb;

import android.media.*;
import android.os.*;
import java.io.IOException;
import java.util.concurrent.atomic.AtomicBoolean;

/** Odak ve aygıt dinleyicisi aktarım boyunca yaşar. Her dönem kendi
 * AudioTrack nesnesini, saatini, çalma iş parçacığını ve tamponlarını alır. */
final class Speaker implements AutoCloseable {
    static final class Unavailable extends IOException{Unavailable(String msg){super(msg);}}
    private final PhoneService service;
    private final AudioManager manager;
    private final AudioAttributes attrs=new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA)
            .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build();
    private final Handler main=new Handler(Looper.getMainLooper());
    private final AtomicBoolean devicesChanged=new AtomicBoolean(true);
    private final AudioDeviceCallback devices=new AudioDeviceCallback(){
        private void changed(AudioDeviceInfo[] change){
            devicesChanged.set(true);
            for(AudioDeviceInfo d:change)if(d.isSink()){service.routeChanging();break;}
        }
        @Override public void onAudioDevicesAdded(AudioDeviceInfo[] added){changed(added);}
        @Override public void onAudioDevicesRemoved(AudioDeviceInfo[] removed){changed(removed);}
    };
    private volatile boolean paused,duck,disposed;
    private AudioFocusRequest focus;
    private boolean registered;
    Speaker(PhoneService owner){service=owner;manager=owner.getSystemService(AudioManager.class);}
    private void focusChanged(int what){
        if(disposed)return;
        if(what==AudioManager.AUDIOFOCUS_LOSS){
            paused=true;service.halt("Başka bir uygulama ses çıkışını devraldı. Yeniden bağlanabilirsin.");
        }else if(what==AudioManager.AUDIOFOCUS_GAIN){paused=false;duck=false;devicesChanged.set(true);}
        else if(what==AudioManager.AUDIOFOCUS_LOSS_TRANSIENT)paused=true;
        else if(what==AudioManager.AUDIOFOCUS_LOSS_TRANSIENT_CAN_DUCK)duck=true;
    }
    void start()throws Exception{
        if(manager==null)throw new Unavailable("Android ses yöneticisi açılamadı.");
        focus=new AudioFocusRequest.Builder(AudioManager.AUDIOFOCUS_GAIN).setAudioAttributes(attrs)
                .setOnAudioFocusChangeListener(this::focusChanged,main).setWillPauseWhenDucked(true).build();
        if(manager.requestAudioFocus(focus)!=AudioManager.AUDIOFOCUS_REQUEST_GRANTED)
            throw new Unavailable("Ses çıkışı kullanımda. Aramayı veya diğer oynatıcıyı kapatıp tekrar dene.");
        try{manager.registerAudioDeviceCallback(devices,main);registered=true;}catch(RuntimeException ignored){}
    }
    @Override public void close(){
        disposed=true;
        if(registered)try{manager.unregisterAudioDeviceCallback(devices);}catch(RuntimeException ignored){}
        if(focus!=null&&manager!=null)try{manager.abandonAudioFocusRequest(focus);}catch(RuntimeException ignored){}
    }
    final class Stream implements Runnable {
        private final AtomicBoolean routeChanged=new AtomicBoolean(true);
        private final AudioRouting.OnRoutingChangedListener routed=output->routeChanged.set(true);
        private AudioTrack track;
        private int[] lastIds;
        private int preferred,actual;
        private long nextDevices,nextRoute,guardUntil;
        private float volume=-1;
        final Reservoir ring=new Reservoir();
        final Thread thread=new Thread(this,"Tini-Player");
        volatile boolean stopping,started;
        volatile int fault;
        volatile boolean shaky;
        volatile long lastIssue;
        private int failures;
        void stop(){stopping=true;ring.close();}
        boolean ending(){return stopping||disposed||service.cancelled();}
        private void openTrack()throws Unavailable{
            int mask=AudioFormat.CHANNEL_OUT_STEREO,encoding=AudioFormat.ENCODING_PCM_16BIT;
            int min=AudioTrack.getMinBufferSize(Wire.RATE,mask,encoding);
            if(min<=0)throw new Unavailable("48 kHz stereo medya çıkışı açılamadı.");
            AudioFormat fmt=new AudioFormat.Builder().setSampleRate(Wire.RATE).setChannelMask(mask).setEncoding(encoding).build();
            track=new AudioTrack.Builder().setAudioAttributes(attrs).setAudioFormat(fmt)
                .setTransferMode(AudioTrack.MODE_STREAM).setBufferSizeInBytes(Math.max(min,Wire.AUDIO_BYTES*8)).build();
            if(track.getState()!=AudioTrack.STATE_INITIALIZED)throw new Unavailable("Medya çıkışı başlatılamadı.");
            preferred=actual=0;guardUntil=0;volume=-1;lastIds=null;track.setVolume(0f);
            try{track.setBufferSizeInFrames(Wire.SAMPLES*5);}catch(RuntimeException ignored){}
            if(Build.VERSION.SDK_INT>=31)try{track.setStartThresholdInFrames(Math.min(track.getBufferSizeInFrames(),Wire.SAMPLES*3));}catch(RuntimeException ignored){}
            try{track.addOnRoutingChangedListener(routed,main);}catch(RuntimeException ignored){}
            devicesChanged.set(false);chooseDevice(SystemClock.elapsedRealtime());routeChanged.set(true);
        }
        private AudioDeviceInfo route(){
            try{return track.getRoutedDevice();}catch(RuntimeException e){return null;}
        }
        private void chooseDevice(long now){
            nextDevices=now+(registered?2200:400);
            AudioDeviceInfo[] sinks;
            try{sinks=manager.getDevices(AudioManager.GET_DEVICES_OUTPUTS);}catch(RuntimeException e){return;}
            int[] ids=new int[sinks.length],types=new int[sinks.length];
            for(int i=0;i<sinks.length;i++){
                AudioDeviceInfo d=sinks[i];if(!d.isSink())continue;
                ids[i]=d.getId();types[i]=d.getType();
            }
            AudioDeviceInfo current=route();
            int currentId=current==null?0:current.getId();
            int pos=MediaRoute.choose(ids,types,lastIds,currentId);
            lastIds=ids;
            AudioDeviceInfo wanted=pos<0?null:sinks[pos];int id=pos<0?0:ids[pos];
            // Nötr tercih, sistemin normal medya yönlendirmesidir. Android zaten
            // doğru aygıttaysa gereksiz yeniden oluşturma veya zorlama yapılmaz.
            if(preferred==id || (preferred==0 && id==currentId))return;
            try{
                if(track.setPreferredDevice(wanted))preferred=id;
                else{track.setPreferredDevice(null);preferred=0;}
            }catch(RuntimeException ignored){
                try{track.setPreferredDevice(null);}catch(RuntimeException ignoredAgain){}
                preferred=0;
            }
            // Sadece bu akışın sesini, yeni çıkış devreye girene kadar kısa süre tut.
            guardUntil=(preferred!=0 && currentId!=preferred)?now+450:0;
            routeChanged.set(true);nextRoute=0;
        }
        private void observe(long now){
            AudioDeviceInfo d=route();
            if(d!=null){
                actual=d.getType();
                if(d.getId()==preferred || MediaRoute.priority(actual)>0)guardUntil=0;
            }else if(preferred==0 && MediaRoute.priority(actual)>0 && lastIds!=null && lastIds.length==0)actual=0;
            if(!stopping)service.output(actual);
            nextRoute=now+(guardUntil>now?35:380);
        }
        private void adjust(long now){
            float v=(paused||guardUntil>now)?0f:(PhoneService.gain/100f)*(duck?.24f:1f);
            if(v!=volume){
                if(track.setVolume(v)!=AudioTrack.SUCCESS)throw new IllegalStateException("Volume");
                volume=v;
            }
        }
        private void closeTrack(){
            AudioTrack old=track;track=null;
            if(old==null)return;
            try{old.removeOnRoutingChangedListener(routed);}catch(RuntimeException ignored){}
            try{old.setVolume(0f);old.pause();old.flush();}catch(RuntimeException ignored){}
            try{old.release();}catch(RuntimeException ignored){}
        }
        /** Her kısmi yazmanın tam olarak kaldığı konumdan devam edilir.
         * AudioTrack doluysa bekleyen iş parçacığı şifreli aktarımı engellemez. */
        private void render()throws Exception{
            final byte[] in=new byte[Wire.AUDIO_BYTES],out=new byte[Wire.AUDIO_BYTES+16];
            Reservoir.Clock clock=new Reservoir.Clock();
            boolean playing=false;long written=0,runStart=0,window=0,lastGap=0,progress=0;
            int incidents=0,underruns=0,dropped=0;
            int size=track.getBufferSizeInFrames();
            int capacity=Math.max(track.getBufferCapacityInFrames(),size);
            long headBase=0;
            int prime=Math.max(3,Math.min(7,(size+479)/480));
            clock.target=480*(prime+1);
            int gapWindows=0,fade=0,firstBlocks=0;
            while(!ending()){
                long now=SystemClock.elapsedRealtime();
                if(devicesChanged.getAndSet(false)||now>=nextDevices)chooseDevice(now);
                if(routeChanged.getAndSet(false)||now>=nextRoute)observe(now);
                int n=ring.take(in,playing?1:prime);
                if(n<0||ending())break;
                if(n==0)continue;
                now=SystemClock.elapsedRealtime();
                adjust(now);
                long head=Integer.toUnsignedLong(track.getPlaybackHeadPosition());
                // Çıkış değişiminde bazı sürücüler oynatma sayacını başa alır.
                // Bu, gerçekten kuyrukta saniyelerce ses olduğu anlamına gelmez.
                long diff=(written-head+headBase)&0xffffffffL;
                if(diff>capacity+960L){
                    diff=Math.max(0,size-480);headBase=head+diff-written;
                }
                int buffered=(int)Math.min(480*24,diff);
                int frames=clock.count(n*480+buffered);
                Reservoir.Clock.render(in,out,frames);
                // Rampeyle başla: port yenileme sonrasında ani bir klik olmasın.
                if(fade<720){
                    for(int f=0;f<frames && fade<720;f++,fade++)for(int c=0;c<4;c+=2){
                        int j=4*f+c;Reservoir.Clock.write(out,j,Reservoir.Clock.sample(out,j)*fade/720);
                    }
                }
                int off=0,limit=frames*4;progress=now;
                while(off<limit&&!ending()){
                    int k=track.write(out,off,limit-off,AudioTrack.WRITE_NON_BLOCKING);
                    if(k<0)throw new IllegalStateException("AudioTrack");
                    if(k>0){off+=k;written+=k/4;progress=SystemClock.elapsedRealtime();}
                    if(!playing && (k==0 || written>=Math.min(size,480*3))){
                        track.play();runStart=window=SystemClock.elapsedRealtime();playing=true;
                        observe(runStart);adjust(runStart);underruns=track.getUnderrunCount();
                        dropped=ring.lost();started=true;progress=runStart;
                    }
                    if(k==0){if(SystemClock.elapsedRealtime()-progress>950)throw new IllegalStateException("AudioTrack stalled");SystemClock.sleep(1);}
                }
                if(!playing||ending())continue;
                if((++firstBlocks&7)!=0)continue;
                if(track.getPlayState()!=AudioTrack.PLAYSTATE_PLAYING)track.play();
                int u=track.getUnderrunCount(),d=ring.lost();now=SystemClock.elapsedRealtime();
                if(now-runStart>3500 && !paused && PhoneService.lastSound>0 && now-PhoneService.lastSound<1100){
                    if((u>underruns||d>dropped)&&now-lastGap>170){incidents++;lastIssue=lastGap=now;}
                    if(now-window>=3500){
                        if(incidents>=4)gapWindows++;else gapWindows=0;
                        if(gapWindows>=2){shaky=true;gapWindows=0;}
                        incidents=0;window=now;
                    }
                }else{window=now;incidents=gapWindows=0;}
                if(now-runStart>8000)failures=0;
                underruns=u;dropped=d;
            }
        }
        @Override public void run(){
            try{android.os.Process.setThreadPriority(android.os.Process.THREAD_PRIORITY_AUDIO);}catch(Exception ignored){}
            while(!ending()){
                try{openTrack();render();return;}
                catch(Exception e){if(ending())return;if(++failures>=3){fault=Wire.BUFFER;return;}}
                finally{closeTrack();}
                SystemClock.sleep(70L*failures);
            }
        }
    }
}
