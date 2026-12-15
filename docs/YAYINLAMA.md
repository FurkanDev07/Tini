# GitHub’da yayımlama

Bu proje iki farklı ihtiyacı karşılar: kaynak kod depoda, kurulabilir dosyalar ise `releases/v1.0.0/` klasöründedir. **Klasörü GitHub’a yüklemek, GitHub Releases sayfasında otomatik olarak bir sürüm yayımlamaz.** Aşağıdaki iki yöntemden birini kullan.

## 1. Projeyi bir kez yükle

1. Dağıtım arşivini çıkar. `README.md`, `VERSION`, `.github/`, `windows/`, `android/` ve `releases/` öğelerinin yan yana bulunduğu **`Tini` klasörünü depo kökü** olarak kullan. Arşivin kendisini veya bu klasörün bir üstünü yükleme.
2. GitHub’da boş bir depo oluştur. README, lisans ve `.gitignore` oluşturma seçeneklerini kapalı bırak; bunlar pakette var. Uzak deponun HTTPS adresini kopyala.
3. GitHub Desktop ile bu klasörden bir depo oluşturup yayımlayabilir veya Git Bash’te aşağıdaki komutları çalıştırabilirsin. `git add .` öncesinde doğru klasörde olduğunu kontrol et.

```bash
git init -b main
git add .
git status --short
git ls-files .github releases
```

Listede `.github/workflows/ci.yml`, iki dağıtım dosyası, sürüm notları ve `SHA256SUMS.txt` olmalı. Özel anahtar, parola, kişisel ses, test çalıştırılabilirleri veya `build/` olmamalı. Git, `.github` gibi gizli öğeleri de ekler. Web tarayıcısıyla sürükleyip bırakırsan bunların atlanmadığını ayrıca denetle.

```bash
git commit -m "Tını v1.0.0 — ilk sürüm"
read -r -p 'Boş GitHub deposunun HTTPS adresi: ' repo
git remote add origin "$repo"
git push -u origin main
```

Bu aşamadan sonra kullanıcılar ana README’deki iki bağlantıdan dosyalara ulaşabilir. GitHub Releases üzerinden kolay dağıtım için devam et.

## 2A. Etiketle sürüm taslağı oluştur — önerilen

`main` dalındaki **Derleme ve doğrulama** iş akışının yeşil olduğunu kontrol et. Ardından:

```bash
git tag -a v1.0.0 -m "Tını v1.0.0"
git push origin v1.0.0
```

[GitHub Actions iş akışı](../.github/workflows/ci.yml) etiket ve sürüm alanlarını karşılaştırır, Windows ve imzasız Android deneme derlemelerini yapar, JVM sınamalarını çalıştırır. Dağıtım dosyalarının özetlerini, APK imzasını ve Windows ZIP içeriğini denetler. **Deneme derlemelerini yayımlamaz.** Doğrulanmış dosyaları aynen bir **taslağa** ekler:

- `Tini-v1.0.0-Windows-x64.zip`
- `Tini-v1.0.0-Android.apk`
- `SHA256SUMS.txt`

Taslak başlığı `Tını v1.0.0`, metni [sürüm notlarıdır](../releases/v1.0.0/README.md). GitHub’da **Releases → taslağı düzenle → Publish release** ile son onayı ver. Kullanıcılara bu sürüm sayfasının bağlantısını gönder. GitHub’ın eklediği `Source code` arşivleri kaynak kod içindir.

> İş akışı yalnızca eşleşen `vX.Y.Z` etiketi uzak depoya gönderildiğinde taslak oluşturur. Normal dal veya çekme isteğinde yayımlama yapılmaz. Dağıtım adımı GitHub’ın kısa ömürlü `GITHUB_TOKEN` yetkisini kullanır; Android imzalama anahtarını gerektirmez. Etiket oluşturma iznini bakımcılarla sınırla. Kuruluş politikası yazmayı engelliyorsa elle yükleme yöntemini kullan.

## 2B. Elle sürüm oluştur

Otomasyonu kullanmayacaksan depo ayarlarında bu iş akışını kapat veya `v1.0.0` etiketini **önceden göndermek yerine** Releases ekranında oluştur. Daha önce oluşmuş bir taslak varsa onu kullan, ikinci kez oluşturma.

1. **Releases → Draft a new release** bölümünde `v1.0.0` etiketini seç veya `main` dalı üzerinde oluştur.
2. Başlığı `Tını v1.0.0` yap. [Sürüm notlarının](../releases/v1.0.0/README.md) metnini açıklamaya kopyala.
3. `releases/v1.0.0/` altındaki **ZIP, APK ve SHA256SUMS.txt** dosyalarını ekle. Windows ZIP’ini yeniden sıkıştırma, APK’yı yeniden imzalama. Tüm projeyi burada dosya olarak yüklemene gerek yok.
4. Dosya adlarını ve özetleri kontrol edip **Publish release**’i seç. Yayımlanan bağlantılardan iki paketi tekrar indirmek ve özetleri karşılaştırmak iyi bir son kontroldür.

## Bir sonraki sürüm

- Yayımlanmış bir etiketi, APK’yı veya ZIP’i yerinde değiştirme. Yeni bir sürüm numarası kullan.
- `python3 tools/version.py --set X.Y.Z` komutundaki `X.Y.Z` yerine gerçek yeni sürümü yaz. Android sürüm kodu `X × 10000 + Y × 100 + Z` kuralıyla artar; `Y` ve `Z` en fazla 99’dur. Bu uygulama sürümüdür; ağ protokolünün kimliğini değiştirmez.
- `releases/vX.Y.Z/README.md` sürüm notlarını oluştur. Ana README’nin indirme bağlantılarını, `releases/README.md` dizinini ve `CHANGELOG.md` dosyasını güncelle. Eski dizinleri sakla.
- [İki uygulamayı yeni sürümle derle](DERLEME.md) ve [sına](TESTLER.md). Mevcut Android kurulumlarının güncellenebilmesi için **aynı özel imzalama anahtarı** gerekir. Açık kaynak arşivindeki sertifika parmak izi bu anahtarın yerini tutmaz.
- `python3 tools/release.py package` ve `python3 tools/release.py verify` çalıştır. Sadece yeni sürümün doğrulanmış dosyalarını ve ilgili kaynak değişikliklerini commit’e ekle. Dala gönderdikten sonra aynı numarayla yeni etiket oluştur.
