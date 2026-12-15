package tr.tini.usb;

import android.content.Context;
import android.graphics.*;
import android.os.SystemClock;
import android.view.View;

/** Bağlantı durumu çizimi. Yayında çubukların yüksekliği gerçek PCM tepe değerine bağlıdır. */
final class Figure extends View {
    final int stage;
    final Paint p=new Paint(Paint.ANTI_ALIAS_FLAG);
    final RadialGradient glow=new RadialGradient(223,76,129,new int[]{0x2346861f,0x1046861f,0x0046861f},null,Shader.TileMode.CLAMP);
    private static final int FG=0xfffdfffb,GREEN=0xff8cd24e,INK=0xff191919;
    private static final int[] bars={6,10,17,10,6,16,31,43,27,12,6,12,29,52,72,51,22,10,6,13,24,34,20,13,7,4};
    float strength;
    Figure(Context c,int stage){super(c);this.stage=stage;setImportantForAccessibility(IMPORTANT_FOR_ACCESSIBILITY_NO);}
    void brush(int color,float width){p.setShader(null);p.setColor(color);p.setStyle(width==0?Paint.Style.FILL:Paint.Style.STROKE);p.setStrokeWidth(width);p.setStrokeCap(Paint.Cap.ROUND);p.setStrokeJoin(Paint.Join.ROUND);}
    void rr(Canvas c,float x,float y,float w,float h,float r,int fill,int line,float weight){if(fill!=0){brush(fill,0);c.drawRoundRect(x,y,x+w,y+h,r,r,p);}if(line!=0){brush(line,weight);c.drawRoundRect(x,y,x+w,y+h,r,r,p);}}
    void ln(Canvas c,float x,float y,float u,float v,int color,float stroke){brush(color,stroke);c.drawLine(x,y,u,v,p);}
    @Override protected void onDraw(Canvas c){
        super.onDraw(c);int w=getWidth(),h=getHeight();float z=Math.min(w/334f,h/154f);
        c.save();c.translate((w-334*z)/2,(h-154*z)/2);c.scale(z,z);
        brush(0xffffffff,0);p.setShader(glow);c.drawRect(0,0,334,154,p);
        for(int y=5;y<154;y+=12)for(int x=5;x<334;x+=12){
            double q=Math.hypot((x-167)/178.0,(y-77)/81.0);if(q>1)continue;
            brush(((int)(37*(1-q*q))<<24)|0xd8f2bc,0);c.drawCircle(x,y,.78f,p);
        }
        boolean live=stage==PhoneService.LIVE,waiting=stage==PhoneService.WAIT||stage==PhoneService.VERIFY||stage==PhoneService.RENEW;
        long stamp=SystemClock.elapsedRealtime();float t=(stamp%60000)/770f;
        if(live){float target=stamp-PhoneService.lastSound<210?Math.min(1f,(float)Math.sqrt(PhoneService.level/20200f)):0;strength=.62f*strength+.38f*target;}
        float mid=77;
        rr(c,18,48,77,53,7,0xff191919,0xffc9ccc4,2.4f);rr(c,23,53,67,42,4,0xff2b2b2b,0,0);
        ln(c,56.5f,102,56.5f,109,0xffc9ccc4,2.6f);ln(c,41,110,72,110,0xffc9ccc4,2.6f);
        if(live){
            Path path=new Path();path.moveTo(42,71);path.lineTo(47,71);path.lineTo(54,65);path.lineTo(54,83);path.lineTo(47,77);path.lineTo(42,77);path.close();brush(0xffdce3d9,0);c.drawPath(path,p);
            ln(c,61,70,69,78,GREEN,2);ln(c,61,78,69,70,GREEN,2);
        }else for(int i=0;i<5;i++){int size=4+(2-Math.abs(i-2))*8;ln(c,45+i*5.8f,74-size/2f,45+i*5.8f,74+size/2f,FG,3.4f);}
        for(int i=0;i<bars.length;i++){
            float x=111+i*4.85f;float h1=live?3+((.27f+.73f*(float)Math.abs(Math.sin(t*4+i*.82)))*bars[i]+7)*strength:bars[i]*.78f;
            if(waiting)h1*=.85f+.19f*Math.sin(i*.42-t*4);
            float a=i/25f;
            int color=Color.rgb((int)(70+103*a),(int)(134+93*a),(int)(31+88*a));
            ln(c,x,mid-h1/2,x,mid+h1/2,color,2.65f);
        }
        rr(c,249,34,47,86,10,INK,GREEN,2.6f);rr(c,253,39,39,76,6.5f,0xff26341e,0,0);
        ln(c,268,42,277,42,GREEN,1.8f);ln(c,267,111,278,111,GREEN,1.8f);
        int route=PhoneService.activeOutput;
        if(live && (MediaRoute.headphones(route)||route==android.media.AudioDeviceInfo.TYPE_BLUETOOTH_A2DP)){
            brush(GREEN,2.45f);c.drawArc(260.5f,65,284.5f,89,180,180,false,p);
            ln(c,260.5f,77,260.5f,84,GREEN,2.45f);ln(c,284.5f,77,284.5f,84,GREEN,2.45f);
            rr(c,259,77,7.5f,12,3,GREEN,0,0);rr(c,278.5f,77,7.5f,12,3,GREEN,0,0);
        }else{
            for(int i=0;i<5;i++){float height=(5+(2-Math.abs(i-2))*10)*(live?.52f+.6f*strength:1);ln(c,262.5f+i*5,mid-height/2,262.5f+i*5,mid+height/2,GREEN,2.8f);}
            for(int i=0;i<2;i++){float s=10+i*8+(live?strength*3:0);brush(i==0?GREEN:0xff46861f,2.1f);c.drawArc(294-s,77-s,294+s,77+s,-42,84,false,p);}
        }
        c.restore();if(live||waiting)postInvalidateDelayed(live?42:75);
    }
}
