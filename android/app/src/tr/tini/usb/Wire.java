package tr.tini.usb;

import java.io.*;
import java.math.BigInteger;
import java.net.Socket;
import java.nio.charset.StandardCharsets;
import java.security.*;
import java.security.interfaces.ECPublicKey;
import java.security.spec.*;
import java.util.Arrays;
import javax.crypto.*;
import javax.crypto.spec.*;

/** Tını/2. Bir doğrulanmış denetim hattı + her açılışta ayrı bir ses portu.
 * Her yönde ve her ses döneminde ayrı GCM anahtarı ve sıra sayacı kullanılır. */
final class Wire implements AutoCloseable {
    static final int PORT=45172, RATE=48000, SAMPLES=480, AUDIO_BYTES=SAMPLES*4;
    static final int OFFER=1,ACK=2,MEDIA=3,BYE=4,PING=5,STATUS=11,RENEW=12,RESULT=13;
    static final int START=0,NOISE=1,BUFFER=2,INTERRUPTED=3,MANUAL=4,CAPTURE=5;
    static final int TOGGLE=1,PLAY=2,PAUSE=3,NEXT=4,PREV=5,STOP_MEDIA=6,VOLUME=7,FORWARD=8,REWIND=9;
    static final class BadCode extends IOException {}
    static final class OldVersion extends IOException {}
    static final class ProtocolError extends IOException {}
    static byte[] mac(byte[] key,byte[] input)throws GeneralSecurityException{
        Mac h=Mac.getInstance("HmacSHA256");h.init(new SecretKeySpec(key,"HmacSHA256"));return h.doFinal(input);
    }
    static byte[] expand(byte[] prk,String name)throws GeneralSecurityException{
        return mac(prk,("Tini2-"+name+"\001").getBytes(StandardCharsets.US_ASCII));
    }
    static void put(byte[] a,int p,int n){for(int k=3;k>=0;k--){a[p+k]=(byte)n;n>>>=8;}}
    static int get(byte[] a,int p){return ((a[p]&255)<<24)|((a[p+1]&255)<<16)|((a[p+2]&255)<<8)|(a[p+3]&255);}
    static void point(byte[] dest,int pos,BigInteger num){
        byte[] bytes=num.toByteArray();int count=Math.min(bytes.length,32);
        System.arraycopy(bytes,bytes.length-count,dest,pos+32-count,count);
    }
    static final class Box {
        private final Cipher aes;
        private final SecretKeySpec key;
        private long seq;
        private final byte[] nonce={'T','N','A','2',0,0,0,0,0,0,0,0};
        Box(byte[] secret)throws GeneralSecurityException{
            aes=Cipher.getInstance("AES/GCM/NoPadding");key=new SecretKeySpec(secret,"AES");Arrays.fill(secret,(byte)0);
        }
        void apply(boolean writing,byte[] src,byte[] out)throws GeneralSecurityException{
            long n=seq++;if(n<0)throw new GeneralSecurityException();
            for(int i=11;i>=4;i--){nonce[i]=(byte)n;n>>>=8;}
            aes.init(writing?Cipher.ENCRYPT_MODE:Cipher.DECRYPT_MODE,key,new GCMParameterSpec(128,nonce));
            if(aes.doFinal(src,0,src.length,out,0)!=out.length)throw new GeneralSecurityException();
        }
    }
    private final Socket socket;
    final DataInputStream input;
    private final OutputStream output;
    private byte[] root;
    private Box tx,rx;
    private final byte[] frame=new byte[16],sealed=new byte[32];
    Wire(Socket f)throws IOException{
        socket=f;f.setTcpNoDelay(true);f.setSoTimeout(4000);
        input=new DataInputStream(new BufferedInputStream(f.getInputStream(),2048));output=f.getOutputStream();
    }
    void verify(String pin)throws Exception{
        byte[] peer=new byte[85];input.readFully(peer);
        if(peer[0]!='T'||peer[1]!='N'||peer[2]!='C'||peer[4]!=4||pin.length()!=6)throw new ProtocolError();
        if(peer[3]=='1')throw new OldVersion();
        if(peer[3]!='2')throw new ProtocolError();
        SecureRandom random=new SecureRandom();KeyPairGenerator gen=KeyPairGenerator.getInstance("EC");
        gen.initialize(new ECGenParameterSpec("secp256r1"),random);KeyPair key=gen.generateKeyPair();
        ECPublicKey pub=(ECPublicKey)key.getPublic();
        BigInteger x=new BigInteger(1,Arrays.copyOfRange(peer,5,37)),y=new BigInteger(1,Arrays.copyOfRange(peer,37,69));
        PublicKey remote=KeyFactory.getInstance("EC").generatePublic(new ECPublicKeySpec(new ECPoint(x,y),pub.getParams()));
        KeyAgreement agreement=KeyAgreement.getInstance("ECDH");agreement.init(key.getPrivate());agreement.doPhase(remote,true);
        byte[] hello=new byte[85];hello[0]='T';hello[1]='N';hello[2]='R';hello[3]='2';hello[4]=4;
        point(hello,5,pub.getW().getAffineX());point(hello,37,pub.getW().getAffineY());
        byte[] salt=new byte[16];random.nextBytes(salt);System.arraycopy(salt,0,hello,69,16);
        output.write(hello);output.flush();
        MessageDigest sha=MessageDigest.getInstance("SHA-256");byte[] secret=agreement.generateSecret();
        byte[] material=Arrays.copyOf(sha.digest(secret),38);Arrays.fill(secret,(byte)0);
        System.arraycopy(pin.getBytes(StandardCharsets.US_ASCII),0,material,32,6);
        sha.update(peer);root=mac(sha.digest(hello),material);Arrays.fill(material,(byte)0);
        byte[] proof=new byte[32];input.readFully(proof);
        if(!MessageDigest.isEqual(proof,expand(root,"Client"))){
            try{output.write(new byte[33]);output.flush();}catch(IOException ignored){}throw new BadCode();
        }
        tx=new Box(expand(root,"FromPhone"));rx=new Box(expand(root,"FromPC"));
    }
    void ready(boolean ok)throws Exception{
        output.write(ok?1:2);output.write(expand(root,"Phone"));output.flush();socket.setSoTimeout(3000);
    }
    final class Ticket {
        private final byte[] expected,proof;
        final Box audio;
        Ticket(int epoch)throws Exception{
            expected=expand(root,"Join-"+epoch);proof=expand(root,"Grant-"+epoch);audio=new Box(expand(root,"Audio-"+epoch));
        }
        boolean allow(DataInputStream in,OutputStream out)throws IOException{
            byte[] message=new byte[32];in.readFully(message);
            if(!MessageDigest.isEqual(message,expected))return false;
            out.write(proof);out.flush();return true;
        }
        void erase(){Arrays.fill(expected,(byte)0);Arrays.fill(proof,(byte)0);}
    }
    // Yalnız denetim iş parçacığı bu iki yöntemi çağırır. Eksik paketten komut üretilmez.
    boolean read(int[] message)throws Exception{
        if(input.available()<sealed.length)return false;
        input.readFully(sealed);rx.apply(false,sealed,frame);
        for(int i=0;i<4;i++)message[i]=get(frame,4*i);return true;
    }
    void send(int kind,int epoch,int a,int b)throws Exception{
        put(frame,0,kind);put(frame,4,epoch);put(frame,8,a);put(frame,12,b);
        tx.apply(true,frame,sealed);output.write(sealed);output.flush();
    }
    @Override public void close(){if(root!=null)Arrays.fill(root,(byte)0);}
}
