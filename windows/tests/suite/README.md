# Yerel bütünleştirme düzeneği

Bu testler dağıtım derlemesinin parçası değildir. `doubles/` yalnızca JVM’deki Android benzetimi içindir. `usb-fixture.exe` USB yerine geri döngü bağlantısı kullanan test programıdır; `Tini.exe` olarak dağıtılmamalıdır.

## Hazırlama

[Derleme ortamına](../../../docs/DERLEME.md) ek olarak Wine x64 gerekir. Python 3.9+ ve bir JDK kullan. Depo kökünde:

```bash
export Q="$(mktemp -d)"
export J="$ANDROID_SDK_ROOT/platforms/android-36/android.jar"
export V="$Q/screens" L="$Q/logs" NAME=kontrol
bash windows/tests/suite/prepare
mkdir -p "$V" "$L"
```

`Q` başlangıçta boş ve özel bir geçici klasör olmalı. Betik test programlarını burada derler, stereo tonlar ve yapay gürültü üretir. `CXX` verilmezse `x86_64-w64-mingw32-g++-posix` kullanılır. `J` verilmezse platform `ANDROID_SDK_ROOT` üzerinden bulunur.

## Ağ ve PCM sınamaları

Ayrı bir Wine ortamında `wine64` komutunun PATH’te olduğundan emin ol. JVM eşini başlatan betik `READY` yanıtını bekler. İlk denemede kodun reddedilmesi beklenir. Sonraki denemede üç ses portu, toplam 810 PCM paketi ve 27 komut doğrulanır.

```bash
wine64 "$Q/formats.exe"
python3 "$Q/interop.py"
```

## Pencere ve ses senaryoları

**Kişisel masaüstünde çalıştırma.** Tuş ve ses düzeyi komutları gerçekten gönderilir. Ayrı Wine öneki, izole PulseAudio sanal çıkışı (48 kHz stereo), `paplay`, Xvfb (1280×920, 96 DPI), `xdotool`, `xwininfo` ve Pillow ImageGrab kullan. Normal PulseAudio tampon ayarlarını koru. `PULSE_LATENCY_MSEC` gibi zorlanmış gecikme ayarları benzetimde paket atlamalarına ve cızırtı sınamasının hatalı sonucuna yol açabilir.

Aşağıdaki komutları aynı yalıtılmış ortamda sırayla çalıştır. İlk GUI testi derlenmiş dağıtım ikilisini, sonuncusu geri döngü düzeneğini kullanır. `checkpcm.py` isteğe bağlıdır ve NumPy gerektirir.

```bash
python3 "$Q/release.py" "$PWD/build/Tini.exe"
python3 -u "$Q/live.py" sim
python3 "$Q/checkpcm.py" sim
python3 -u "$Q/live.py" cut
python3 -u "$Q/flow.py"
```

`sim` elle ve yapay parazitle otomatik yenilemeyi, `cut` Android’den durdurmayı dener. `flow.py` küçültülmüş pencere bildirimini, medya anahtarını, bağlantı kaybını ve test sesini de çalıştırır. Ekran görüntüleri `V`, PCM verisi `Q` altındadır. İşin bittiğinde özel test klasörünü ve çıktıları sil. Donanım kabul listesi: [TESTLER.md](../../../docs/TESTLER.md).
