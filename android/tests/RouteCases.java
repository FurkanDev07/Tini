package tr.tini.usb;
import static android.media.AudioDeviceInfo.*;
import java.util.*;
public class RouteCases {
    static int tests;
    static void check(int[] ids,int[] types,int[] before,int current,int wanted,String situation){
        int p=MediaRoute.choose(ids,types,before,current);
        int id=p<0?0:ids[p];
        if(id!=wanted)throw new AssertionError("route "+situation+" expected "+wanted+" observed "+id);
        ++tests;
    }
    public static void main(String... args){
        int s=TYPE_BUILTIN_SPEAKER,w=TYPE_WIRED_HEADPHONES,b=TYPE_BLUETOOTH_A2DP;
        int[] speaker={2},external={2,8};
        for(int out:new int[]{w,TYPE_WIRED_HEADSET,TYPE_USB_HEADSET,TYPE_USB_DEVICE,TYPE_USB_ACCESSORY,b,TYPE_BLE_HEADSET,TYPE_BLE_SPEAKER,TYPE_HEARING_AID,TYPE_LINE_ANALOG}){
            check(external,new int[]{s,out},null,0,8,"already connected");
            check(external,new int[]{s,out},speaker,2,8,"added while playing");
            check(speaker,new int[]{s},external,8,0,"disconnected");
            check(external,new int[]{s,out},speaker,0,8,"reconnected");
        }
        check(speaker,new int[]{s},null,2,0,"speaker mode");
        check(new int[]{2,9,8},new int[]{s,w,b},external,8,9,"new jack with BT connected");
        check(new int[]{2,9,8},new int[]{s,w,b},new int[]{2,9},9,8,"new BT with jack connected");
        check(new int[]{2,9,8},new int[]{s,w,b},null,8,8,"respect already-active headset");
        check(new int[]{2,8},new int[]{s,b},new int[]{2,9,8},9,8,"fallback from jack to BT");
        check(new int[]{2,4,9},new int[]{s,TYPE_BUILTIN_MIC,TYPE_BLUETOOTH_SCO},null,0,0,"ignore microphone and call-only SCO");
        check(new int[0],new int[0],external,8,0,"transient route loss");
        System.out.println("PASS: "+tests+" routing cases");
    }
}
