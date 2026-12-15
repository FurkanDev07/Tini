package tr.tini.usb;
import java.net.*;import java.io.*;import java.util.*;
public class WirePeer {
    static void check(boolean ok){if(!ok)throw new AssertionError();}
    public static void main(String[] args)throws Exception{
        InetAddress ip=InetAddress.getByName("127.0.0.1");try(ServerSocket ss=new ServerSocket(45281,2,ip)){
            System.out.println("READY");ss.setSoTimeout(18000);
            try(Socket peer=ss.accept();Wire w=new Wire(peer)){
                try{w.verify("012345");throw new AssertionError();}catch(Wire.BadCode expected){System.out.println("Wrong PIN rejected");}
            }
            try(Socket peer=ss.accept();Wire w=new Wire(peer)){
                w.verify("012345");w.ready(true);int ctr=0;
                for(int gen=1;gen<=3;gen++){
                    try(ServerSocket bind=new ServerSocket(0,2,ip)){
                        bind.setSoTimeout(9000);Wire.Ticket key=w.new Ticket(gen);w.send(Wire.OFFER,gen,bind.getLocalPort(),gen==1?0:gen==2?1:4);
                        try(Socket sock=bind.accept()){
                            DataInputStream in=new DataInputStream(sock.getInputStream());sock.setSoTimeout(5000);check(key.allow(in,sock.getOutputStream()));
                            byte[] cipher=new byte[1936],pcm=new byte[1920];int[] msg=new int[4];
                            for(int j=0;j<270;j++){
                                in.readFully(cipher);key.audio.apply(false,cipher,pcm);
                                for(int k=0;k<960;k++)check(Reservoir.Clock.sample(pcm,k*2)==(k*31+gen+j)%8192-4096);
                                if(j%3==0)w.send(Wire.ACK,gen,j+1,1);
                                if(j<10 && j>0)w.send(Wire.MEDIA,gen,j,j==7?37:0);
                                while(w.read(msg))if(msg[0]==Wire.RESULT){check(msg[2]==ctr%9+1);ctr++;}else check(msg[0]==Wire.STATUS);
                            }
                            System.out.println("Port "+bind.getLocalPort()+": gen "+gen+" audio PASS: 270, commands="+ctr);
                        }
                    }
                }
                w.send(Wire.BYE,3,0,0);check(ctr==27);
            }
        }
    }
}
