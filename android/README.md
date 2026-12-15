# Tını · Android alıcısı

`tr.tini.usb` · Android 8.0+ (API 26) · Hedef API 36 · Java

Kullanmak için [hazır APK’yı](../releases/) kur. Cihazın USB üzerinden internet paylaşımını desteklemesi gerekir. Mikrofon, konum, depolama veya rehber izni istenmez. Bildirim izni verirsen ekran kapalıyken de aktarım durumunu ve denetimleri görebilirsin.

## Kaynak düzeni

| `app/src/tr/tini/usb/` | Sorumluluk |
| --- | --- |
| `MainActivity`, `Figure`, `Transport` | Telefon ve tablet arayüzü, yardım, ses ve medya kontrolleri |
| `PhoneService`, `Session` | Ön plan hizmeti, eşleştirme, oturum ve port değişimi |
| `UsbRoute`, `Wire` | Yerel bağlantının seçimi, doğrulama ve şifreleme |
| `Speaker`, `Reservoir`, `SignalWatch` | Oynatma, saat farkı düzeltmesi ve cızırtı izleme |
| `MediaRoute`, `MediaPad` | Çıkış seçimi, Android medya oturumu ve ses seviyesi değişiklikleri |

Kaynaklar `app/` altında, bağımsız JVM sınamaları `tests/` altındadır. Proje Gradle yerine Android SDK komut satırı araçlarını kullanır. Depo kökünden:

```bash
bash android/test.sh
bash android/build.sh --unsigned
```

İmzasız APK doğrudan kurulamaz. `SIGNER.sha256`, dağıtım sertifikasının **açık parmak izidir**. Özel anahtar ya da parola değildir. İmzalama ve bağımsız derlemeler için [derleme kılavuzuna](../docs/DERLEME.md), kullanım için [kurulum kılavuzuna](../docs/KULLANIM.md) bak.
