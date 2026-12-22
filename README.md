![Tını — Windows’tan Android’e USB ses aktarımı](docs/media/tini.svg)

**Tını**, bilgisayarında çalan sesi USB kablosuyla Android telefonuna veya tabletine aktarır. Kulaklığını Android cihazına bağlayıp Windows’taki videoyu dinleyebilir, desteklenen oynatıcılarda parçayı değiştirebilir veya oynatmayı duraklatabilirsin.

## İndir · v1.0.0

İlk kurulum için **iki dosyayı da indir**. Kaynak kodu derlemen gerekmez.

| Cihaz | İndir | Kurulum |
| --- | --- | --- |
| Windows 10 / 11 · x64 | **[Windows ZIP](releases/v1.0.0/Tini-v1.0.0-Windows-x64.zip?raw=true)** | ZIP’i çıkar, `Tini.exe` dosyasını aç. |
| Android 8.0+ · Telefon / Tablet | **[Android APK](releases/v1.0.0/Tini-v1.0.0-Android.apk?raw=true)** | İmzalı APK’yı Android cihazına kur. |

[Sürüm notları](releases/v1.0.0/) · [SHA-256 özetleri](releases/v1.0.0/SHA256SUMS.txt) · [Dosya doğrulama](docs/DOGRULAMA.md) · [Tüm sürümler](releases/)

## İlk bağlantı

1. Android cihazını **veri aktarabilen bir USB kablosuyla** bilgisayara bağla. Android ayarlarında **USB internet paylaşımı** seçeneğini aç.
2. Android’de Tını’yı aç ve **Eşleştirme kodu al**’a dokun. Altı haneli kod üç dakika geçerlidir.
3. Kodu Windows’ta gir, **Sesi aktar**’a tıkla. Kulaklığının sesini düşür ve **Test sesi** ile bağlantıyı kontrol et.
4. Bilgisayarda bir müzik veya video başlat. İşin bitince önce oynatmayı duraklat, sonra iki cihazdan birinde **Aktarımı durdur**’u seç.

> **Mobil veri:** Ses, USB paylaşımının oluşturduğu yerel ağdan geçer. Paylaşım açıkken Windows ve diğer uygulamalar mobil internetini kullanabilir. İşin bitince paylaşımı kapat. USB hata ayıklama gerekmez.

<p align="center">
  <img src="docs/media/windows-aktarim.png" width="365" alt="Windows göndericisi: ses izleyicisi, kulaklık tuşları, test sesi ve port yenileme">
  &nbsp;&nbsp;
  <img src="docs/media/android-baslangic.png" width="245" alt="Android alıcısı: kablo bağlantısı ve eşleştirme kodu alma">
</p>

## Dinlerken

- **Şifreli stereo ses:** 48 kHz, 16 bit PCM; oturum ve ses kanallarında AES-256-GCM. Hesap ve mikrofon gerekmez.
- **Bilgisayar sessizde:** Tını aktarım sırasında Windows çıkışlarını sessize alır, normal kapanışta önceki ayarları geri yükler. Kabloyu çekmeden önce oynatmayı duraklat.
- **Kulaklık denetimi:** Android’de hoparlör, kablolu kulaklık, desteklenen USB ses aygıtı veya Bluetooth kullan. Windows’taki **Kulaklık tuşları** anahtarıyla medya ve ses düzeyi denetimini açıp kapat.
- **Uzun dinlemeler:** Tını iki cihazın ses saatleri arasındaki farkı dengeler. Süren cızırtı veya kesinti algıladığında ses portunu yeniler ve iki cihazda da durumu gösterir. Gerekirse **Portu yenile**’yi seç.
- **Arka planda çalışma:** Pencereyi kapattığında Tını kapanmaz; görev çubuğunun **Gizli Simgeler** bölümünde görünmeye devam eder ve aktarım sürer. Simgeye tıklayarak pencereyi geri açabilir, sağ tıklayıp **Çıkış** ile uygulamayı kapatabilirsin.

Cihazın USB internet paylaşımını desteklemesi gerekir. Korumalı içerik, bazı sürücüler ve oynatıcılar aktarımı sınırlayabilir. Her kulaklık düğme olaylarını Android’e iletmez. Windows uygulaması Authenticode ile imzalanmamıştır.

**[Ayrıntılı kurulum ve sorun giderme →](docs/KULLANIM.md)**

## Kaynak kodu ve dağıtım

| Konum | İçerik |
| --- | --- |
| [windows/](windows/) | C++17 · Windows göndericisi, ikon, kaynaklar ve bütünleştirme testleri |
| [android/](android/) | Java · Android alıcısı, uygulama kaynakları ve JVM testleri |
| [tools/](tools/) | Sürüm eşitleme, paketleme ve doğrulama betikleri |
| [releases/](releases/) | Dağıtıma hazır Windows ZIP’i, Android APK’sı, özetler ve sürüm notları |
| [docs/](docs/) | Kullanım, mimari, derleme, test ve yayımlama belgeleri |
| [licenses/](licenses/) | Üçüncü taraf çalışma zamanı bildirimleri ve lisans metinleri |

[Mimari](docs/MIMARI.md) · [Derleme](docs/DERLEME.md) · [Testler](docs/TESTLER.md) · [GitHub’da yayımlama](docs/YAYINLAMA.md) · [Sürüm geçmişi](CHANGELOG.md)

## Lisans ve katkı

Tını’nın kaynak kodu ve belgeleri [MIT](LICENSE) lisanslıdır. Windows dağıtımı kendi `README.md` dosyasını, MIT metnini ve [üçüncü taraf bildirimlerini](licenses/README.md) içerir. APK’da MIT metni `assets/LICENSE` yolundadır.

[Katkıda bulunma](CONTRIBUTING.md) · [Güvenlik ve gizlilik](SECURITY.md)
