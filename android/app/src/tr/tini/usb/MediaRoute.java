package tr.tini.usb;

import static android.media.AudioDeviceInfo.*;

/** Yalnızca müzik için uygun olan çıkışlar. Bir telefon görüşmesini başlatmaz;
 * SCO / kulaklık mikrofonu ve ahize bir müzik çıkışı olarak seçilmez. */
final class MediaRoute {
    private MediaRoute() {}

    static int priority(int type) {
        switch(type) {
            case TYPE_WIRED_HEADPHONES: case TYPE_WIRED_HEADSET: return 6;
            case TYPE_USB_HEADSET: return 5;
            case TYPE_BLE_HEADSET: case TYPE_HEARING_AID: return 4;
            case TYPE_BLUETOOTH_A2DP: return 3;
            case TYPE_USB_DEVICE: case TYPE_USB_ACCESSORY: return 2;
            case TYPE_BLE_SPEAKER: case TYPE_LINE_ANALOG: case TYPE_AUX_LINE: return 1;
            default: return 0;
        }
    }
    static boolean contains(int[] values,int id){
        for(int value:values)if(value==id)return true;
        return false;
    }
    /** Yeni bağlanan çıkışı, sonra Android'in kullandığı medya çıkışını tercih et.
     * Son kulaklık çıkınca -1: sabit bir aygıta değil, normal medya yoluna dön. */
    static int choose(int[] ids,int[] types,int[] previous,int current) {
        int best=-1,rank=0;
        for(int i=0;i<ids.length;i++){
            int score=priority(types[i]);
            if(score==0 || ids[i]<=0)continue;
            if(previous!=null && !contains(previous,ids[i]))score+=100;
            if(ids[i]==current)score+=20;
            if(score>rank){rank=score;best=i;}
        }
        return best;
    }
    static boolean local(int t){return t==TYPE_BUILTIN_SPEAKER||t==TYPE_BUILTIN_SPEAKER_SAFE;}
    static boolean headphones(int t){
        return t==TYPE_WIRED_HEADSET||t==TYPE_WIRED_HEADPHONES||t==TYPE_USB_HEADSET||t==TYPE_BLE_HEADSET;
    }
    static boolean bt(int t){
        return t==TYPE_BLUETOOTH_A2DP||t==TYPE_BLE_HEADSET||t==TYPE_BLE_SPEAKER||t==TYPE_BLE_BROADCAST;
    }
    static String label(int type){
        switch(type){
            case TYPE_WIRED_HEADPHONES: case TYPE_WIRED_HEADSET: return "Kablolu kulaklık";
            case TYPE_USB_HEADSET: return "USB kulaklık";
            case TYPE_USB_DEVICE: case TYPE_USB_ACCESSORY: return "USB ses çıkışı";
            case TYPE_BLE_HEADSET: return "Bluetooth kulaklık";
            case TYPE_BLE_SPEAKER: return "Bluetooth hoparlör";
            case TYPE_BLUETOOTH_A2DP: case TYPE_BLE_BROADCAST: return "Bluetooth";
            case TYPE_HEARING_AID: return "İşitme cihazı";
            case TYPE_LINE_ANALOG: case TYPE_AUX_LINE: return "Kablolu ses çıkışı";
            case TYPE_BUILTIN_SPEAKER: case TYPE_BUILTIN_SPEAKER_SAFE: return "Hoparlör";
            case TYPE_HDMI: case TYPE_HDMI_ARC: case TYPE_HDMI_EARC: return "HDMI";
            case TYPE_DOCK: case TYPE_DOCK_ANALOG: return "Bağlantı istasyonu";
            case TYPE_BUILTIN_EARPIECE: return "Ahize";
            default: return "Android medya çıkışı";
        }
    }
}
