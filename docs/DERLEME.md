# Kaynaktan derleme

Hazır uygulamalar için [dağıtım klasörünü](../releases/) kullan. Aşağıdaki adımlar uygulamayı geliştirmek veya yeni bir dağıtım oluşturmak içindir. Bütün komutları **depo kökünde**, Linux x86-64 veya WSL 2’de Bash ile çalıştır. Windows hedefi MinGW-w64 ile çapraz derlenir. Android Studio ve Gradle gerekmez.

## 1. Ortamı hazırla

Ortak araçlar: Python 3.9+, Bash, GNU coreutils, `find` ve `sort`. Windows için MinGW-w64 **POSIX** sürümü ve binutils; Android için JDK 17 veya 21, Android SDK Platform 36 ve Build Tools 36.0.0 kullan. `java`, `javac` ve gerekirse `keytool` PATH’te olmalı.

Örnek, Debian 13:

```bash
sudo apt-get update
sudo apt-get install python3 g++-mingw-w64-x86-64-posix binutils-mingw-w64-x86-64 openjdk-21-jdk-headless
```

Android SDK komut satırı araçlarını kurduktan sonra SDK konumunu kendi sistemine göre ayarla. Android Studio kullanıyorsan SDK Manager’dan aynı iki bileşeni seçebilirsin.

```bash
export ANDROID_SDK_ROOT="$HOME/Android/Sdk"
"$ANDROID_SDK_ROOT/cmdline-tools/latest/bin/sdkmanager" \
  'platforms;android-36' 'build-tools;36.0.0'
python3 tools/version.py
```

`ANDROID_HOME` da desteklenir. `tools/version.py`, `VERSION` dosyasıyla Android sürüm adı ve kodunun, Windows kaynak/manifest alanlarının ve iki arayüzde görünen sürüm metinlerinin uyumunu denetler.

## 2. Derle ve sına

| Amaç | Komut | Çıktı |
| --- | --- | --- |
| Windows x64 | `bash windows/build.sh` | `build/Tini.exe` |
| Android, imzasız | `bash android/build.sh --unsigned` | `build/Tini-unsigned.apk` |
| Android, JVM sınamaları | `bash android/test.sh 2` | Yönlendirme, sinyal ve 2 dakikalık hızlandırılmış zamanlama testi |
| Hazır sürümü doğrula | `python3 tools/release.py verify` | Sürüm, dosya listesi, özet, PE, APK ve imza kontrolü |

Windows betiği `TINI_CC`, `TINI_CXX`, `TINI_WINDRES` ile farklı MinGW komutlarını kabul eder. İkon depoda hazırdır; değiştirmek için Pillow yüklü bir ortamda `python3 windows/assets/icon.py` çalıştır. Uygulama C++17, Win32, WASAPI, CNG ve Windows medya API’lerini kullanır. Dağıtım ikilisi dinamik bir MinGW kurulumu gerektirmez.

Android betiği kaynakları AAPT2 ile işler, `javac` ile derler, D8 ile DEX oluşturur ve `zipalign` ile hizalar. İmzasız APK yalnızca derleme kontrolü içindir. Kurulum için imza zorunludur. Ayrıntılı sınamalar [TESTLER.md](TESTLER.md) belgesindedir.

## 3. Android’i yerel olarak imzala

**İndirdiğin hazır APK zaten imzalıdır.** Bu bölüm yalnızca kendi derlemelerini imzalamak içindir. Projede özel anahtar yoktur. Dağıtım sertifikasının herkese açık parmak izi [android/SIGNER.sha256](../android/SIGNER.sha256) içindedir. Parmak izinden özel anahtar üretilemez. Aynı paket adına yerinde güncelleme göndermek için aynı imzalama kimliğini koru.

Bağımsız bir dağıtım başlatıyorsan kendine ait yeni bir anahtar oluştur. Var olan dağıtımın anahtarı varsa **bu oluşturma adımını atla**. Örnekteki anahtar ve parola yolu deponun dışında kalmalıdır:

```bash
umask 077
export TINI_KEYSTORE="$HOME/.keys/tini/uygulama.p12"
export TINI_KEY_ALIAS=tini
export TINI_PASSWORD_FILE="$HOME/.keys/tini/parola.txt"
mkdir -p "$HOME/.keys/tini"
keytool -genkeypair -storetype PKCS12 -keystore "$TINI_KEYSTORE" \
  -alias "$TINI_KEY_ALIAS" -keyalg RSA -keysize 3072 -validity 10000
```

`keytool` parolayı etkileşimli sorar. Anahtar ve depo için aynı parolayı kullan. Parolayı komut satırına veya betiğe yazma. Parola dosyasını bir sır yöneticisiyle oluşturabilir veya özel bir Bash oturumunda şu şekilde girebilirsin:

```bash
umask 077
read -r -s -p 'Depo parolası: ' password; printf '\n'
printf '%s\n' "$password" > "$TINI_PASSWORD_FILE"
unset password
chmod 600 "$TINI_KEYSTORE" "$TINI_PASSWORD_FILE"
bash android/build.sh --signed
```

Sonuç `build/Tini.apk` dosyasıdır. Araç `apksigner verify` ve `zipalign -c` çalıştırır. Anahtar ile kurtarma bilgilerini güvenli, ayrı ve yedekli sakla. Bunları Git’e, dağıtım ZIP’lerine, iş akışlarına veya hata bildirimlerine ekleme.

**Bağımsız bir çatalda** kendi paket kimliğini ve dağıtım adını seç. Paket adını değiştirirken manifesti, Java paketlerini, uygulama eylem adlarını, testleri ve `tools/release.py` içindeki kimlik kontrolünü birlikte ele al. Kendi sertifikanın `Signer #1 certificate SHA-256 digest` değerini kontrol edip `android/SIGNER.sha256` dosyasını ve sürüm notlarını kendi projen için güncelle. Farklı anahtarla imzalanmış bir uygulama aynı paket adlı kurulumun üzerine yüklenemez.

## 4. Yeni dağıtımı hazırla

Sürümü artırmadan önce [yayımlama kılavuzunu](YAYINLAMA.md) oku. `python3 tools/release.py package` sadece `build/Tini.exe`, imzalı `build/Tini.apk`, Windows kılavuzu ve açıkça listelenmiş lisansları kullanır. Özetleri oluşturur, doğrulamadan geçen dosyaları `releases/vX.Y.Z/` dizinine koyar. Aynı sürümün var olan paketlerinin üzerine yazmaz. `--replace` yalnızca **henüz yayımlanmamış** bir deneme için kullanılmalıdır.

Windows ZIP zaman damgasını sabitlemek için `SOURCE_DATE_EPOCH` tanımlanabilir. Farklı derleyiciler, SDK’lar ve imzalama kimlikleri farklı dosya özetleri üretebilir. Hazır `v1.0.0` dağıtımı için MinGW-w64 12, GCC 14 POSIX ve Android Build Tools 36.0.0 kullanıldı. Dağıtım araç zinciri değişirse [üçüncü taraf bildirimlerini](../licenses/README.md) de gözden geçir.
