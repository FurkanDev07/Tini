package tr.tini.usb;

/** 10 ms birimli, sınırlandırılmış halka. Okuma sırasında kilit tutulmaz. */
final class Reservoir {
    private final byte[][] slots=new byte[16][Wire.AUDIO_BYTES];
    private int first,size;
    private boolean closed;
    private int losses;
    synchronized void put(byte[] pcm){
        if(closed)return;
        if(size==slots.length){first=(first+1)%slots.length;size--;losses++;}
        System.arraycopy(pcm,0,slots[(first+size)%slots.length],0,pcm.length);size++;notifyAll();
    }
    synchronized int take(byte[] pcm,int min)throws InterruptedException{
        if(size<min && !closed)wait(12);
        if(closed)return -1;
        if(size<min)return 0;
        System.arraycopy(slots[first],0,pcm,0,pcm.length);first=(first+1)%slots.length;return size--;
    }
    synchronized int lost(){return losses;}
    synchronized void close(){closed=true;notifyAll();}

    /** İki gerçek ses saati tümüyle aynı değildir. Kısa USB dalgalanmalarını
     * süz, 480 örneğin en fazla 3'ünü ara değerle ekle / çıkar; paket atma yok. */
    static final class Clock {
        private double smoothed,phase;
        private int warm;
        int target=Wire.SAMPLES*6;
        int count(int pending){
            double err=Math.max(-8,Math.min(10,(pending-target)/(double)Wire.SAMPLES));
            smoothed+=.022*(err-smoothed);
            if(warm<65){warm++;return Wire.SAMPLES;}
            if(Math.abs(smoothed)>.36)phase+=Math.min(3,Math.max(-3,smoothed*.60));
            int cut=(int)phase;phase-=cut;
            return Wire.SAMPLES-cut;
        }
        static int sample(byte[] pcm,int p){return (short)((pcm[p]&255)|(pcm[p+1]<<8));}
        static void write(byte[] out,int p,int n){out[p]=(byte)n;out[p+1]=(byte)(n>>8);}
        static void render(byte[] in,byte[] out,int frames){
            if(frames==Wire.SAMPLES){System.arraycopy(in,0,out,0,in.length);return;}
            int end=frames-1;
            for(int i=0;i<end;i++){
                int pos=i*(Wire.SAMPLES-1),j=pos/end*4,w=pos%end;
                for(int c=0;c<4;c+=2){int a=sample(in,j+c),b=sample(in,j+c+4);write(out,4*i+c,a+(b-a)*w/end);}
            }
            System.arraycopy(in,in.length-4,out,end*4,4);
        }
    }
}
