package tr.tini.usb;

import android.content.*;
import android.media.*;
import android.media.session.*;
import android.os.*;
import android.view.KeyEvent;
import static tr.tini.usb.Wire.*;

/** Android medya tuşlarının sahibi yalnız açık bir USB oturumudur.
 * Arama tuşlarına, başka uygulamalara ya da klavye girdilerine erişmez. */
final class MediaPad extends MediaSession.Callback implements AutoCloseable {
    private final PhoneService service;
    private final Handler handler=new Handler(Looper.getMainLooper());
    private final AudioManager audio;
    private final MediaSession session;
    private int count,previousVolume=-1,route=-1;
    private boolean closed;
    private long quietUntil;
    private final Runnable tap=()->{
        if(!closed && count>0)send(count==1?TOGGLE:count==2?NEXT:PREV);count=0;
    };
    MediaPad(PhoneService app){
        service=app;audio=app.getSystemService(AudioManager.class);
        session=new MediaSession(app,"Tını USB");
        session.setFlags(MediaSession.FLAG_HANDLES_MEDIA_BUTTONS|MediaSession.FLAG_HANDLES_TRANSPORT_CONTROLS);
        session.setPlaybackToLocal(new AudioAttributes.Builder().setUsage(AudioAttributes.USAGE_MEDIA)
                .setContentType(AudioAttributes.CONTENT_TYPE_MUSIC).build());
        session.setCallback(this,handler);
        session.setMetadata(new MediaMetadata.Builder().putString(MediaMetadata.METADATA_KEY_TITLE,"Tını · Bilgisayar sesi")
                .putString(MediaMetadata.METADATA_KEY_ARTIST,"USB ses aktarımı").build());
        update();session.setActive(true);handler.post(sampleVolume);
    }
    MediaSession.Token token(){return session.getSessionToken();}
    void update(){
        if(closed)return;
        boolean paused=PhoneService.paused;
        int state=PhoneService.state.stage==PhoneService.RENEW?PlaybackState.STATE_BUFFERING:
                paused?PlaybackState.STATE_PAUSED:PlaybackState.STATE_PLAYING;
        long actions=PlaybackState.ACTION_PLAY|PlaybackState.ACTION_PAUSE|PlaybackState.ACTION_PLAY_PAUSE|
                PlaybackState.ACTION_SKIP_TO_PREVIOUS|PlaybackState.ACTION_SKIP_TO_NEXT|PlaybackState.ACTION_STOP|
                PlaybackState.ACTION_FAST_FORWARD|PlaybackState.ACTION_REWIND;
        session.setPlaybackState(new PlaybackState.Builder().setActions(actions)
                .setState(state,PlaybackState.PLAYBACK_POSITION_UNKNOWN,paused?0f:1f).build());
    }
    private void send(int key){if(!closed)service.command(key,0);}
    @Override public void onPlay(){send(PLAY);}
    @Override public void onPause(){send(PAUSE);}
    @Override public void onSkipToNext(){send(NEXT);}
    @Override public void onSkipToPrevious(){send(PREV);}
    @Override public void onFastForward(){send(FORWARD);}
    @Override public void onRewind(){send(REWIND);}
    @Override public void onStop(){send(STOP_MEDIA);}
    @Override public boolean onMediaButtonEvent(Intent intent){
        KeyEvent event=intent.getParcelableExtra(Intent.EXTRA_KEY_EVENT);
        return (event!=null && handle(event))||super.onMediaButtonEvent(intent);
    }
    boolean handle(KeyEvent e){
        if(closed)return false;
        int code=e.getKeyCode();boolean down=e.getAction()==KeyEvent.ACTION_DOWN;
        if(code==KeyEvent.KEYCODE_VOLUME_UP || code==KeyEvent.KEYCODE_VOLUME_DOWN || code==KeyEvent.KEYCODE_VOLUME_MUTE){
            // Bazı Bluetooth modelleri doğrudan bu olayı gönderir. Çoğunluk Android'in
            // STREAM_MUSIC sesini kendisi ayarlar; iki yolda da tek kaynaktan örnekle.
            if(down && audio!=null && (code!=KeyEvent.KEYCODE_VOLUME_MUTE||e.getRepeatCount()==0)){
                int dir=code==KeyEvent.KEYCODE_VOLUME_UP?AudioManager.ADJUST_RAISE:
                        code==KeyEvent.KEYCODE_VOLUME_DOWN?AudioManager.ADJUST_LOWER:AudioManager.ADJUST_TOGGLE_MUTE;
                try{audio.adjustStreamVolume(AudioManager.STREAM_MUSIC,dir,AudioManager.FLAG_SHOW_UI);}catch(Exception ignored){return false;}
            }
            return true;
        }
        if(code==KeyEvent.KEYCODE_HEADSETHOOK || code==KeyEvent.KEYCODE_MEDIA_PLAY_PAUSE){
            if(down && e.getRepeatCount()==0){
                handler.removeCallbacks(tap);count++;
                if(count>=3)tap.run();else handler.postDelayed(tap,295);
            }
            return true;
        }
        int key;
        switch(code){
            case KeyEvent.KEYCODE_MEDIA_PLAY:key=PLAY;break;
            case KeyEvent.KEYCODE_MEDIA_PAUSE:key=PAUSE;break;
            case KeyEvent.KEYCODE_MEDIA_NEXT:key=NEXT;break;
            case KeyEvent.KEYCODE_MEDIA_PREVIOUS:key=PREV;break;
            case KeyEvent.KEYCODE_MEDIA_STOP:key=STOP_MEDIA;break;
            case KeyEvent.KEYCODE_MEDIA_FAST_FORWARD:case KeyEvent.KEYCODE_MEDIA_SKIP_FORWARD:key=FORWARD;break;
            case KeyEvent.KEYCODE_MEDIA_REWIND:case KeyEvent.KEYCODE_MEDIA_SKIP_BACKWARD:key=REWIND;break;
            default:return false;
        }
        if(down && e.getRepeatCount()==0)send(key);return true;
    }
    void changing(){quietUntil=SystemClock.elapsedRealtime()+620;previousVolume=-1;}
    /** Medya düğmesi olarak iletilmeyen Bluetooth mutlak ses ve yan tuşlar.
     * Çıkışın kendi kayıtlı düzeyi, kullanıcı düğmeye basmış gibi aktarılmaz. */
    private final Runnable sampleVolume=new Runnable(){public void run(){
        if(closed||audio==null)return;
        try{
            long time=SystemClock.elapsedRealtime();int next=PhoneService.activeOutput;
            if(next!=0&&next!=route){route=next;quietUntil=Math.max(quietUntil,time+420);previousVolume=-1;}
            int max=audio.getStreamMaxVolume(AudioManager.STREAM_MUSIC);
            int min=Build.VERSION.SDK_INT>=28?audio.getStreamMinVolume(AudioManager.STREAM_MUSIC):0;
            int value=audio.isStreamMute(AudioManager.STREAM_MUSIC)?0:audio.getStreamVolume(AudioManager.STREAM_MUSIC);
            int vol=Math.max(0,Math.min(100,Math.round(100f*(value-min)/Math.max(1,max-min))));
            if(previousVolume>=0 && vol!=previousVolume && time>=quietUntil && (PhoneService.state.stage==PhoneService.LIVE||PhoneService.state.stage==PhoneService.RENEW))service.command(VOLUME,vol);
            previousVolume=vol;
        }catch(Exception ignored){}
        handler.postDelayed(this,155);
    }};
    @Override public void close(){
        closed=true;handler.removeCallbacksAndMessages(null);
        try{session.setActive(false);}catch(Exception ignored){}session.release();
    }
}
