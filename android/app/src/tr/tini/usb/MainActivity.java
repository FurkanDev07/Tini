package tr.tini.usb;

import android.Manifest;
import android.app.*;
import android.content.*;
import android.content.pm.PackageManager;
import android.content.res.ColorStateList;
import android.graphics.*;
import android.graphics.drawable.*;
import android.media.*;
import android.os.*;
import android.provider.Settings;
import android.util.TypedValue;
import android.view.*;
import android.widget.*;
import java.util.Locale;
import static tr.tini.usb.PhoneService.*;

public final class MainActivity extends Activity {
    private static final int BG=0xff191919,PANEL=0xff242424,FG=0xfffdfffb,SUB=0xffc9ccc4,LEAF=0xff8cd24e,PALE=0xffaee377,
            LINE=0xff393939,TINT=0xff293820, MATCH=-1, WRAP=-2;
    private final Handler main=new Handler(Looper.getMainLooper());
    private LinearLayout root;
    private ScrollView scroll;
    private TextView clock,volumeLabel,activityText,outputLabel,heading;
    private View action;
    private Transport toggle;
    private boolean lastPaused;
    private State previous;
    private boolean resumed,tablet;
    private int usable,shownOutput=-1;
    int dp(float v){return Math.round(v*getResources().getDisplayMetrics().density);}
    LinearLayout.LayoutParams box(int w,int h){return new LinearLayout.LayoutParams(w,h);}
    LinearLayout.LayoutParams fill(int h){return box(MATCH,h);}
    LinearLayout column(){LinearLayout v=new LinearLayout(this);v.setOrientation(LinearLayout.VERTICAL);return v;}
    LinearLayout row(){LinearLayout v=new LinearLayout(this);v.setOrientation(LinearLayout.HORIZONTAL);v.setGravity(Gravity.CENTER_VERTICAL);return v;}
    GradientDrawable bg(int color,int radius,int line){
        GradientDrawable d=new GradientDrawable();d.setColor(color);d.setCornerRadius(dp(radius));if(line!=0)d.setStroke(dp(1),line);return d;
    }
    Drawable press(int color,int radius,int line){
        return new RippleDrawable(ColorStateList.valueOf(color==LEAF?0x35191919:0x328cd24e),bg(color,radius,line),bg(FG,radius,0));
    }
    TextView text(String s,float px,int color,boolean bold){
        TextView t=new TextView(this);t.setText(s);t.setTextColor(color);t.setTextSize(TypedValue.COMPLEX_UNIT_SP,px);
        t.setTypeface(Typeface.create(bold?"sans-serif-medium":"sans-serif",Typeface.NORMAL));
        t.setIncludeFontPadding(false);t.setGravity(Gravity.CENTER_VERTICAL|Gravity.START);t.setLineSpacing(dp(2),1f);return t;
    }
    TextView line(LinearLayout at,String s,float px,int color,boolean bold,int gap){
        TextView t=text(s,px,color,bold);t.setGravity(Gravity.CENTER);LinearLayout.LayoutParams lp=fill(WRAP);lp.topMargin=dp(gap);at.addView(t,lp);return t;
    }
    Button button(String s,boolean primary,View.OnClickListener click){
        Button b=new Button(this);b.setAllCaps(false);b.setText(s);b.setTextSize(TypedValue.COMPLEX_UNIT_SP,16);b.setLetterSpacing(0f);
        b.setTextColor(primary?BG:FG);b.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));b.setGravity(Gravity.CENTER);
        b.setStateListAnimator(null);b.setPadding(dp(8),dp(9),dp(8),dp(9));b.setMinimumHeight(dp(55));b.setBackground(press(primary?LEAF:PANEL,15,primary?0:LINE));
        b.setOnClickListener(click);return b;
    }
    void gap(LinearLayout at,int height){at.addView(new Space(this),fill(dp(height)));}
    void spring(LinearLayout at,float weight){at.addView(new Space(this),new LinearLayout.LayoutParams(0,0,weight));}
    void bar(LinearLayout at){
        LinearLayout top=row();
        ImageView mark=new ImageView(this);mark.setImageResource(R.drawable.mark);mark.setBackground(bg(LEAF,11,0));mark.setPadding(-dp(4),-dp(4),-dp(4),-dp(4));
        top.addView(mark,box(dp(37),dp(37)));
        TextView name=text("Tını",26,FG,true);name.setTypeface(Typeface.DEFAULT_BOLD);name.setLetterSpacing(-.045f);name.setPadding(dp(11),0,0,0);top.addView(name);
        spring(top,1);TextView pill=text("ALICI",11,PALE,true);pill.setLetterSpacing(.10f);pill.setBackground(bg(TINT,8,0));pill.setPadding(dp(11),dp(5),dp(11),dp(5));top.addView(pill);
        View space=new Space(this);top.addView(space,box(dp(10),0));
        TextView help=text("?",18,SUB,true);help.setGravity(Gravity.CENTER);help.setBackground(press(PANEL,20,LINE));help.setContentDescription("Yardım");help.setOnClickListener(v->guide());top.addView(help,box(dp(39),dp(39)));
        at.addView(top,fill(dp(55)));
    }
    void step(LinearLayout parent,String number,String title,String detail,boolean nav){
        LinearLayout r=row();r.setPadding(dp(15),dp(14),dp(15),dp(14));
        TextView num=text(number,14,PALE,true);num.setGravity(Gravity.CENTER);num.setBackground(bg(TINT,12,0));r.addView(num,box(dp(33),dp(33)));
        LinearLayout words=column();words.setPadding(dp(13),0,0,0);words.addView(text(title,15,nav?PALE:FG,true),fill(WRAP));
        TextView sub=text(detail,13,SUB,false);sub.setPadding(0,dp(4),0,0);words.addView(sub,fill(WRAP));r.addView(words,new LinearLayout.LayoutParams(0,WRAP,1));
        if(nav){TextView arrow=text("›",25,PALE,false);arrow.setPadding(dp(6),0,0,0);r.addView(arrow);r.setBackground(press(0,14,0));r.setOnClickListener(v->usbSettings());}
        parent.addView(r,fill(WRAP));
    }
    void rule(LinearLayout at){View v=new View(this);v.setBackgroundColor(LINE);LinearLayout.LayoutParams lp=fill(dp(1));lp.setMargins(dp(15),0,dp(15),0);at.addView(v,lp);}
    void footer(LinearLayout parent,int st){
        String s=st==LIVE?"Durdurunca bilgisayarın önceki ses ayarına dönülür.":"Şifreli USB bağlantısı  ·  Mikrofon kullanılmaz";
        line(parent,s,12.6f,SUB,false,15);
    }
    void slider(LinearLayout parent){
        LinearLayout panel=column();panel.setBackground(bg(PANEL,18,LINE));panel.setPadding(dp(18),dp(16),dp(18),dp(13));
        LinearLayout out=row();out.addView(text("Ses çıkışı",14,SUB,false));
        outputLabel=text("",14,PALE,true);outputLabel.setGravity(Gravity.END|Gravity.CENTER_VERTICAL);
        outputLabel.setAccessibilityLiveRegion(View.ACCESSIBILITY_LIVE_REGION_POLITE);outputLabel.setPadding(dp(8),0,0,0);
        out.addView(outputLabel,new LinearLayout.LayoutParams(0,WRAP,1));panel.addView(out,fill(WRAP));
        gap(panel,13);View divider=new View(this);divider.setBackgroundColor(LINE);panel.addView(divider,fill(dp(1)));gap(panel,13);
        LinearLayout lab=row();lab.addView(text("Uygulama sesi",15,FG,true));spring(lab,1);volumeLabel=text("%"+gain,15,PALE,true);lab.addView(volumeLabel);panel.addView(lab,fill(WRAP));
        SeekBar seek=new SeekBar(this);seek.setContentDescription("Tını ses düzeyi");seek.setMax(100);seek.setProgress(gain);seek.setPadding(dp(8),0,dp(8),0);
        seek.setProgressTintList(ColorStateList.valueOf(LEAF));seek.setThumbTintList(ColorStateList.valueOf(LEAF));
        seek.setOnSeekBarChangeListener(new SeekBar.OnSeekBarChangeListener(){
            public void onProgressChanged(SeekBar v,int n,boolean user){if(user){gain=n;volumeLabel.setText("%"+n);}}
            public void onStartTrackingTouch(SeekBar s){}
            public void onStopTrackingTouch(SeekBar s){getSharedPreferences("sound",MODE_PRIVATE).edit().putInt("gain",gain).apply();}
        });panel.addView(seek,fill(dp(47)));panel.addView(text("Medya sesindeki değişiklikler PC’ye de iletilir.",13,SUB,false));parent.addView(panel,fill(WRAP));
    }
    private void controls(LinearLayout at){
        LinearLayout row=row();
        for(int key:new int[]{Wire.PREV,Wire.TOGGLE,Wire.NEXT}){
            Transport b=new Transport(this,key);boolean primary=key==Wire.TOGGLE;
            if(primary){toggle=b;lastPaused=paused;}
            b.setBackground(press(primary?LEAF:PANEL,25,primary?0:LINE));
            LinearLayout.LayoutParams lp=box(dp(48),dp(48));lp.rightMargin=dp(6);row.addView(b,lp);
        }
        spring(row,1);
        TextView renew=text("Portu yenile",usable<340?13:14,PALE,true);
        renew.setPadding(dp(10),dp(8),dp(10),dp(8));renew.setGravity(Gravity.CENTER);renew.setMinHeight(dp(48));
        renew.setBackground(press(TINT,15,0));renew.setOnClickListener(v->PhoneService.requestRenew());
        row.addView(renew,box(WRAP,WRAP));gap(at,14);at.addView(row,fill(WRAP));
    }
    @Override public boolean dispatchKeyEvent(KeyEvent e){
        int k=e.getKeyCode();
        if(k!=KeyEvent.KEYCODE_VOLUME_UP&&k!=KeyEvent.KEYCODE_VOLUME_DOWN&&k!=KeyEvent.KEYCODE_VOLUME_MUTE&&PhoneService.key(e))return true;
        return super.dispatchKeyEvent(e);
    }
    private String liveTitle(int type){
        if(MediaRoute.headphones(type))return "Ses kulaklıkta";
        if(MediaRoute.bt(type))return "Ses Bluetooth’ta";
        if(MediaRoute.local(type))return tablet?"Ses tablette":"Ses telefonda";
        return "Ses aktarılıyor";
    }
    private void render(State s){
        previous=s;toggle=null;clock=null;activityText=null;volumeLabel=null;outputLabel=null;shownOutput=-1;
        root.removeAllViews();root.setGravity(Gravity.CENTER_HORIZONTAL);
        boolean live=s.stage==LIVE,wait=s.stage==WAIT,renew=s.stage==RENEW;
        if(wait)getWindow().addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);else getWindow().clearFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        int pad=usable<360?18:24;root.setPadding(dp(pad),dp(10),dp(pad),dp(19));bar(root);
        spring(root,.5f);gap(root,6);
        int height=getResources().getConfiguration().screenHeightDp;
        int visual=live?(height>=770?160:height>=690?125:90):height>=730?177:136;
        root.addView(new Figure(this,s.stage),fill(dp(visual)));gap(root,5);
        String title=renew?REFRESHING:live?liveTitle(activeOutput):wait?"Kodu bilgisayara gir":s.stage==IDLE?"Bilgisayarını dinle":s.stage==ENDING?"Durduruluyor…":s.stage==VERIFY?"Bağlantı kuruluyor…":"Alıcı açılıyor…";
        heading=line(root,title,renew?23:usable<355?25:28,renew?PALE:FG,true,3);heading.setTypeface(Typeface.DEFAULT_BOLD);heading.setLetterSpacing(-.038f);
        if(s.stage==IDLE){
            line(root,"Video ve müzikleri "+(tablet?"tabletinin":"telefonunun")+" hoparlöründen veya bağlı kulaklığından dinle.",15,SUB,false,10);
            gap(root,22);LinearLayout help=column();help.setBackground(bg(PANEL,18,LINE));
            step(help,"1","Kabloyu bağla","Veri aktarabilen bir USB kablosu kullan.",false);rule(help);
            step(help,"2","USB internet paylaşımını aç","Ayarlara git · PC mobil veri kullanabilir.",true);root.addView(help,fill(WRAP));
        }else if(wait){
            line(root,"Windows’ta Tını "+APP_VERSION+" sürümünü aç. Kodu gir ve “Sesi aktar” düğmesine tıkla.",15,SUB,false,10);
            gap(root,22);LinearLayout panel=column();panel.setPadding(dp(6),dp(14),dp(6),dp(15));panel.setBackground(bg(PANEL,20,LINE));
            String display=s.pin.substring(0,3)+"  "+s.pin.substring(3);
            TextView pin=line(panel,display,usable<340?34:41,PALE,true,0);pin.setLetterSpacing(.058f);pin.setTypeface(Typeface.create("sans-serif-medium",Typeface.NORMAL));
            pin.setTextLocale(Locale.US);pin.setContentDescription("Eşleştirme kodun: "+s.pin.replace(""," "));
            clock=line(panel,"",13,SUB,false,6);root.addView(panel,fill(WRAP));
            TextView settings=line(root,"USB paylaşım ayarları  ›",14,PALE,true,6);settings.setPadding(dp(8),dp(9),dp(8),dp(9));settings.setBackground(press(0,10,0));settings.setOnClickListener(v->usbSettings());
        }else if(live){
            clock=line(root,"",15,PALE,true,10);activityText=line(root,"Ses bekleniyor…",14,SUB,false,12);
            gap(root,16);slider(root);controls(root);
        }else if(renew){
            line(root,"Bilgisayar sessizde. Yeni ses hattı hazır olduğunda aktarım otomatik devam edecek.",15,SUB,false,12);
            gap(root,17);ProgressBar waitBar=new ProgressBar(this,null,android.R.attr.progressBarStyleHorizontal);
            waitBar.setIndeterminate(true);waitBar.setIndeterminateTintList(ColorStateList.valueOf(LEAF));root.addView(waitBar,fill(dp(12)));
        }else{line(root,"Lütfen kısa bir süre bekle.",15,SUB,false,10);}
        if(!s.note.isEmpty())line(root,s.note,14,PALE,true,14);
        spring(root,1);gap(root,22);
        if(s.stage==IDLE)action=button("Eşleştirme kodu al",true,v->startPairing());
        else {action=button(live||renew?"Aktarımı durdur":"Vazgeç",live||renew,v->PhoneService.requestStop());action.setEnabled(s.stage!=ENDING);}
        root.addView(action,fill(WRAP));footer(root,s.stage);scroll.scrollTo(0,0);
    }
    private void usbSettings(){
        for(String target:new String[]{"android.settings.TETHER_SETTINGS",Settings.ACTION_WIRELESS_SETTINGS,Settings.ACTION_SETTINGS}){
            try{startActivity(new Intent(target));return;}catch(Exception ignored){ }
        }
        Toast.makeText(this,"Ayarlar’da USB internet paylaşımını ara.",Toast.LENGTH_LONG).show();
    }
    private void startPairing(){
        if(Build.VERSION.SDK_INT>=33 && checkSelfPermission(Manifest.permission.POST_NOTIFICATIONS)!=PackageManager.PERMISSION_GRANTED && !getPreferences(MODE_PRIVATE).getBoolean("asked",false)){
            getPreferences(MODE_PRIVATE).edit().putBoolean("asked",true).apply();requestPermissions(new String[]{Manifest.permission.POST_NOTIFICATIONS},70);return;
        }
        startReceiver();
    }
    @Override public void onRequestPermissionsResult(int request,String[] perms,int[] grant){super.onRequestPermissionsResult(request,perms,grant);if(request==70)startReceiver();}
    private void startReceiver(){
        if(state.stage!=IDLE)return;
        try{startForegroundService(new Intent(this,PhoneService.class).setAction(OPEN));if(action!=null)action.setEnabled(false);}
        catch(Exception e){Toast.makeText(this,"Tını’yı ön planda açıp tekrar dene.",Toast.LENGTH_LONG).show();if(action!=null)action.setEnabled(true);}
    }
    private void guide(){
        Dialog d=new Dialog(this);d.requestWindowFeature(Window.FEATURE_NO_TITLE);ScrollView sc=new ScrollView(this);
        LinearLayout card=column();card.setPadding(dp(22),dp(22),dp(22),dp(20));sc.addView(card);card.addView(text("USB ile ses aktarımı",22,FG,true));
        String[][] words={{"1   Kablo ve bağlantı","Veri kablosuyla bilgisayara bağlan. Ayarlar’da “USB internet paylaşımı”nı aç. Bu seçenek Bağlantılar veya Kişisel erişim noktası altında olabilir."},
        {"2   Eşleştirme","Burada kod al. Bilgisayarda Tini.exe’yi çalıştır ve altı haneli kodu gir. Kod 3 dakika ve tek bağlantı için geçerlidir. Yalnızca kendi bilgisayarınla paylaş."},
        {"3   Dinle","Windows’ta “Sesi aktar”a tıkladıktan sonra videoyu aç. PC sessiz kalır. Sesi bu cihazın yan tuşlarıyla ayarlayabilirsin."},
        {"Kulaklıkla dinleme","Kulaklığı tablete veya telefona takabilir ya da Bluetooth ile bağlayabilirsin. Aktarımı yeniden başlatman gerekmez. Kulaklığı çıkarınca ses hoparlörden gelebilir."},
        {"Kulaklık düğmeleri","Oynat, duraklat ve parça tuşlarını Windows’taki oynatıcıya iletir. Android’in medya sesindeki değişiklikler de PC’ye gider. Yalnızca kulaklığın kendi içinde çalışan düğmeler iletilemez."},
        {"Ses izleyicisi","Tını gelen sesteki uzun süren paraziti ve tampon kesintilerini arar. Port yenilenirken ses kısaca durur, sonra otomatik sürer. Gerekirse “Portu yenile”ye dokun."},
        {"Ses gelmiyor mu?","Ses çıkışı satırını kontrol et. Bluetooth ayarlarında kulaklığın “Medya sesi” açık olmalı. Videonun kendi sesini de kontrol et. Korumalı veya özel moddaki içerikler aktarılamayabilir."},
        {"Bağlantıyı sonlandır","Durdur düğmesini veya bildirimi kullan. Kablo çıkarsa bilgisayarın sesi geri gelebilir. Önce videoyu duraklat."},
        {"Gizlilik ve mobil veri","Tını sesi kaydetmez veya internete göndermez. USB paylaşımı açıkken bilgisayarın diğer uygulamaları mobil internetini kullanabilir. İşin bitince paylaşımı kapat."}};
        for(String[] entry:words){gap(card,17);card.addView(text(entry[0],15,PALE,true));gap(card,5);card.addView(text(entry[1],14,SUB,false));}
        gap(card,20);card.addView(button("Anladım",true,v->d.dismiss()),fill(WRAP));line(card,"Tını "+APP_VERSION+"   ·   Android alıcısı",12,SUB,false,15);
        d.setContentView(sc);Window win=d.getWindow();if(win!=null){win.setBackgroundDrawable(bg(PANEL,20,0));win.setDimAmount(.69f);}
        d.show();if(win!=null)win.setLayout(Math.min(dp(460),getResources().getDisplayMetrics().widthPixels-dp(34)),(int)(getResources().getDisplayMetrics().heightPixels*.8f));
    }
    private final Runnable tick=new Runnable(){@Override public void run(){
        if(!resumed)return;
        State s=state;if(previous!=s)render(s);
        long stamp=SystemClock.elapsedRealtime();
        if(s.stage==WAIT && clock!=null){long sec=Math.max(0,(s.time-stamp+999)/1000);clock.setText(String.format(Locale.US,"Kodun süresi  %02d:%02d",sec/60,sec%60));}
        if(s.stage==LIVE&&clock!=null){long sec=(stamp-s.time)/1000;
            int current=activeOutput;if(toggle!=null&&paused!=lastPaused){lastPaused=paused;toggle.update();}
            if(shownOutput!=current){shownOutput=current;heading.setText(liveTitle(current));outputLabel.setText(MediaRoute.label(current));}
            clock.setText(String.format(Locale.US,"%02d:%02d:%02d   ·   48 kHz   ·   Stereo",sec/3600,sec/60%60,sec%60));
            AudioManager am=getSystemService(AudioManager.class);
            boolean muted=am!=null && am.getStreamVolume(AudioManager.STREAM_MUSIC)==0;
            boolean info=stamp<noticeUntil;activityText.setTextColor(info?PALE:SUB);
            activityText.setText(info?notice:muted?"Medya sesini yükselt.":gain==0?"Uygulama sesi kapalı.":lastSound>0&&stamp-lastSound<1500?"Bilgisayar sessizde. Ses alınıyor.":paused?"Windows oynatıcısı duraklatıldı.":"Bilgisayarda bir video veya müzik başlat.");
        }
        main.postDelayed(this,320);
    }};
    @Override protected void onCreate(Bundle saved){
        super.onCreate(saved);setVolumeControlStream(AudioManager.STREAM_MUSIC);
        usable=getResources().getConfiguration().screenWidthDp;
        tablet=getResources().getConfiguration().smallestScreenWidthDp>=600;
        FrameLayout stage=new FrameLayout(this);stage.setBackgroundColor(BG);scroll=new ScrollView(this);scroll.setFillViewport(true);scroll.setOverScrollMode(View.OVER_SCROLL_IF_CONTENT_SCROLLS);
        root=column();scroll.addView(root,new FrameLayout.LayoutParams(MATCH,WRAP));
        stage.addView(scroll,new FrameLayout.LayoutParams(Math.min(getResources().getDisplayMetrics().widthPixels,dp(494)),MATCH,Gravity.CENTER_HORIZONTAL));
        if(Build.VERSION.SDK_INT>=30){
            getWindow().setDecorFitsSystemWindows(false);
            stage.setOnApplyWindowInsetsListener((v,insets)->{
                Insets box=insets.getInsets(WindowInsets.Type.systemBars()|WindowInsets.Type.displayCutout());
                v.setPadding(box.left,box.top,box.right,box.bottom);
                ViewGroup.LayoutParams lp=scroll.getLayoutParams();int max=getResources().getDisplayMetrics().widthPixels-box.left-box.right;
                if(max>0 && lp.width!=Math.min(dp(494),max)){lp.width=Math.min(dp(494),max);scroll.setLayoutParams(lp);}return insets;
            });
        }
        setContentView(stage);
    }
    @Override protected void onResume(){super.onResume();visible=true;resumed=true;main.removeCallbacks(tick);tick.run();}
    @Override protected void onPause(){visible=false;resumed=false;main.removeCallbacks(tick);super.onPause();}
}
