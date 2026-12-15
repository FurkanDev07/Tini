# Tını v1.0.0 — İlk sürüm

Windows sesini USB kablosu üzerinden Android telefonuna veya tabletine aktar. Kulaklığını Android’e bağlayarak videoları ve müzikleri dinleyebilir, desteklenen oynatıcıları kulaklığın tuşlarıyla yönetebilirsin.

## İndirilecek dosyalar

| Dosya | Nerede kullanılır? |
| --- | --- |
| `Tini-v1.0.0-Windows-x64.zip` | Windows 10/11 x64 · ZIP’i çıkar ve `Tini.exe`yi aç. İçinde Türkçe kılavuz ve lisanslar var. |
| `Tini-v1.0.0-Android.apk` | Android 8.0 ve üzeri · İmzalı telefon ve tablet uygulaması. |
| `SHA256SUMS.txt` | İki dosyanın SHA-256 değerleri. |

Uygulamayı kullanmak için **hem ZIP’i hem APK’yı** indir. Otomatik oluşturulan “Source code” arşivlerini indirmen gerekmez.

## İlk bağlantı

1. Android cihazını veri aktarabilen bir USB kablosuyla bilgisayarına bağla.
2. Android’de **USB internet paylaşımı** seçeneğini aç. Bu sırada bilgisayardaki diğer uygulamalar mobil internetini kullanabilir.
3. Android’de **Eşleştirme kodu al**’a dokun. Altı rakamı bilgisayarda gir ve **Sesi aktar**’ı seç.
4. Düşük ses düzeyinde **Test sesi** ile başla. Ayrılmadan önce oynatıcıyı duraklat, ardından **Aktarımı durdur**’u seç.

## Bu sürümde

- 48 kHz, 16 bit stereo ses; tek kullanımlık eşleştirme kodu ve AES-256-GCM ile şifreli aktarım.
- PC’yi sessize alma ve normal kapanışta önceki ses ayarlarını geri yükleme.
- Android’de hoparlör, kablolu, uyumlu USB ve Bluetooth kulaklıklar arasında geçiş.
- Uzun dinlemelerde saat farkı düzeltmesi, cızırtı izleyicisi, otomatik ve elle port yenileme. Yenileme durumu iki cihazda da görünür.
- Uyumlu kulaklıklardan oynat/duraklat, durdur, önceki/sonraki parça ve ses düzeyi denetimi.

**Uyumluluk:** USB üzerinden internet paylaşımını destekleyen bir cihaz gerekir. İçerik koruması, özel ses modu veya sürücü özellikleri yakalamayı sınırlayabilir. Tüm kulaklıklar düğme olaylarını Android’e iletmez. Bluetooth ek gecikme oluşturabilir.

**Doğrulama:** Windows dosyası Authenticode imzası taşımaz. Android paket adı `tr.tini.usb`, sürüm kodu `10000`. Dağıtım sertifikasının SHA-256 parmak izi (APK dosyasının özeti değildir):

```text
9b7113baa58814d60d1dd321e3b413d11fb769167da83caebb84d900cfcc78d9
```

Tını MIT lisanslıdır. Birlikte dağıtılan bileşenlerin bildirimleri Windows paketindeki `licenses/` dizinindedir.
