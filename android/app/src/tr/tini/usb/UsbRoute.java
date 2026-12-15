package tr.tini.usb;

import java.net.*;
import java.util.Enumeration;
import java.util.Locale;

/** Tethering'in yerel, doğrudan bağlı IPv4 ağı. Wi-Fi/İnternet'e bağlanmaz. */
final class UsbRoute {
    private UsbRoute(){}
    static boolean wired(String name){
        if(name==null)return false;
        String n=name.toLowerCase(Locale.ROOT);
        return n.contains("rndis")||n.startsWith("usb")||n.startsWith("ncm")||n.startsWith("eth")||n.startsWith("tether")||n.startsWith("gsi")||n.startsWith("ecm");
    }
    static boolean local(InetAddress a){return a instanceof Inet4Address && a.isSiteLocalAddress() && !a.isLoopbackAddress();}
    static InetAddress usbAddress(){
        try{
            Enumeration<NetworkInterface> iter=NetworkInterface.getNetworkInterfaces();
            while(iter!=null && iter.hasMoreElements()){
                NetworkInterface net=iter.nextElement();String name=net.getName();
                if(!wired(name)||name.startsWith("eth")||!net.isUp())continue;
                for(InterfaceAddress item:net.getInterfaceAddresses())if(local(item.getAddress()))return item.getAddress();
            }
        }catch(Exception ignored){ }
        return null;
    }
    static boolean subnet(InetAddress a,InetAddress b,int prefix){
        if(!local(a)||!local(b)||a.equals(b)||prefix<8||prefix>31)return false;
        byte[] x=a.getAddress(),y=b.getAddress();
        for(int i=0;i<4 && prefix>0;i++,prefix-=8){int mask=255<<(8-Math.min(prefix,8));if(((x[i]^y[i])&mask)!=0)return false;}
        return true;
    }
    static boolean accepts(Socket client,InetAddress bound){
        InetAddress here=client.getLocalAddress(),peer=client.getInetAddress();
        if(!local(here)||!local(peer)||(bound!=null&&!bound.equals(here)))return false;
        try{
            NetworkInterface net=NetworkInterface.getByInetAddress(here);
            if(net!=null){
                if(!wired(net.getName()))return false;
                for(InterfaceAddress item:net.getInterfaceAddresses()){
                    if(here.equals(item.getAddress()))return subnet(here,peer,item.getNetworkPrefixLength());
                }
            }
        }catch(Exception ignored){ }
        return subnet(here,peer,24);
    }
}
