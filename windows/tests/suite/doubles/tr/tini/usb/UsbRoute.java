package tr.tini.usb;
class UsbRoute {static boolean accepts(java.net.Socket s,java.net.InetAddress a){return a.isLoopbackAddress() && s.getInetAddress().isLoopbackAddress();}}
