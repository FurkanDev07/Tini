# Kurulum ve ilk bağlantı

Tını, **Windows’taki sesi Android cihazından dinlemek** içindir. Telefonun mikrofonunu bilgisayara göndermez. Bluetooth kulaklığı bilgisayara değil, Android cihazına bağla. Bilgisayar ile Android cihazı arasında her zaman USB veri kablosu gerekir.

## 1. İki uygulamayı hazırla

[Dağıtım klasöründen](../releases/) aynı sürümün Windows ZIP’ini ve Android APK’sını indir. [Özetleri kontrol et.](DOGRULAMA.md)

| Windows göndericisi | Android alıcısı |
| --- | --- |
| Windows 10 veya 11, x64. ZIP’i bir klasöre çıkar ve `Tini.exe` dosyasını aç. Kurulum ve yönetici izni gerekmez. | Android 8.0 veya üzeri, USB internet paylaşımını destekleyen telefon veya tablet. İmzalı APK’yı aç ve yükle. |

Windows uygulaması Authenticode ile imzalı değildir. Android, Play Store dışı kurulum için indirmeyi yaptığın uygulamaya izin vermeni isteyebilir. Yalnızca güvendiğin kaynaktan indirdiğin dosyayı kur. Kurulum sonrasında bu izni kapatabilirsin. Cihazın güvenlik korumalarını genel olarak devre dışı bırakma.

> **USB internet paylaşımı neden gerekli?** Tını bu özelliğin oluşturduğu yerel ağdan yararlanır. Klasik dosya aktarımı veya yalnızca şarj modu yeterli değildir. USB hata ayıklama gerekmez. Tını’nın ses bağlantısı için bir çevrimiçi hizmete ihtiyacı yoktur; ancak paylaşım açıkken Windows ve diğer uygulamalar telefonun mobil internetini kullanabilir. Tarifeni kontrol et, işin bitince paylaşımı kapat.

## 2. Kabloyu bağla ve eşleştir

1. Telefon veya tableti **veri aktarabilen** bir USB kablosuyla bilgisayara bağla. Android’in kilidini aç.
2. Android’de Ayarlar içinde **USB internet paylaşımı** seçeneğini ara ve aç. Bu seçenek bazı cihazlarda **Bağlantılar**, **Mobil erişim noktası** veya **İnternet paylaşımı** altındadır. Desteklemeyen bir tablette Tını bağlantı kuramaz.
3. Tını’nın Android ekranında **Eşleştirme kodu al**’a dokun. Bildirim izni istenirse durum ve oynatma denetimleri için izin verebilirsin.
4. Windows’ta **USB bağlantısı hazır** yazdığında Android’deki altı haneyi yaz. İlk rakam sıfırsa onu da gir. **Sesi aktar**’a tıkla. Kod üç dakika ve tek bağlantı için geçerlidir. Üç hatalı denemeden sonra yeni kod al.
5. Kulaklık sesini düşür, Windows’ta **Test sesi**’ni seç. İki kısa tonu duyuyorsan bilgisayarda bir video veya müzik başlat.

<img src="media/windows-baglanti.png" width="390" alt="Windows göndericisi: USB bağlantısı bekleniyor ve altı boş kod kutusu">

`F1` veya `?` yardım ekranını açar. Windows kod alanına `Ctrl+V` ile yapıştırabilir, `Enter` ile bağlanabilirsin. Android ekranındaki `?` simgesi kurulum ve sürüm bilgilerini gösterir.

## 3. Dinle ve yönet

- **Ses çıkışı:** Android ekranında kullanılan çıkış görünür. Kablolu, desteklenen USB veya Bluetooth kulaklığı Android’e bağla. Bluetooth ayarlarında **Medya sesi** açık olmalı. USB kulaklık için cihazın aynı anda iki USB işlevini desteklemesi gerekir. Son kulaklığı çıkarınca ses hoparlörden gelebilir.
- **Uygulama sesi:** Tını’nın Android tarafındaki sesini değiştirir. Android’in medya sesi ayrı bir ayardır; cihazın yan tuşlarıyla değişebilir.
- **Kulaklık tuşları:** Windows’taki anahtar başlangıçta açıktır. Kapatırsan Android’den gelen medya ve ses düzeyi komutları PC’de uygulanmaz. Bu seçim Android’deki fiziksel ses ayarını kilitlemez.
- **Bildirim:** Android bildirimi üzerinden önceki, oynat/duraklat, sonraki ve aktarımı durdurma işlevlerine erişebilirsin. Uygulamayı son kullanılanlardan kaydırarak kapatman aktarımı da sonlandırabilir.

| Android’e ulaşan komut | Windows’ta beklenen davranış |
| --- | --- |
| Oynat / duraklat veya orta düğmeye tek dokunuş | Etkin oynatıcının durumunu değiştirir. |
| Sonraki / önceki veya orta düğmeye hızlı çift / üçlü dokunuş | Sonraki / önceki parçayı ister. |
| Medyayı durdur | Oynatmayı durdurur. USB aktarımını sonlandıran düğmeden farklıdır. |
| İleri / geri sar | Desteklenen oynatıcıda yaklaşık 10 saniye ileriye veya geriye gider. |
| Android medya sesini artır / azalt | Değişen medya düzeyini Windows’a iletir. Aktarım sırasında bilgisayarın sessiz kalması amaçlanır. |

Düğmenin yalnızca kulaklığın içinde yaptığı işlemler Tını’ya ulaşmaz. Tuş desteği kulaklığa, Android’in etkin medya oturumuna ve Windows oynatıcısına bağlıdır. Aktarım sürerken bilgisayarın paylaşımlı sesindeki başka uygulamalar ve bildirimler de duyulabilir.

## 4. Cızırtı veya kesinti olursa

Tını, iki ses kanalı ile oynatma tamponunu izler. Uzun süreli bir sorun algılarsa ses aktarımını kısa süreliğine durdurur ve yeni bir ses portu açar. Ana bağlantı ayaktaysa kodu tekrar yazman gerekmez.

<img src="media/port-yenileniyor.png" width="360" alt="Cızırtı belirtisi algılandığında Windows’ta port yenileme ekranı">

Pencere küçültülmüşken Windows’ta kısa bir uyarı görünür. Android de yenileme durumunu gösterir.

<img src="media/windows-bildirim.png" width="340" alt="Port yenileniyor, lütfen bekleyin! Ses otomatik devam edecek.">

- Ses bozuk ama uyarı çıkmadıysa iki cihazdan birinde **Portu yenile**’yi seç.
- Uyarıdan sonra ses düzelmezse bağlantıyı durdurup yeni kodla eşleştir. Başka bir kablo ve doğrudan bilgisayardaki USB bağlantı noktasını dene.
- Yalnızca tek kayıtta ve hep aynı anda cızırtı duyuyorsan kaydın kendisini kontrol et. İzleyici bütün parazitleri ayırt edemez.

## 5. Bitir

**Önce videoyu veya müziği duraklat.** Windows’ta veya Android’de **Aktarımı durdur**’u seç. Windows’un önceki ses ayarlarını geri yüklemesini bekle. Ardından USB internet paylaşımını kapatıp kabloyu çıkar. Ani kopma veya zorla kapatma sonrasında Windows’un ses ve sessiz ayarlarını kontrol et.

Windows’ta pencereyi kapatmak Tını’yı sonlandırmaz: uygulama görev çubuğunun **Gizli Simgeler** bölümünde durur ve aktarım sürmeye devam eder. Pencereyi geri açmak için simge durum çubuğundaki Tını simgesine tıkla; uygulamayı tamamen kapatmak için sağ tıklayıp **Çıkış**’ı seç.

## Sorun giderme

| Belirti | Ne yapabilirim? |
| --- | --- |
| Windows USB’yi görmüyor | Kabloyu, paylaşımın açık olduğunu ve USB ağ bağdaştırıcısının Windows’ta göründüğünü kontrol et. Yalnızca şarj kablosunu değiştir. |
| Doğru kodla bağlantı kurulmuyor | Uygulamaları ön planda tut. İki tarafta da aynı sürümü kullan, yeni kod al. USB ağı için yerel bağlantıya izin verildiğini kontrol et. İnternete port açma. |
| Test sesi duyuluyor ama video sessiz | Test sesi doğrudan veri akışına eklenir. Oynatıcının sesini, Windows’un varsayılan çıkışını ve paylaşımlı modu kontrol et. Korumalı içerik ve bazı sürücüler yakalamayı engeller. |
| Bluetooth’ta gecikme var | Kablolu kulaklıkla veya cihaz hoparlörüyle karşılaştır. Bluetooth kendi tamponunu ekler. |
| Ekran kapanınca aktarım kesiliyor | Aktarım bildirimini ve cihazın uygulamaya özel arka plan / pil ayarlarını kontrol et. |
| PC yanlış oynatıcıyı yönetiyor | Kullanmadığın diğer medya oturumlarını kapatıp hedef oynatıcıyı etkinleştir. |
| APK yüklenmiyor | Android sürümünü, boş alanı ve dosya özetini kontrol et. Aynı paket adına sahip farklı imzalı kurulum, güncellemeyi engeller. Kaldırma yerel tercihleri siler. |
