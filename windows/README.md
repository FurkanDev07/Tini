# Tını · Windows x64

**Bilgisayarının sesini Android telefonunda veya tabletinde dinle.** Bu paket Windows göndericisidir. İki cihazı da hazırlamak için aynı sürümün `Android.apk` ile biten dosyasını da indir.

## İlk bağlantı

1. ZIP’i bir klasöre çıkar. İçindeki **`Tini.exe`** kurulum veya yönetici izni gerektirmez. Dosya Authenticode ile imzalanmamıştır. Çalıştırmadan önce ZIP’in SHA-256 değerini, güvendiğin kaynaktaki `SHA256SUMS.txt` ile karşılaştır.
2. Android 8.0 veya üzeri cihazına Tını APK’sını kur. Bir kulaklık kullanacaksan **Android cihazına** bağla. Önce ses düzeyini düşük tut.
3. Veri aktarabilen bir USB kablosuyla iki cihazı bağla. Android ayarlarından **USB internet paylaşımı** seçeneğini aç. USB hata ayıklama gerekmez.
4. Android’de Tını’yı aç, **Eşleştirme kodu al** düğmesine dokun. Altı haneli kod üç dakika geçerlidir. Yalnızca kendi bilgisayarında kullan.
5. Windows 10/11 x64’te `Tini.exe`yi aç. Kodu yaz, **Sesi aktar**’a tıkla. **Test sesi** ile bağlantıyı kontrol et; sonra bilgisayarda bir şarkı veya video başlat.

> **Mobil veri:** Tını, sesi yerel bağlantıdan taşır. USB paylaşımı açıkken Windows ve başka programlar telefonun internet paketini kullanabilir. İşin bitince paylaşımı kapat.

## Dinlerken

- Tını aktarım sırasında Windows çıkışlarını sessize alır. **Aktarımı durdur** ile normal kapanışta önceki ses ayarlarını geri yükler. Kabloyu çekmeden veya kulaklığı çıkarmadan önce oynatıcıyı duraklat; ses yeniden hoparlörlerden gelebilir.
- **Kulaklık tuşları** varsayılan olarak açıktır. Uyumlu oynatıcılarda oynat/duraklat, parça değiştirme, durdurma ve Android medya sesi değişikliklerini bilgisayara iletir. Windows’taki anahtarla kapatabilirsin. Android’deki **Uygulama sesi** kaydırıcısı yalnızca Tını’nın sesini ayarlar.
- Uzun süren cızırtı veya kesinti algılanırsa **“Port yenileniyor, lütfen bekleyin!”** uyarısı görünür. Ses kısa süre durur. Yenileme başarılıysa aynı oturumda devam eder. İstersen iki cihazdan birinde **Portu yenile**’yi seç.
- **Arka planda çalışmaya devam:** Pencereyi kapattığında Tını kapanmaz; görev çubuğunun **Gizli Simgeler** bölümünde görünmeye devam eder ve aktarım sürer. Simgenin sol tıklaması pencereyi geri açar, sağ tıklaması **Çıkış** ile uygulamayı kapatır.
- `F1` yardımı açar veya kapatır. Kod alanında `Ctrl+V` yapıştırır ve `Enter` bağlantıyı başlatır. `Esc` yardımı kapatır, boşta kodu temizler ya da aktarımı durdurur.

## Sorun olursa

| Belirti | Kontrol et |
| --- | --- |
| USB bağlantısı bekleniyor | Şarj kablosu yerine veri kablosu kullan. USB paylaşımını kapatıp aç. Windows’ta USB ağ bağdaştırıcısının etkin olduğunu doğrula. |
| Kod kabul edilmiyor | Kodu Android’den yeniden al. İki uygulamanın da sürümünü `?` ekranından karşılaştır. |
| Test sesi var, müzik yok | Oynatıcının sesini, varsayılan Windows çıkışını ve paylaşımlı modu kontrol et. Korumalı içerik ve bazı ses sürücüleri yakalamayı engelleyebilir. |
| Android’de ses yok | **Ses çıkışı**, **Uygulama sesi**, medya sesi ve Bluetooth’ta **Medya sesi** seçeneğini kontrol et. |
| Ses kesildi | Portu yenile. Bağlantı koptuysa yeni kod al. Uygulama beklenmedik şekilde sonlandıysa Windows ses ve sessiz ayarlarını kontrol et. |
| Tını kapanmıyor | Pencere kapatıldığında uygulama Gizli Simgeler’de durur ve aktarımı sürdürür. Simgeye sağ tıklayıp **Çıkış**’ı seç. |

## Dosyalar ve lisans

- `Tini.exe` — taşınabilir gönderici. Kaldırmak için aktarımı durdur, simge durum çubuğundaki Tını simgesine sağ tıklayıp **Çıkış**’ı seç ve klasörü sil.
- `README.md` — bu kılavuz.
- `LICENSE` — Tını için MIT lisansının tam metni.
- `licenses/` — MinGW-w64, winpthreads ve GCC çalışma zamanı bildirimleri, ek izin ve referans lisans metinleri.

Yeniden dağıtımda lisans ve telif bildirimlerini koru. Kaynak kodu derlemek istersen projenin `docs/DERLEME.md` belgesini kullan.
