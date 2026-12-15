# Tını nasıl çalışır?

Uygulama iki parçadan oluşur. Sesi Windows yakalar; telefon veya tablet eşleştirmeyi başlatır, sesi oynatır ve medya komutlarını Windows’a iletir. Sunucu hesabı veya ayrı bir bulut hizmeti yoktur.

```text
  Windows göndericisi                    Android alıcısı
  ───────────────────                    ───────────────
  WASAPI → stereo dönüşümü ── ses ────→  SignalWatch → Reservoir → AudioTrack
  Win32 / ses koruması     ←─ durum ─→  PhoneService / Session
  Oynatıcı veya medya tuşu ←─ komut ──  MediaSession / MediaPad
```

## 1. Eşleştirme ve denetim

[Windows ağ katmanı](../windows/net.hpp) etkin USB ağ bağdaştırıcısındaki özel IPv4 adreslerini değerlendirir. [Android filtreleri](../android/app/src/tr/tini/usb/UsbRoute.java) kablolu arayüzü ve yerel alt ağı denetler. Android’de arayüz bilgisi gizliyse bir yedek alt ağ denetimi vardır. Bu yöntem fiziksel USB kimlik doğrulaması değildir. [Güvenlik sınırları](../SECURITY.md) geçerlidir.

- Android, altı haneli rastgele kod üretir; tek eşleşme, üç dakika ve en fazla üç hatalı deneme. Windows, Android’deki TCP `45172` denetim noktasına bağlanır.
- [Windows](../windows/crypto.hpp) ve [Android](../android/app/src/tr/tini/usb/Wire.java) geçici P-256 ECDH anahtarları kullanır. El sıkışma, rastgele değerler ve kodla HMAC-SHA-256 üzerinden karşılıklı doğrulama ve anahtar türetme yapılır. Denetimin iki yönünde ve her ses döneminde ayrı AES-256-GCM anahtarları ve sıra sayaçları kullanılır.
- Denetim kanalında ses portu teklifi, alındı ve durum bildirimleri, medya komutu ve sonucu, yenileme veya kapanış iletilir. Hatalı ya da doğrulanamayan paket uygulanmaz. Uygulamanın `1.0.0` sürüm numarası, ağdaki `TNC2` / `TNR2` protokol tanımlarından bağımsızdır.

## 2. Ses ve zamanlama

[Yakalama katmanı](../windows/capture.hpp), desteklenen Windows derlemelerinde Tını’nın işlem ağacını hariç tutan süreç döngüsünü, diğer durumlarda varsayılan paylaşımlı ses çıkışının WASAPI döngüsünü kullanır. Çok kanallı ses stereoya indirgenir ve 48 kHz’e dönüştürülür. Denetim anahtarı doğrulanınca [ses koruması](../windows/silence.hpp) çıkışların sessiz durumunu saklar. Oturum bitiminde değiştirdiği ayarları geri yüklemeye çalışır.

Her blok 480 stereo kare, kanal başına 16 bit ve 10 ms’dir. Şifreleme öncesi 1.920 baytlık PCM verisine 16 baytlık doğrulama etiketi eklenir. Gönderici alındı bildirimleriyle uçuşta kalan blok sayısını sınırlar. **10 ms, toplam gecikme değildir.** Sürücüler, kuyruklar, `AudioTrack` ve özellikle Bluetooth ek süre getirebilir.

[Reservoir](../android/app/src/tr/tini/usb/Reservoir.java) kısa kuyruğu tutar. Ses kartı ve Android oynatma saatleri arasındaki farkı dengelemek için tampon doluluğuna göre bir blokta 477–483 kare arasında ara değerleme yapılır. [Speaker](../android/app/src/tr/tini/usb/Speaker.java), seçili Android medya çıkışına yazar.

## 3. Cızırtı ve port yenileme

[SignalWatch](../android/app/src/tr/tini/usb/SignalWatch.java) mikrofondan değil, çözülmüş sol ve sağ PCM kanallarından ölçüm alır. 100 ms’lik pencerelerde ani sıçramaları, yüksek frekanslı gürültüyü ve kırpılma belirtilerini arar. Kısa darbeler ve düzenli tiz sesler tek başına yenileme nedeni değildir. Son 16 pencereden en az 12’sinin sorunlu olması cızırtı işareti üretir. Bu bir kestirimdir; her paraziti algılayamaz, kaydın içindeki gerçek gürültüyü bağlantı sorunu sanabilir.

[Session](../android/app/src/tr/tini/usb/Session.java) ve [Sender](../windows/player.hpp) denetim bağlantısını korurken ses bağlantısını kesebilir. Yeni port, ses anahtarı, kuyruk ve `AudioTrack` hazırlanır. İki uçta durum güncellenir. Tekrarlanan otomatik denemeler sınırlandırılır. **Portu yenile** aynı işlemi elle başlatır. Denetim bağlantısı da koparsa yeniden eşleştirme gerekir.

## 4. Kulaklık denetimi

[MediaPad](../android/app/src/tr/tini/usb/MediaPad.java) Android medya oturumunda oynatma, parça ve desteklenen sarma tuşlarını alır. Android medya sesi değişikliklerini ayrı izler; aygıt geçişlerinde otomatik ses değişimlerini kısa bir süre yok sayar. Android cihazının kendine özgü bütün fiziksel tuşlarını dinlemez.

[Windows medya işçisi](../windows/remote.hpp) önce geçerli Windows medya oturumuna başvurur. Gerektiğinde desteklenen standart medya tuşlarını gönderir. Yalnızca sınırlı komut kümesi kabul edilir. Sonuç Android’e bildirilir. Bir tuşun işletim sistemine iletilmiş olması, hedef oynatıcının bu tuşa kesin olarak yanıt vereceği anlamına gelmez.
