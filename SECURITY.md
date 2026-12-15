# Güvenlik ve gizlilik

## Sorun bildirme

En güncel yayımlanmış sürüme odaklanıyoruz. Güvenlik açığını herkese açık bir sorunda paylaşma. Depoda etkinse **Security → Report a vulnerability** ile özel bildirim gönder. Bu seçenek yoksa bir bakımcıdan, ayrıntıları paylaşmadan önce özel bir iletişim yolu iste. Raporunda etkilenen sürümleri, etkisini ve kişisel veri içermeyen tekrarlama adımlarını belirt. Parola, eşleştirme kodu veya imzalama anahtarı gönderme.

## Kullanım sınırları

- Tını, kendi bilgisayarınla kendi Android cihazın arasındaki güvenilir USB bağlantısı için tasarlandı. Eşleştirmeyi tanımadığın bilgisayarda başlatma. Bağlantı noktalarını internete yönlendirme.
- **Altı rakamlı kod** en fazla 3 dakika ve bir eşleştirme için geçerlidir. Üç hatalı koddan sonra yeni kod gerekir. Kodu ekran görüntüsüyle paylaşma.
- Bağlantı, Android’in USB internet paylaşımının oluşturduğu yerel IPv4 ağı üzerinden kurulur. Windows USB ağ bağdaştırıcılarını seçer. Android arayüz bilgisi kısıtlı olduğunda bağlanılabilecek yerel adresler daha geniş olabilir. Özel alt ağ denetimi, fiziksel kablonun karşı ucunu kriptografik olarak kanıtlamaz.
- Ses ve komutlar oturum anahtarlarıyla şifrelenir. Eşleştirme tasarımı bağımsız güvenlik denetimi görmemiştir; kısa kod, sertifika tabanlı kimlik doğrulama veya standart bir PAKE protokolü değildir. Güvenilmeyen ağlarda kullanma.
- Uygulama mikrofonu kullanmaz. Aktarılan ses, bilgisayarın paylaşımlı ses karışımıdır; bildirimler ve başka uygulamaların sesleri de aktarılabilir. Normal kullanımda sesi dosyaya kaydetmez, bir bulut hizmetine göndermez ve telemetri toplamaz. Android’de kullanıcı ses tercihi ve bildirim izni sorulup sorulmadığı yerelde tutulur.
- Android `INTERNET` iznini yerel TCP soketleri, ön plan hizmeti ve bildirim izinlerini arka planda oynatma, `WAKE_LOCK` iznini aktarım sırasında işlemciyi uyanık tutmak için kullanır. USB internet paylaşımı Windows’taki başka uygulamaların mobil veri kullanmasına yol açabilir.
- Kulaklık denetimi, eşleştirilmiş Android cihazının PC oynatıcısına belirli medya komutlarını ve ses seviyesini iletmesine izin verir. Windows’ta **Kulaklık tuşları** seçeneğini kapatabilirsin. Genel amaçlı klavye veya uzaktan komut kanalı yoktur.
- Sessize alma bir mahremiyet garantisi değildir. Donanım ve sürücü davranışı, kablonun çıkması, ses aygıtının değişmesi veya programın zorla kapatılması sesi açabilir ya da kapalı bırakabilir. Hassas içerikte başlamadan önce test et.

## Dağıtım

[SHA-256 özetlerini](releases/) güvendiğin bir kanaldan doğrula. Bir arşivle aynı kaynaktan alınan özet, tek başına yayımlayanın kimliğini kanıtlamaz. Windows uygulaması Authenticode ile imzalanmamıştır. Android için [dağıtım sertifikasının SHA-256 parmak izi](android/SIGNER.sha256) açıktır; özel anahtar ve parolalar depoda bulunmaz.

Anahtarın sızdığından şüpheleniyorsan dağıtımı durdur ve bakımcıya özel olarak ulaş. Dosyayı son commit’ten silmek önceki kopyaları geçersiz kılmaz. Sürüm etiketlerine kimlerin yazabildiğini kısıtla; iş akışındaki yazma yetkisi yalnızca etiketle çalışan taslak adımında gereklidir.
