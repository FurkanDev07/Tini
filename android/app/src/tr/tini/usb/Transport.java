package tr.tini.usb;

import android.content.Context;
import android.graphics.Canvas;
import android.graphics.Paint;
import android.graphics.Path;
import android.view.View;

/** Ölçeklenebilen medya düğmeleri. */
final class Transport extends View {
    private final int command;
    private final Paint paint=new Paint(1);
    private final Path triangle=new Path();
    private boolean paused;
    Transport(Context c,int command){
        super(c);this.command=command;setFocusable(true);
        setOnClickListener(v->PhoneService.button(command));update();
    }
    void update(){
        paused=PhoneService.paused;invalidate();
        setContentDescription(command==Wire.PREV?"Önceki parça":command==Wire.NEXT?"Sonraki parça":paused?"Oynat":"Duraklat");
    }
    @Override public void onDraw(Canvas c){
        c.save();c.translate(getWidth()/2f,getHeight()/2f);float s=getHeight()/48f;c.scale(s,s);
        paint.setStyle(Paint.Style.FILL);paint.setColor(command==Wire.TOGGLE?0xff191919:0xfffdfffb);
        if(command==Wire.TOGGLE&&!paused){c.drawRoundRect(-7,-9,-2,9,1.4f,1.4f,paint);c.drawRoundRect(2,-9,7,9,1.4f,1.4f,paint);}
        else{
            if(command==Wire.PREV)c.scale(-1,1);
            if(command!=Wire.TOGGLE){c.drawRoundRect(6,-8,9,8,1.5f,1.5f,paint);c.translate(-2,0);c.scale(.88f,.88f);}
            triangle.rewind();triangle.moveTo(-6,-10);triangle.lineTo(9,0);triangle.lineTo(-6,10);triangle.close();c.drawPath(triangle,paint);
        }
        c.restore();
    }
}
