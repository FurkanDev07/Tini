package tr.tini.usb;

/** 48 kHz stereo PCM, 100 ms pencereler. Mikrofon yok, ham ses saklanmıyor.
 * İki kanalı bağımsız değerlendir: yüksek sesli sağlam kanal paraziti maskelemesin.
 * Tek tük vurmalı sesler veya tiz notalar bağlantıyı sıfırlamamalı. */
final class SignalWatch {
    private static final class Lane {
        int last,before,flips,clicks,clips;
        double sum,d1,d2,lag,mag;
        int add(int x){
            int a=x-last,b=last-before;double dd=(double)a-b;
            int ax=Math.abs(x);
            sum+=(double)x*x;d1+=(double)a*a;d2+=dd*dd;
            lag+=(double)x*before;mag+=ax;
            if((last^x)<0)flips++;
            if(ax>=32720)clips++;
            // İki ters ve çok keskin kenar, ardından eski örnek düzeyine dönüş.
            if((a^b)<0 && Math.abs(a)>5100 && Math.abs(b)>5100 &&
                    Math.abs(x-before)<Math.max(950,Math.abs(a)/6) &&
                    Math.abs(last)>Math.abs(before)*2+3000)clicks++;
            before=last;last=x;return ax;
        }
        boolean assess(int n){
            double energy=sum/n,slope=d1/(sum+1),high=d2/(sum+1),zc=(double)flips/n;
            double periodic=Math.abs(lag)/(sum+1),crest=mag*mag/((sum+1)*n);
            // Geniş bantlı, düşük otokorelasyonlu parazit. Düzenli sinüsten ve müzikten ayır.
            boolean hiss=energy>600*600 && slope>1.67 && high>4.7 && zc>.424 && periodic<.28 && crest>.45;
            boolean fizz=energy>850*850 && high>7.4 && slope>2.34 && zc>.54 && (periodic<.56 || clips>n/10);
            boolean burst=clicks>=6 && high>1.42 && (slope>.51 || clicks>22) && zc<.41;
            boolean broken=clips>n/7 && slope>1.24 && high>3.6 && zc>.28;
            double lag1=1-slope*.5;
            boolean tone=Math.abs(lag/(sum+1) - (2*lag1*lag1-1))<.055 && clips<n/15;
            sum=d1=d2=lag=mag=0;flips=clicks=clips=0;
            return !tone&&(hiss||fizz||burst||broken);
        }
    }
    private final Lane left=new Lane(),right=new Lane();
    private int samples,recent,clean;
    private boolean latched;
    int peak;
    boolean scan(byte[] pcm){
        int p=0;
        for(int i=0;i<pcm.length;i+=4){
            int a=left.add((short)((pcm[i]&255)|(pcm[i+1]<<8)));
            int b=right.add((short)((pcm[i+2]&255)|(pcm[i+3]<<8)));
            if(a>p)p=a;if(b>p)p=b;
        }
        peak=p;samples+=pcm.length/4;if(samples<4800)return false;
        // İki pencere de sıfırlanmalı; kısa devreli || kullanma.
        boolean glitch=left.assess(samples)|right.assess(samples);samples=0;
        recent=((recent<<1)|(glitch?1:0))&0xffff;
        clean=glitch?0:Math.min(50,clean+1);
        if(clean>=30)latched=false;
        if(Integer.bitCount(recent)>=12 && !latched){latched=true;return true;}
        return false;
    }
    // Kesintisiz parazitte aynı şarkı için tekrar tekrar port yenileme.
    void restarted(){latched=true;recent=clean=0;}
}
