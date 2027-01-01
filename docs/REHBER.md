# Menekşe rehberi

Bu rehber Menekşe'yi ilk kez açan biri için yazıldı. Baştan sona okuyabilir ya da ihtiyacın olan bölüme atlayabilirsin.

- [Kurulum](#kurulum)
- [İlk beş dakika](#ilk-beş-dakika)
- [Panelde gezinmek](#panelde-gezinmek)
- [PLAY MODE: notalar nereden geliyor?](#play-mode-notalar-nereden-geliyor)
- [Presetler: SCENE mi, SYNTHESIS mi?](#presetler-scene-mi-synthesis-mi)
- [Sesi kurmak](#sesi-kurmak)
- [Sequencer](#sequencer)
- [Arpeggiator](#arpeggiator)
- [Distorsiyon ve efektler](#distorsiyon-ve-efektler)
- [MIDI, kalite ve diğer ayarlar](#midi-kalite-ve-diğer-ayarlar)
- [Kendi dosyaların](#kendi-dosyaların)
- [Sorun giderme](#sorun-giderme)
- [Neler doğrulandı, neler doğrulanmadı](#neler-doğrulandı-neler-doğrulanmadı)

---

## Kurulum

[Son sürümü indir](https://github.com/vahaponur/Menekse/releases/latest), arşivi aç ve kendi sistemine ait adımları izle. Bir kurulum programı yok; dosyaları doğru klasöre kopyalaman yeterli.

### macOS (11 veya üstü, Apple Silicon ve Intel)

1. Finder'da **Git → Klasöre Git** ile aşağıdaki klasörü aç ve ihtiyacın olan dosyayı içine kopyala:

   | Dosya | Nereye | Kim için |
   |---|---|---|
   | `Menekse.vst3` | `~/Library/Audio/Plug-Ins/VST3/` | Ableton Live, Cubase, Bitwig, FL Studio, Reaper… |
   | `Menekse.component` | `~/Library/Audio/Plug-Ins/Components/` | Logic Pro, GarageBand, Live… |
   | `Menekse.app` | Uygulamalar | DAW olmadan, tek başına |

2. Menekşe Apple'a onaylatılmış (notarized) değildir, bu yüzden macOS indirilen dosyayı engeller. Terminal'de yalnızca kopyaladığın dosyaların satırını çalıştır:

   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/Menekse.vst3
   ```

   ```bash
   xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/Components/Menekse.component
   ```

   ```bash
   xattr -dr com.apple.quarantine /Applications/Menekse.app
   ```

   Bu komut dosyanın üzerindeki "internetten indirildi" işaretini kaldırır. Çalıştırmadan önce dosyanın gerçekten bu projeden çıktığını [doğrulayabilirsin](../README.md#dosya-gerçekten-buradan-mı).

3. DAW'ında plugin'leri yeniden tarat. Live'da: **Settings → Plug-Ins → Rescan**.

### Windows (10 veya üstü, 64 bit)

1. `Menekse.vst3` **klasörünün tamamını** `C:\Program Files\Common Files\VST3\` içine kopyala.
2. `Menekse.exe` tek başına çalışan sürümdür; istediğin klasörden açabilirsin. SmartScreen uyarı verirse **Ek bilgi → Yine de çalıştır**.
3. DAW'ında plugin'leri yeniden tarat.

### Linux (x86-64, glibc 2.35 veya üstü; örneğin Ubuntu 22.04 ve sonrası)

1. `Menekse.vst3` **klasörünün tamamını** `~/.vst3/` içine kopyala.
2. `Menekse` dosyası tek başına çalışan sürümdür.
3. DAW'ında plugin'leri yeniden tarat.

Açılmazsa eksik bir sistem kütüphanesi olabilir; Ubuntu ve Debian için kurma komutu paketteki `INSTALL.txt` dosyasında.

### Listede nasıl görünür?

Enstrüman (instrument / synth) olarak, **Menekse** adıyla (ş'siz), üretici **Vahap Labs** altında.

### Kaldırmak

Kopyaladığın dosyaları sil. Kendi presetlerini de silmek istersen [Kendi dosyaların](#kendi-dosyaların) bölümündeki klasörü kaldır.

---

## İlk beş dakika

**Hemen bir şey duymak istiyorsan**

1. Menekşe'yi bir MIDI kanalına ekle.
2. Sol üstteki **SCENE** ekranına tıkla, listeden bir isim seç. Seçtiğin anda yüklenir.
3. DAW'ında play'e bas ya da sağ alttaki kırmızı **START/STOP** düğmesine dokun. Sahnenin kendi hattı çalar.
4. **CUT OFF**, **RESONANCE** ve **ENVMOD** knoblarını çevir. Acid sesi bu üçünün arasında oluşur.

**Kendi MIDI hattını çalacaksan**

1. Soldaki büyük **PLAY MODE** knobunu **EXT**'e al. Sequencer katlanır, pencere kısalır.
2. DAW'ında hattını yaz ve çal.
3. Ses değiştirmek için **SYNTHESIS** listesini kullan, SCENE'i değil. SYNTHESIS yalnızca sesi değiştirir; EXT'te kalırsın ve hattın çalmaya devam eder.

Yeni eklenen her Menekşe SEQ modunda açılır. Hep EXT'te açılsın istersen EXT'e al, sonra dişli menüsünden **Default state → Save current** seç.

---

## Panelde gezinmek

![Menekşe, sequencer görünümü](ui_sequencer.jpg)

| Hareket | Ne yapar |
|---|---|
| Knobu yukarı / aşağı sürükle | değeri değiştirir |
| Cmd, Ctrl ya da Shift ile sürükle | ince ayar |
| Fare tekerleği | knobun ya da ekranın üstündeyken değiştirir |
| Çift tık | değeri yüklü presettekine döndürür |
| Sağ tık | değeri yazarak gir, MIDI kontrolcüsü ata |
| Ekrana (LCD) tıkla | o bölümün preset listesini açar |
| Ekrana sağ tıkla | Init, Reload, Save |
| Pencerenin sağ alt köşesi | boyut |

Paneldeki bölümler, yukarıdan aşağıya:

- **Üst şerit:** dişli menüsü, SCENE ve SYNTHESIS ekranları, **OPEN** ile açılan kalibrasyon kapağı.
- **Ses satırı:** dalga biçimi ve 13 ses knobu.
- **Orta satır:** PLAY MODE, distorsiyon, beş efektin sekmeleri, ana ses ve çıkış göstergesi.
- **Alt bölüm (SEQ ve ARP'ta):** pattern ekranı ve pattern düğmeleri.
- **KEYS:** panelin altına çalınabilir bir klavye şeridi açar.

---

## PLAY MODE: notalar nereden geliyor?

| Mod | Notaları kim çalar | Ne zaman |
|---|---|---|
| **EXT** | DAW'daki MIDI hattın ya da klavyen | kendi hattını yazarken |
| **SEQ** | Menekşe'nin içindeki sequencer | 303 gibi adım adım pattern kurarken |
| **ARP** | basılı tuttuğun akorun notaları, arpej pattern'ine göre | akordan hat çıkarırken |

**EXT'te 303 ifadesi nasıl yazılır?**

- **Slide:** iki notayı üst üste bindir. İkinci nota vurulmaz, birinciden kayar.
- **Accent:** notayı sert çal. Velocity 100 ve üstü accent sayılır; eşik dişli → **MIDI → Accent velocity threshold** ile değişir.
- **Vibrato:** modülasyon tekerleği.
- **Pitch bend:** varsayılan 2 yarım ton, 0–12 arası ayarlanır.

![EXT modu](ui_external.jpg)

---

## Presetler: SCENE mi, SYNTHESIS mi?

İki ana liste var ve farkları önemli:

| | Ses | PLAY MODE | Pattern'ler | Randomizer ayarı | VOLUME |
|---|---|---|---|---|---|
| **SCENE** | değişir | sahneninki gelir | 48 + 48 pattern gelir | değişir | kalır |
| **SYNTHESIS** | değişir | kalır | kalır | kalır | kalır |
| Efekt ve kalibrasyon listeleri | yalnızca o birim | kalır | kalır | kalır | kalır |

"Ses" derken: knoblar, kalibrasyon, distorsiyon ve bütün efektler.

Her sahnenin sesi SYNTHESIS listesinde aynı adla durur. Yani bir sahnenin sesini beğendiysen ama kendi hattını çalıyorsan, aynı ismi SYNTHESIS'te seç.

![Preset listesi](ui_browser.jpg)

**Listeyi kullanmak**

- Tıkladığın preset hemen yüklenir; **yukarı / aşağı ok** tuşlarıyla da gezebilirsin.
- **OK** (ya da Enter, ya da çift tık) seçimi tutar. **CANCEL** (ya da Esc) listeyi açmadan önceki hale döner.
- Soldaki etiketler süzer: **Style** (Acid Techno, Hypnotic Techno, Psytrance, Dub Techno…), **For** (Line, Bass, Lead, Pad, Stab, FX, Arp), Wave, Tone, Mode, Tempo. Grubun köşesindeki **Any / All** düğmesi, seçtiğin etiketlerden birinin mi yoksa hepsinin mi arandığını belirler.
- Alttaki kutu isim, etiket ve yazar içinde arar.
- **Kalp** favoriye ekler ve her projede görünür. **İğne** yalnızca bu projede işaretler.
- Sağ tık: yeniden adlandır, sil, preset klasörünü göster. Silinen dosya çöp kutusuna gider; fabrika presetleri silinmez.
- Seçtiklerini listeden dışarı, bir klasöre sürükleyerek paylaşabilirsin. Sana gelen `.menekse` ya da `.mnk` dosyasını listenin üstüne bırak.

**Kaydetmek:** SCENE altındaki **SAVE** her şeyi, SYNTHESIS altındaki **SAVE** yalnızca sesi kaydeder. Pattern'lerin ve her efektin de kendi SAVE düğmesi var.

---

## Sesi kurmak

| Knob | Ne yapar |
|---|---|
| **WAVE** | testere ya da kare dalga |
| **TUNING** | akort, ±12 yarım ton. **EXT. MODE** ışığı yanınca yerine **TRANS.** (yarım ton) ve **FINE TUNE** (cent) gelir |
| **CUT OFF** | filtrenin açıklığı |
| **RESONANCE** | filtrenin ötmesi |
| **ENVMOD** | her notada filtrenin ne kadar açıldığı |
| **DECAY** | filtrenin ne kadar sürede kapandığı |
| **ACCENT** | accent'li notaların ne kadar öne çıktığı |
| **SLIDE TIME** | kayma süresi |
| **SWEEP AMT.** | art arda gelen accent'lerde filtrenin birikerek açılması |
| **ENV. ATTACK** | filtre zarfının açılış hızı |
| **ACC. DECAY** | accent'li notaların kendi decay süresi |
| **ACC. VOL.** | accent'in ses yüksekliğine etkisi |
| **VIB. SPEED / DEPTH** | vibrato hızı ve miktarı |

Knobların üstündeki renkli ışıklar iki knobu birbirine bağlar: kırmızı ışık **RESONANCE** ile **SWEEP AMT.**, mavi ışık **ACCENT** ile **ACC. VOL.** çiftini. Bağlıyken soluk görünen knobu öteki sürer; bu, orijinal devredeki davranıştır. Işığa tıklayıp bağı çözersen ikisini ayrı ayarlarsın.

**Kalibrasyon kapağı.** Sağ üstteki **OPEN**'a tıkla. Altında gerçek bir makinenin servis ayarları gibi trim'ler var: CUTOFF, VCO HP, ACCENV, ACCAMP, SWEEP, V/OCT, SQR PW, VCA NOISE, DRIFT ve VCA CLICKS. Bunlarla makinenin "karakterini" değiştirirsin: daha temiz, daha eski, daha kararsız. 15 hazır kalibrasyon presetiyle başlayabilirsin.

---

## Sequencer

**Izgara**

- Bir hücreye tıkla: nota konur. Aynı notaya tekrar tıkla ya da sağ tıkla: silinir. Sürükleyerek birden çok adımı boyayabilirsin.
- Üstteki **OCT** satırları notayı oktav oktav taşır (−1, +1, +2, +3).
- Alttaki satırlar adımın özellikleri: **SLIDE**, **ACCENT**, **VIBRATO**, **TIE** (önceki notayı uzatır). Boş bırakılan adım sus'tur.
- Notanın üstünde fare tekerleği: yarım ton yukarı / aşağı.
- 16 adımdan uzun pattern'lerde alttaki çubuk kaydırır; çift tık hepsini birden gösterir.
- Oklar geri al / yinele.

**EDIT sayfası**

| Ayar | Anlamı |
|---|---|
| **LENGTH** | 1–64 adım; sayıya tıklayınca hazır uzunluklar |
| **SHUFFLE** | swing |
| **STEP LEN.** | notaların uzunluğu |
| **SCALE** | adımın nota değeri: Full, Dot ya da Triplet |
| **KEY** | çalınan her şeyi yarım ton kaydırır (pattern'i değiştirmez) |
| **SHIFT** | pattern'i sağa / sola döndürür |
| **TRANSPOSE** | pattern'deki notaları kaydırır |
| **LIVE OVERRIDE** | çalarken basılı tut: SET o özelliği her adıma ekler, CLR kaldırır. Bırakınca pattern eski halindedir |

**Pattern düğmeleri**

- 48 pattern var: dört banka (A–D), her birinde 12 düğme.
- **LIVE:** çalarken başka bir düğmeye basınca geçiş, o anki pattern bitince olur.
- **HOST NOTE:** pattern'leri MIDI notasıyla başlatırsın. Varsayılan ilk tuş MIDI nota 12'dir (Live'da C‑1, Logic'te C0); dişliden değişir. **FOLLOW** açıkken ekran çalan pattern'i gösterir.
- **COPY / PASTE / CLEAR** seçili pattern üzerinde çalışır.
- DAW çalarken sequencer de çalar ve tempo DAW'dan gelir. DAW dururken tempoyu BPM ekranından ayarlar, START/STOP ile çalarsın.

**RANDOM sayfası.** Sol sütunda hangi notaların, oktavların ve özelliklerin kullanılacağını işaretle; knoblarla yoğunluğu ayarla; **DRAW** her basışta yeni bir pattern çizer. Beğenmezsen geri al. 26 hazır şablon var.

![Randomizer](ui_random.jpg)

**MIDI olarak almak ve vermek.** **EXPORT**'a bas, **Drag MIDI file** kutusunu DAW'daki bir kanala sürükle. Tersine, bir `.mid` dosyasını ızgaraya ya da bir pattern düğmesine bırakırsan içe alınır.

---

## Arpeggiator

- Bir akor bas; pattern'deki 1–10 numaraları akorun notalarını kalından inceye çalar.
- Basılı olmayan bir numara gelirse 1. nota çalınır. Pattern bölümündeki dişliden **Continues an octave higher** seçersen akor bir oktav üstten devam eder.
- **LATCH:** tuşları bıraksan da akor sürer. **CLR CHORD:** akoru siler.
- Slide, accent ve vibrato satırları sequencer'daki gibi çalışır.

![Arpeggiator](ui_arp.jpg)

---

## Distorsiyon ve efektler

**DISTORTION.** Model ekranına tıkla: iki ailede 38 model var. *Acid Drive* 303'ün arkasına takılan diode, overdrive ve rodent tipi pedalların farklı filtrelenmiş 19 hali; *Pedals* daha geniş bir yelpaze (tüp, teyp, fuzz, wavefolder, bit crush…).

- **DYNAMICS:** distorsiyondan önceki ya da sonraki kompresör; yerini **ORDER** (PRE / POST) belirler.
- **DRIVE** miktar, **COLOR** ton, **MIX** temiz sesle karışım.

**Efektler.** Sekmedeki ışık efekti açar / kapatır. Sekmeyi yana sürükleyince sırası değişir. **MORE** bütün ayarları gösterir.

| Efekt | Kısaca |
|---|---|
| **Reverb** | erken yansımalar ve kuyruk için ayrı size, brightness, diffusion |
| **EQ** | 4 bant, bant başına genişlik, shelf seçeneği |
| **Delay** | sol ve sağ için ayrı nota değeri, LP / BP / HP filtre |
| **Chorus** | hi-pass'li, stereo genişliği ayarlı |
| **Limiter** | knee, ratio, soft clip, gain reduction göstergesi |

**BYPASS FX** beş efekti birden atlar; kuru sesle karşılaştırmak için kullanışlıdır.

![Reverb'ün bütün ayarları](ui_fx_reverb.jpg)

---

## MIDI, kalite ve diğer ayarlar

Hepsi sol üstteki dişlide:

- **MIDI Learn:** bir kontrole sağ tıkla → **Learn** → kontrolcünü oynat → **OK**. Atamaları **MIDI → Save CC map** ile dosyaya alabilirsin.
- **MIDI → Enable MIDI out:** sequencer'ın notalarını dışarı gönderir; başka bir enstrümanı sürebilirsin. DAW'ının plugin'den MIDI almayı desteklemesi gerekir.
- **GUI:** tema (Violet, Lilac, Night), boyut (%60–%175 ya da ekrana sığdır), sequencer görünümü (Piano roll ya da Keyboard).
- **Quality:** Draft, Normal, High, Ultra. Canlı çalma ve bounce için ayrı seçilir; varsayılan canlıda Normal, bounce'ta High. CPU dar gelirse yalnızca Real-time'ı düşür.
- **Default state:** yeni eklenen Menekşe'nin nasıl açılacağı.

| Lilac | Night |
|---|---|
| ![Lilac teması](ui_theme_lilac.jpg) | ![Night teması](ui_theme_night.jpg) |

---

## Kendi dosyaların

Presetlerin, favorilerin ve ayarların şurada durur:

| Sistem | Klasör |
|---|---|
| macOS | `~/Library/Application Support/Vahap Labs/Menekse/` |
| Windows | `%APPDATA%\Vahap Labs\Menekse\` |
| Linux | `~/.config/Vahap Labs/Menekse/` |

Sahneler `.menekse`, diğer presetler ve pattern'ler `.mnk`, kontrolcü atamaları `.mnkcc` uzantılıdır. Yedeklemek için klasörü kopyalaman yeterli. Menekşe internete bağlanmaz ve hiçbir veri göndermez.

---

## Sorun giderme

| Belirti | Bak |
|---|---|
| DAW'da görünmüyor | Dosya doğru klasörde mi? macOS'ta `xattr` satırını çalıştırdın mı? Plugin'leri yeniden tarat; gerekirse DAW'ı kapatıp aç. Listede **Menekse** diye ara. |
| macOS "zarar görmüş" ya da "doğrulanamadı" diyor | İmza eksikliğinden; [kurulumdaki](#macos-11-veya-üstü-apple-silicon-ve-intel) `xattr` satırı bunu çözer. |
| Logic'te ya da GarageBand'de yok | `Menekse.component` dosyasını kopyaladığından emin ol; bu programlar VST3 açmaz. |
| Kendi hattımın yanında başka bir hat çalıyor | PLAY MODE SEQ'te kalmış. EXT'e al. |
| Ses değiştirince hattım değişti | SCENE listesini kullandın. Yalnızca ses için SYNTHESIS'i kullan. |
| EXT'te ses yok | Kanal MIDI alıyor mu, VOLUME açık mı? |
| ARP'ta ses yok | Akor basılı olmalı ya da LATCH açık olmalı. |
| CPU yüksek | Dişli → **Quality → Real-time → Draft** (varsayılan Normal). |
| Yeni sahneler DAW'ın kendi program listesinde yok | VST3'te o liste ilk 173 sahnede sabit; yenileri Menekşe'nin kendi SCENE listesinde. |

Çözülmediyse [Issues](https://github.com/vahaponur/Menekse/issues) sayfasına yaz: işletim sistemi, DAW ve sürümü, Menekşe sürümü (dişli menüsünün en altında) ve ne yaptığında olduğu.

---

## Neler doğrulandı, neler doğrulanmadı

**Otomatik testlerle doğrulanan**

- macOS'ta VST3 ve Audio Unit bir test programında açılıyor; MIDI hattı çalarken listeler tıklanıyor: SYNTHESIS değişiminde EXT ve hat korunuyor, SCENE mod ve pattern getiriyor, CANCEL geri alıyor, proje kaydı aynı geri geliyor.
- 208 sahnenin hepsi ses veriyor, taşma ve bozuk değer yok; 2. sürümle kaydedilmiş projeler aynı sesle açılıyor.
- Paketlenen dosyalar pluginval'in en sıkı seviyesinden, macOS'ta ayrıca Apple'ın `auval` aracından geçmeden yayımlanmaz.

**Doğrulanmayan**

- **Gerçek DAW'lar:** bu sürüm Live, Logic, Cubase, FL Studio gibi programlarda tek tek denenmedi.
- **Windows ve Linux:** yalnızca GitHub'ın derleme makinelerinde derlenip test edilir; gerçek bir bilgisayarda elle denenmedi. Yazı tipleri sistemden geldiği için görünüm macOS'takinden biraz farklı olabilir.
- **Ses karakteri:** sahnelerin seviyeleri ve motorun süreleri ölçümle ayarlandı. Gerçek bir TB-303 ile yan yana dinlenerek karşılaştırılmadı.
- **CPU kullanımı** farklı bilgisayarlarda ölçülmedi.
