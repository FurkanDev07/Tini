# Katkıda bulunma

Bir sorun bildirirken Windows ve Android sürümlerini, iki Tını sürümünü, ses çıkışını, kullandığın oynatıcıyı ve tekrarlama adımlarını yaz. Cızırtı için yaklaşık süreyi ve **Portu yenile** düğmesinin sonucunu belirt. Eşleştirme kodunu, kişisel medyanı veya özel hata kayıtlarını ekleme. Güvenlik bildirimleri için [SECURITY.md](SECURITY.md) belgesini kullan.

## Kod değişiklikleri

1. Değişiklik için ayrı bir dal aç. İlgisiz biçimlendirme ve dosyaları ekleme.
2. [Kaynak düzenini](docs/MIMARI.md) ve [derleme adımlarını](docs/DERLEME.md) oku. Yeni bir ileti veya ses biçimi ekliyorsan iki ucu birlikte değiştir.
3. `python3 tools/version.py`, `bash android/test.sh 2`, `bash windows/build.sh` ve `bash android/build.sh --unsigned` komutlarını depo kökünde çalıştır. Gerekiyorsa [ek sınamaları](docs/TESTLER.md) uygula.
4. Test düzeneğini gerçek uygulamaya bağlama. `build/` dosyalarını, kişisel sesleri, anahtarları ve parolaları Git’e ekleme. Dağıtım paketlerini sadece yeni bir sürüm hazırlarken ekle; yayımlanmış paketleri değiştirme.
5. Değişikliği ve nasıl sınadığını çekme isteğinde açıkla. Cihazda denenmeyen davranışları ayrıca belirt.

Katkılar [MIT](LICENSE) lisansı altında sunulur. Başka bir kaynaktan alınan dosya ve kodlar için dağıtım hakkını, kaynağı ve gereken bildirimleri ayrıca belirt.
