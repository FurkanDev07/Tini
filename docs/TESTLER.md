# Testler ve cihaz kontrol listesi

## Otomatik sınamalar

[Derleme ortamını](DERLEME.md) hazırla ve depo kökünde çalıştır:

```bash
python3 tools/version.py
bash android/test.sh
bash android/test.sh 65
python3 tools/release.py verify
```

`bash android/test.sh` gerçek bir Android cihazı gerektirmez. `65` parametresi şifreleme, oynatıcı saat farkı ve sinyal testini **65 dakika ses verisi** ile hızlandırılmış çalıştırır. `bash android/test.sh 31 wall` 31 dakikalık veriyi gerçek zamanlı olarak üretir. Bu sınamalar toplam gecikmeyi ölçmez. Son komut, var olan dağıtım dosyalarını doğrular; imzalama anahtarı gerekmez.

## v1.0.0 için yapılan kontroller

| Kontrol | Gözlem |
| --- | --- |
| Android çıkış ve sinyal mantığı | 47 yönlendirme durumu ve 17 yapay sinyal senaryosu geçti. Tek kanallı parazit, kesikli gürültü, kısa darbeler ve saf tonlar dahil. |
| Uzun akış | Hızlandırılmış 65 dakikada 748.800.000 bayt PCM şifrelenip çözüldü. Bu senaryoda benzetilen tampon doluluğu 54,97–64,33 ms aralığında kaldı. |
| Windows dönüşümü | 32–192 kHz arasında altı örnekleme hızı, mono PCM 16/24/32 bit ve sessizlik denetimleri geçti. |
| İki uç arasındaki iletişim | Yanlış kod reddedildi. Üç farklı ses portunda 270’er PCM paketi içerik olarak karşılaştırıldı; toplam 27 komutun cevabı alındı. |
| Pencere ve oturum | Dağıtım EXE’sinde kod girişi, yapıştırma, temizleme, yardım, ikinci örnek ve kapanış denendi. Ayrı geri döngü düzeneğinde elle ve yapay cızırtıyla otomatik yenileme, küçültülmüş pencere bildirimi, kulaklık denetimi ve alıcıdan durdurma denendi. |
| Android kurulumu | İmzalı APK Android 9 emülatörüne kuruldu. Kurulu dosyanın SHA-256 değeri dağıtım APK’sıyla eşleşti; sistem sürüm adı `1.0.0` ve sürüm kodu `10000` gösterdi. |
| Paketler | Windows x64 GUI, sürüm kaynakları, sistem DLL’leri ve arşiv içeriği; APK sürümü, izinler, hizalama ve v2/v3 imzası; iki paket için SHA-256 ve arşiv bütünlüğü denetlendi. |

Windows sınamalarında Wine, izole bir sanal ses çıkışı ve bazı akışlarda gerçek Android ses aygıtı yerine JVM test nesneleri kullanılır. Bunlar gerçek USB kablosu, Bluetooth donanımı, Windows sürücüsü, yerel WinRT medya oturumu veya bütün cihazlarda fiziksel sessizlik garantisi değildir. [Yerel bütünleştirme düzeneği](../windows/tests/suite/README.md) yalnızca ayrı bir test ortamında kullanılmalıdır.

## Fiziksel cihaz kontrol listesi

- [ ] Windows 10 ve 11 x64’te, Android telefon ve tablette doğru kodla bağlan; yanlış ve süresi geçmiş kodu dene. Etkin kodu kayıt altına alma.
- [ ] Aktarım öncesi Windows ses düzeyini ve sessiz durumunu not et. Düşük sesle başla. Aktarım, normal durdurma, kablo kesintisi ve varsayılan çıkış değişiminde ses davranışını kontrol et.
- [ ] Test sesini ve korumasız bir videoyu dinle. Kablolu kulaklık, hoparlör ve Bluetooth arasında geçiş yap. Ekran kapalıyken de dene.
- [ ] Windows’ta **Kulaklık tuşları** açık ve kapalıyken oynat/duraklat, durdur, parça değişimi ve her iki ses tuşunu dene. Desteklenmeyen tuşları ve oynatıcıyı kaydet.
- [ ] En az bir saat dinle. Cızırtının başlama zamanını ve yenileme sonucunu not et. Her iki taraftan **Portu yenile**’yi ayrıca çalıştır. PC penceresi küçültüldüğünde ve Android arka plandayken bildirimi kontrol et.
- [ ] Aktarımı iki uçtan ayrı ayrı durdur. Oynatıcıyı duraklatmadan kulaklığı veya USB kablosunu çıkarma.
