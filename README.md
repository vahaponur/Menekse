# Menekşe

**TB-303 tarzı mor bir acid bassline synthesizer.** VST3, Audio Unit ve tek başına çalışan uygulama; macOS, Windows ve Linux için. Herkese ücretsiz ve açık kaynak.

[![Build](https://github.com/vahaponur/Menekse/actions/workflows/build.yml/badge.svg?branch=main)](https://github.com/vahaponur/Menekse/actions/workflows/build.yml)
&nbsp;·&nbsp; **[İndir](https://github.com/vahaponur/Menekse/releases/latest)** &nbsp;·&nbsp; **[Kullanım rehberi](docs/REHBER.md)** &nbsp;·&nbsp; **[In English](#in-english)**

![Menekşe'nin paneli: sequencer çalışırken](docs/ui_sequencer.jpg)

## Menekşe nedir?

1980'lerin gümüş renkli bas makinesi TB-303, filtresini açıp kapatırken çıkardığı "cıvıldayan" sesle acid house'u başlattı. Menekşe o sesi ve çalışma biçimini bilgisayarına getirir: tek sesli bir synthesizer, ıslık gibi ötmeye kadar açılan rezonanslı bir filtre, accent'ler, kayan notalar ve adım adım yazılan bas hatları. Üstüne 38 distorsiyon modeli, beş efekt ve yüzlerce hazır ses ekler.

Acid house'tan psytrance'e, hypnotic ve dub techno'dan ambient'e kadar; bas hattı, lead, pad, stab ya da efekt yapmak için kullanabilirsin.

## Neler var?

- **Üç çalma biçimi.** **EXT:** DAW'da yazdığın MIDI hattını çalar. **SEQ:** içindeki 48 pattern'lik, 64 adıma kadar sequencer. **ARP:** bastığın akordan hat çıkarır.
- **Sesi, hattını bozmadan değiştirirsin.** SYNTHESIS listesinden preset seçerken çalma modun ve kendi MIDI hattın olduğu gibi kalır.
- **208 sahne, 208 ses.** Tarza (Acid Techno, Hypnotic Techno, Psytrance, Goa, Dub Techno, Electro…) ve amaca (Line, Bass, Lead, Pad, Stab, FX, Arp) göre süzülür; aranır, favorilere eklenir.
- **Derin ses ayarları.** Testere ve kare dalga, diode ladder filtre, üst üste binen accent'ler, slide, vibrato; kapağın altında servis trim'leri.
- **Distorsiyon ve efektler.** 38 model; reverb, EQ, delay, chorus, limiter. Efektlerin sırasını sürükleyerek değiştirirsin.
- **Fikir üretmek için.** Kurallarını senin belirlediğin randomizer, çalarken basılı tutulan Live Override düğmeleri.
- **DAW ile iyi geçinir.** Pattern'i MIDI olarak sürükleyip bırakma, `.mid` içe alma, MIDI Learn, otomasyon, tempo ve konum takibi.
- **Üç tema:** Violet, Lilac, Night. Pencere boyutu serbest.

| Preset listesi | Sadece sentezleyici (EXT) |
|---|---|
| ![Etiketlerle süzülen preset listesi](docs/ui_browser.jpg) | ![EXT modunda kısalan panel](docs/ui_external.jpg) |

| Arpeggiator | Night teması |
|---|---|
| ![Arpeggiator görünümü](docs/ui_arp.jpg) | ![Night teması](docs/ui_theme_night.jpg) |

## İndir ve kur

**[Son sürümü indir](https://github.com/vahaponur/Menekse/releases/latest)** ve sistemine uyan dosyayı seç:

| Sistem | Dosya | İçinde |
|---|---|---|
| macOS 11 veya üstü, Apple Silicon ve Intel | `Menekse-<sürüm>-macOS-universal.zip` | VST3, Audio Unit, uygulama |
| Windows 10 veya üstü, 64 bit | `Menekse-<sürüm>-Windows-x64.zip` | VST3, uygulama |
| Linux x86-64, glibc 2.35 veya üstü | `Menekse-<sürüm>-Linux-x64.tar.gz` | VST3, uygulama |

Arşivi aç, plugin'i kendi klasörüne kopyala, DAW'ında plugin'leri yeniden tarat:

| | VST3 | Audio Unit |
|---|---|---|
| macOS | `~/Library/Audio/Plug-Ins/VST3/` | `~/Library/Audio/Plug-Ins/Components/` |
| Windows | `C:\Program Files\Common Files\VST3\` | |
| Linux | `~/.vst3/` | |

Listede enstrüman olarak **Menekse** adıyla, **Vahap Labs** altında görünür.

> **İlk açılış uyarısı.** Dosyalar Apple ya da Microsoft sertifikasıyla imzalı değildir; imzalamak için ücretli üyelik gerekir. Bu yüzden macOS ve Windows uyarır. macOS'ta kopyaladıktan sonra Terminal'de şunu çalıştır:
>
> ```bash
> xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Menekse.vst3
> ```
>
> Audio Unit ve uygulama için gereken satırlar, Windows ve Linux adımları [rehberin kurulum bölümünde](docs/REHBER.md#kurulum) ve her indirmenin içindeki `INSTALL.txt`'de.

**Olmayanlar:** kurulum programı, AAX (Pro Tools), VST2, CLAP, LV2; ARM Windows ve ARM Linux.

### Dosya gerçekten buradan mı?

Bütün indirmeler bu depodaki koddan, [GitHub Actions](https://github.com/vahaponur/Menekse/actions/workflows/build.yml) üzerinde herkesin görebileceği şekilde derlenir, test edilir ve paketlenir. Her arşivdeki `BUILD-INFO.txt` hangi koddan çıktığını yazar. [GitHub CLI](https://cli.github.com) ile kendin doğrulayabilirsin:

```bash
gh attestation verify <indirdiğin-dosya> --repo vahaponur/Menekse
```

## Beş dakikada kullanım

**Hemen dinlemek için:** Menekşe'yi bir MIDI kanalına ekle → **SCENE** ekranına tıkla, bir isim seç → play'e bas → **CUT OFF**, **RESONANCE** ve **ENVMOD** ile oyna.

**Kendi hattınla çalmak için:** **PLAY MODE**'u **EXT**'e al → hattını DAW'da yaz → sesleri **SYNTHESIS** listesinden dene. Üst üste binen notalar kayar (slide), velocity 100 ve üstü accent olur.

İki listenin farkı:

| | Ses | Çalma modu | Pattern'ler |
|---|---|---|---|
| **SCENE** | değişir | sahneninki gelir | sahneninkiler gelir |
| **SYNTHESIS** | değişir | **kalır** | **kalır** |

Knoblarda: sürükle = değiştir, Shift ile sürükle = ince ayar, çift tık = presetteki değer, sağ tık = değeri yaz ya da MIDI kontrolcüsü ata.

Sequencer, arpeggiator, randomizer, efektler, ayarlar ve sorun giderme: **[kullanım rehberi](docs/REHBER.md)**.

## Ne kadar denendi?

Açık olmak gerekirse:

| | Durum |
|---|---|
| Ses motoru, sequencer, presetler, arayüz | her değişiklikte üç sistemde de otomatik test edilir |
| VST3 ve Audio Unit biçimi | pluginval (en sıkı seviye) ve Apple `auval` geçmeden sürüm hazırlanmaz |
| 2. sürümle yapılmış projeler | 173 kayıt karşılaştırıldı, aynı sesi veriyor |
| Gerçek DAW'lar (Live, Logic, Cubase, FL Studio…) | **bu sürüm tek tek denenmedi** |
| Windows ve Linux | **yalnızca GitHub'ın derleme makinelerinde çalıştırıldı, gerçek bir bilgisayarda denenmedi** |
| Gerçek bir TB-303 ile benzerlik | **yan yana dinlenerek karşılaştırılmadı**; süreler yayımlanmış ölçümlere göre ayarlandı |

Denediğin DAW'ı ve sonucu [Issues](https://github.com/vahaponur/Menekse/issues) sayfasına yazarsan bu tabloyu doldurabiliriz. Hata bildirirken işletim sistemini, DAW'ı ve Menekşe sürümünü (dişli menüsünün en altında) ekle.

---

## Kaynaktan derleme

Gerekenler: CMake 3.22+, bir C++20 derleyicisi, macOS'ta Xcode Command Line Tools. JUCE 8.0.15 depoya dahil değildir; `libs/JUCE` içinde yoksa CMake onu GitHub'dan indirir.

```bash
cmake -B build -G Ninja -DCMAKE_BUILD_TYPE=Release
```

```bash
cmake --build build
```

macOS'ta derleme bitince plugin'ler kendi plug-in klasörüne kopyalanır; istemiyorsan ilk komuta `-DMENEKSE_INSTALL=OFF` ekle. Yalnızca plugin'i derlemek için `-DMENEKSE_TESTS=OFF`. Windows'ta `-A x64 -T ClangCL`, Linux'ta clang kullanılır; paket listesi [build.yml](.github/workflows/build.yml) içinde.

### Testler

```bash
tools/run-tests.sh /tmp/menekse-test /tmp/menekse-v2
```

İkinci klasöre ilk çalıştırmada 2. sürümün ses kayıtları yazılır (128 MB).

| Test | Baktığı şey |
|---|---|
| `MenekseFeatureTest` | ses motoru süreleri, sequencer, arp, randomizer, efektler, distorsiyon, MIDI Learn, preset dosyaları, SCENE / SYNTHESIS kapsamı |
| `MenekseCompatTest` | 2. sürümün projeleri ve presetleri aynı sesi veriyor mu, parametre kimlikleri |
| `MenekseUiTest` | panelde tıklama, sürükleme ve bırakma |
| `MenekseAudioTest`, `MenekseTest` | bütün sahnelerin sesi, host senkronu, kayıt, ekran görüntüleri |
| `MenekseHostTest` (macOS) | VST3 ve Audio Unit bir host içinde: MIDI hattı çalarken listelere tıklama |

### Kaynak yapısı

```
Source/
  PluginProcessor.*            MIDI, modlar, pattern bankası, kayıt, 2. sürümden geçiş
  PluginEditor.*               ana pencere
  Presets.* PresetData.h       sahneler (düz metin)
  UnitPresets.h PresetStore.*  birim presetleri, kullanıcı dosyaları, etiketler
  DSP/                         Params, AcidVoice, Pattern, Sequencer, Distortion, Effects
  UI/                          Theme, KnobRenderer, Widgets, PatternView, SeqPanel, FxPanel, Browser, Hood, ParamMenu, KeyStrip
Test/                          testler; Test/v2 = karşılaştırma için 2. sürümün ses motoru
tools/                         test, paketleme ve sürüm script'leri
```

Yeni sahne eklerken: `PresetData.h` listesinin **sonuna** ekle, çünkü DAW'lar sahneleri sıra numarasıyla hatırlar. VST3'ün DAW'a bildirdiği program listesi bu yüzden ilk 173 sahnede sabittir; yeniler Menekşe'nin kendi listesindedir.

### Yeni sürüm çıkarmak

1. `CMakeLists.txt` içindeki sürüm numarasını yükselt ve `CHANGELOG.md`'ye aynı başlıkla bir bölüm yaz.
2. Aynı numarayla bir etiket gönder (`v3.0.1`).
3. GitHub Actions bütün platformlarda derler, test eder ve **taslak** bir sürüm hazırlar. Yayımlamak için taslağı elle onaylamak gerekir.

## Lisans

Copyright (C) 2026-2027 Vahap Labs

Menekşe özgür yazılımdır: [GNU Affero General Public License v3.0](LICENSE) (yalnızca 3. sürüm) koşullarıyla kullanabilir, değiştirebilir ve dağıtabilirsin. Hiçbir garanti verilmez. Menekşe ile yaptığın müzik sana aittir; lisans ona karışmaz.

[JUCE](https://juce.com) ile yapılmıştır ve JUCE burada AGPLv3 altında kullanılır. Kullanılan diğer kütüphanelerin lisansları her indirmenin `licenses` klasöründedir.

Menekşe bağımsız bir projedir. Panel düzeni ve işlevlerde D16 Phoscyon 2'nin kılavuzu referans alındı; kod, çizimler ve presetler bu projeye aittir. Roland, TB-303, D16 ve Phoscyon sahiplerinin markalarıdır; Menekşe'nin onlarla bir bağı yoktur ve onlar tarafından onaylanmamıştır. VST, Steinberg Media Technologies GmbH'nin markasıdır.

---

## In English

**Menekşe** ("violet") is a TB-303 style acid bassline synthesizer: VST3, Audio Unit and standalone, for macOS, Windows and Linux. Free and open source (AGPLv3).

- Three play modes: **EXT** plays the MIDI line from your DAW, **SEQ** is a built-in sequencer with 48 patterns of up to 64 steps, **ARP** turns held chords into lines.
- 208 scenes and 208 sounds, filtered by style and purpose. The **SYNTHESIS** list changes only the sound: your play mode and your own MIDI line stay. The **SCENE** list loads everything, patterns included.
- 38 distortion models, reverb, EQ, delay, chorus and limiter in any order, a randomizer, MIDI Learn, MIDI import and export.

**Install:** [download the latest release](https://github.com/vahaponur/Menekse/releases/latest), unpack it and follow `INSTALL.txt` (Turkish and English). In short, copy the plug-in to

- macOS: `~/Library/Audio/Plug-Ins/VST3/` or `~/Library/Audio/Plug-Ins/Components/` (Audio Unit), then run `xattr -dr com.apple.quarantine <the copied file>` in Terminal, because the files are not notarized by Apple
- Windows: `C:\Program Files\Common Files\VST3\`
- Linux: `~/.vst3/`

and rescan. It is listed as the instrument **Menekse** by **Vahap Labs**.

**Quick start:** load it on a MIDI track, click the SCENE display, pick a name and press play. To play your own line, turn PLAY MODE to EXT and choose sounds from the SYNTHESIS list. Overlapping notes slide; notes with a velocity of 100 or more are accented.

**Not verified:** this version has not been tried by hand in real DAWs, the Windows and Linux versions have only run on GitHub's build machines, and the sound has not been compared side by side with a real TB-303. Please report what you find under [Issues](https://github.com/vahaponur/Menekse/issues). The full guide is in Turkish: [docs/REHBER.md](docs/REHBER.md).
