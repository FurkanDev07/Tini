# İndirilen dosyaları doğrulama

`v1.0.0` için [SHA256SUMS.txt](../releases/v1.0.0/SHA256SUMS.txt) dosyasında **Windows ZIP’inin** ve **Android APK’sının** özetleri var. Dosyaları yeniden sıkıştırma veya adlarını değiştirme. Özetleri doğrulamayı kurulumdan önce yap.

## Windows · PowerShell

İki paketi indirdiğin klasörde bir PowerShell penceresi aç:

```powershell
Get-FileHash -Algorithm SHA256 -Path .\Tini-v1.0.0-Windows-x64.zip, .\Tini-v1.0.0-Android.apk |
    Format-List Path, Hash
```

Her dosyanın `Hash` değerini [özet listesinde](../releases/v1.0.0/SHA256SUMS.txt) aynı ada karşılık gelen 64 karakterle karşılaştır. Büyük ve küçük harf farkı önemli değil. ZIP’i açtıktan sonra `Tini.exe` dosyasını ayrıca kontrol etmek istersen:

```powershell
Get-FileHash -Algorithm SHA256 .\Tini.exe
```

`Tini.exe` için beklenen değer (ZIP’in özeti **değildir**):

```text
0550bf7f8da71806f20bfb329a100bf5176576f1d0559e2256b69573f962c4aa
```

## Linux · terminal

ZIP, APK ve `SHA256SUMS.txt` aynı klasördeyken:

```bash
sha256sum --check --strict SHA256SUMS.txt
```

İki satırda da `OK` beklenir. Uyuşmazlık varsa dosyayı çalıştırma. Doğru sürümü güvenilir bir kaynaktan yeniden indir. Bir dosyanın özeti bütünlüğünü gösterir; güvenilmeyen bir kaynaktan gelen dosya ve özet birlikte değiştirilmiş olabilir.

## Android sertifikası

Bir Android SDK kurulumunda ayrıca şu komutu çalıştırabilirsin:

```bash
"$ANDROID_SDK_ROOT/build-tools/36.0.0/apksigner" verify --verbose --print-certs Tini-v1.0.0-Android.apk
```

`Signer #1 certificate SHA-256 digest` alanını [yayıncının sertifika parmak iziyle](../android/SIGNER.sha256) karşılaştır. Bu, APK’nın değişen **dosya** özetinden farklıdır. Açık parmak izi, uygulama güncellemelerini imzalamak için kullanılamaz. Windows uygulamasında Authenticode imzası yoktur.

Depo ve geliştirme araçları da elindeyse, depo kökünden `python3 tools/release.py verify` çalıştırarak hem iki paketi hem de içlerindeki sürüm bilgileriyle lisansları kontrol edebilirsin. Gereksinimler: [Derleme](DERLEME.md).
