#pragma once
#include "net.hpp"
namespace tini {
using Digest=array<BYTE,32>;
inline void cng(NTSTATUS s){if(s<0)throw Error{L"Windows şifreleme hizmeti kullanılamıyor."};}
inline bool equalDigest(const BYTE* a,const Digest& d){volatile BYTE b=0;for(size_t i=0;i<32;i++)b|=(BYTE)(a[i]^d[i]);return b==0;}
struct Algorithm {
    BCRYPT_ALG_HANDLE h{};
    explicit Algorithm(const wchar_t* type,DWORD flags=0){cng(BCryptOpenAlgorithmProvider(&h,type,nullptr,flags));}
    ~Algorithm(){if(h)BCryptCloseAlgorithmProvider(h,0);}Algorithm(const Algorithm&)=delete;
    DWORD length(){DWORD bytes=0,v=0;cng(BCryptGetProperty(h,BCRYPT_OBJECT_LENGTH,(PUCHAR)&v,sizeof v,&bytes,0));return v;}
};
struct Key { BCRYPT_KEY_HANDLE h{};Key()=default;Key(const Key&)=delete;~Key(){if(h)BCryptDestroyKey(h);} };
struct Secret {BCRYPT_SECRET_HANDLE h{};~Secret(){if(h)BCryptDestroySecret(h);}};
struct HashObj {BCRYPT_HASH_HANDLE h{};~HashObj(){if(h)BCryptDestroyHash(h);}};
struct Clean :Bytes {using Bytes::Bytes;~Clean(){if(size())SecureZeroMemory(data(),size());}};
inline Digest hash(const BYTE* p,size_t n,const Digest* macKey=nullptr){
    Algorithm sha(BCRYPT_SHA256_ALGORITHM,macKey?BCRYPT_ALG_HANDLE_HMAC_FLAG:0);
    Clean object(sha.length());HashObj hash;Digest out{};
    cng(BCryptCreateHash(sha.h,&hash.h,object.data(),(ULONG)object.size(),macKey?(PUCHAR)macKey->data():nullptr,macKey?32:0,0));
    cng(BCryptHashData(hash.h,(PUCHAR)p,(ULONG)n,0));cng(BCryptFinishHash(hash.h,out.data(),32,0));return out;
}
class Gcm {
    Algorithm alg{BCRYPT_AES_ALGORITHM};Clean object;Key key;u64 counter=0;
    void crypt(bool encrypt,BYTE* src,BYTE* dst,int count,BYTE* tag){
        BYTE iv[12]={'T','N','A','2'};u64 n=counter++;
        for(int i=11;i>=4;i--){iv[i]=BYTE(n);n>>=8;}
        BCRYPT_AUTHENTICATED_CIPHER_MODE_INFO info;BCRYPT_INIT_AUTH_MODE_INFO(info);
        info.pbNonce=iv;info.cbNonce=sizeof iv;info.pbTag=tag;info.cbTag=16;ULONG res=0;
        auto rc=encrypt?BCryptEncrypt(key.h,src,count,&info,nullptr,0,dst,count,&res,0):
                      BCryptDecrypt(key.h,src,count,&info,nullptr,0,dst,count,&res,0);
        if(rc<0||res!=(ULONG)count)throw Error{L"Şifreli ses hattı doğrulanamadı. Lütfen tekrar eşleştir."};
    }
public:
    explicit Gcm(Digest d){
        cng(BCryptSetProperty(alg.h,BCRYPT_CHAINING_MODE,(PUCHAR)BCRYPT_CHAIN_MODE_GCM,sizeof(BCRYPT_CHAIN_MODE_GCM),0));
        object.resize(alg.length());auto rc=BCryptGenerateSymmetricKey(alg.h,&key.h,object.data(),(ULONG)object.size(),d.data(),32,0);
        SecureZeroMemory(d.data(),d.size());cng(rc);
    }
    void encrypt(const BYTE* src,BYTE* dst,int n){crypt(true,(BYTE*)src,dst,n,dst+n);}
    void decrypt(BYTE* src,BYTE* dst,int n){crypt(false,src,dst,n,src+n);}
};
class Control {
    Digest prk{};std::unique_ptr<Gcm> tx,rx;
public:
    Socket sock;
    ~Control(){SecureZeroMemory(prk.data(),32);}
    Digest derive(const string& name){string label="Tini2-"+name;label.push_back(1);return hash((const BYTE*)label.data(),label.size(),&prk);}
    void authenticate(const string& pin,Model& display){
        ensure(pin.size()==6,L"Altı haneli kodu gir.");
        Algorithm ec(BCRYPT_ECDH_P256_ALGORITHM);Key local,peer;
        cng(BCryptGenerateKeyPair(ec.h,&local.h,256,0));cng(BCryptFinalizeKeyPair(local.h,0));
        struct Point {BCRYPT_ECCKEY_BLOB header;BYTE xy[64];} pub{};
        ULONG produced=0;cng(BCryptExportKey(local.h,nullptr,BCRYPT_ECCPUBLIC_BLOB,(PUCHAR)&pub,sizeof pub,&produced,0));
        ensure(produced==sizeof pub&&pub.header.cbKey==32,L"Eşleştirme anahtarı üretilemedi.");
        BYTE transcript[170]={'T','N','C','2',4};std::memcpy(transcript+5,pub.xy,64);
        cng(BCryptGenRandom(nullptr,transcript+69,16,BCRYPT_USE_SYSTEM_PREFERRED_RNG));
        sock.write(transcript,85,500,&display);BYTE* reply=transcript+85;
        try{sock.read(reply,85,11000,&display);}catch(NetError&){throw Error{L"Android’de Tını " TINI_VERSION_W L" sürümünü açıp yeni kod al."};}
        ensure(!std::memcmp(reply,"TNR2\x04",5),L"Alıcı sürümü farklı. İki cihazda da Tını " TINI_VERSION_W L" kullan.");
        std::memcpy(pub.xy,reply+5,64);pub.header.dwMagic=BCRYPT_ECDH_PUBLIC_P256_MAGIC;
        cng(BCryptImportKeyPair(ec.h,nullptr,BCRYPT_ECCPUBLIC_BLOB,&peer.h,(PUCHAR)&pub,sizeof pub,0));
        Secret agreed;cng(BCryptSecretAgreement(local.h,peer.h,&agreed.h,0));
        BCryptBuffer param{sizeof(BCRYPT_SHA256_ALGORITHM),KDF_HASH_ALGORITHM,(PVOID)BCRYPT_SHA256_ALGORITHM};
        BCryptBufferDesc args{BCRYPTBUFFER_VERSION,1,&param};Clean bytes(38);
        cng(BCryptDeriveKey(agreed.h,BCRYPT_KDF_HASH,&args,bytes.data(),32,&produced,0));
        ensure(produced==32,L"Eşleştirme bilgisi geçersiz.");std::memcpy(bytes.data()+32,pin.data(),6);
        Digest salt=hash(transcript,sizeof transcript);prk=hash(bytes.data(),bytes.size(),&salt);
        Digest proof=derive("Client");sock.write(proof.data(),32,1000,&display);
        BYTE response[33];sock.read(response,sizeof response,12000,&display);
        ensure(response[0]!=0,L"Kod eşleşmedi. Telefondaki altı rakamı tekrar gir.");
        ensure(equalDigest(response+1,derive("Phone")),L"Alıcı doğrulanamadı. Yeni bir kod al.");
        ensure(response[0]==1,L"Android ses çıkışı hazır değil. Alıcıdaki uyarıyı kontrol et.");
        tx=std::make_unique<Gcm>(derive("FromPC"));rx=std::make_unique<Gcm>(derive("FromPhone"));
    }
    bool ready()const{return tx&&rx;}
    void send(int kind,int epoch,int a=0,int b=0){
        BYTE raw[16],sealed[32];put32(raw,kind);put32(raw+4,epoch);put32(raw+8,a);put32(raw+12,b);
        tx->encrypt(raw,sealed,16);sock.write(sealed,32,360);
    }
    bool read(Message& m){
        if(!sock.poll())return false;
        BYTE sealed[32],raw[16];sock.read(sealed,32,650);rx->decrypt(sealed,raw,16);
        m={(int)get32(raw),(int)get32(raw+4),(int)get32(raw+8),(int)get32(raw+12)};return true;
    }
    void shutdown(int epoch,bool receivedBye)noexcept{
        if(!ready()||!sock.open())return;
        try{send(Bye,epoch);u64 last=now()+800;
            while(!receivedBye && now()<last){Message m;if(read(m)){if(m.kind==Bye)break;}else Sleep(8);}
        }catch(...){}sock.close();
    }
};
class AudioPort {
    Socket s;std::unique_ptr<Gcm> data;
public:
    u32 count=0,acked=0;u64 sentAt=0,heard=0;
    void attach(Control& ctrl,Model& m,Link link,int port,int generation){
        ensure(port>1023&&port<=65535&&port!=kPort,L"Ses portu doğrulanamadı.");
        s.connectTo(link,port,1900,m);
        string suffix="-"+std::to_string(generation);auto token=ctrl.derive("Join"+suffix);
        s.write(token.data(),32,600,&m);s.read(token.data(),32,8500,&m);
        ensure(equalDigest(token.data(),ctrl.derive("Grant"+suffix)),L"Yeni ses portu doğrulanamadı.");
        data=std::make_unique<Gcm>(ctrl.derive("Audio"+suffix));sentAt=heard=now();
    }
    void acknowledge(u32 n){
        ensure(n>=acked&&n<=count,L"Ses sırası doğrulanamadı.");if(n>acked){acked=n;heard=now();}
    }
    bool space()const{return count-acked<12;}
    void send(const void* p){
        BYTE sealed[kPcm+16];data->encrypt((const BYTE*)p,sealed,kPcm);s.write(sealed,sizeof sealed,230);count++;sentAt=now();
    }
};
} // namespace tini
