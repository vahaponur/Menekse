**Menekşe @VERSION@**, mor bir TB-303 tarzı acid bassline synthesizer. Herkese ücretsiz ve açık kaynak (AGPLv3).
*A violet TB-303 style acid bassline synthesizer. Free for everyone, open source (AGPLv3).*

| Sistem / System | Dosya / File | İçinde / Contains |
|---|---|---|
| macOS 11+, Apple Silicon + Intel | `Menekse-@VERSION@-macOS-universal.zip` | VST3, Audio Unit, Standalone |
| Windows 10+, 64 bit | `Menekse-@VERSION@-Windows-x64.zip` | VST3, Standalone |
| Linux x86-64, glibc 2.35+ | `Menekse-@VERSION@-Linux-x64.tar.gz` | VST3, Standalone |

**Kurulum:** arşivi aç, içindeki `INSTALL.txt`'yi izle. Kullanım için [rehber](https://github.com/vahaponur/Menekse/blob/main/docs/REHBER.md).
*Unpack and follow `INSTALL.txt`.*

**İmza:** dosyalar Apple ya da Microsoft sertifikasıyla imzalı değildir; sistem ilk açılışta uyarır. `INSTALL.txt` ne yapılacağını anlatır.
*Not signed with an Apple or Microsoft certificate, so your system will warn you the first time.*

**Deneme durumu:** her platformda GitHub Actions'ta kendi testlerinden ve pluginval'den (en sıkı seviye), macOS'ta ayrıca `auval`'dan geçti. Bu sürüm gerçek bir DAW'da elle denenmedi; Windows ve Linux sürümleri gerçek bir bilgisayarda hiç açılmadı. Sorun görürsen [Issues](https://github.com/vahaponur/Menekse/issues) sayfasına yaz.
*Passed its own tests and pluginval (strictest level) on every platform, plus `auval` on macOS. This version has not been tried by hand in a real DAW, and the Windows and Linux versions have never been opened on a real computer. Please report problems under [Issues](https://github.com/vahaponur/Menekse/issues).*

**Dosya gerçekten buradan mı? / Is the file genuine?** `gh attestation verify <file> --repo vahaponur/Menekse`
