#pragma once
// Factory scenes, in a small text format parsed by Presets.cpp.
//
//   @Name|Style|Type|mode|bpm        mode = ext / seq / arp
//   key=value key=value ...          sound: only what differs from the defaults (see the alias table in Presets.cpp)
//   > [sc=1/16 sh=0.3 g=0.5 ;] steps sequencer pattern   C2 = note, a = accent, s = slide, v = vibrato, - = rest, ~ = tie
//   ~ [options ;] steps              arpeggiator pattern  1..8 = chord note, + / - = octave, a s v flags, - = rest
//
// Setting any reverb / delay / chorus / eq value switches that effect on. model= picks a PEDALS distortion, acid= one of ACID DRIVE.

static const char* const presetText[] = {

// ------------------------------------------------------------------------------------------------ INIT
R"(
@Init|Init|Line|seq|132
> C2a C2 C2 C3s C2 C2a D#2 C2 C2 C2a C3s A#2 C2 C2a G2s D#2
~ 1a 2 3s 4 3 2 1+ 2a 3 4s 1+ 4 3a 2 1 3s
)",

// ------------------------------------------------------------------------------------------------ CLASSIC ACID
R"(
@Chicago Box|Classic Acid|Line|seq|122
cut=.36 res=.74 env=.55 dec=.3 acc=.7 drive=.2
> C2 C2 C3s C2a - C2 D#2s C2 C2a - C3 A#2s C2 - G2a C2

@Warehouse Dawn|Classic Acid|Line|seq|120
cut=.3 res=.8 env=.6 dec=.45 acc=.65 model=Tube_Warm drive=.3 rmix=.12
> A1a A1 A2s A1 C2 A1a - A1 G2s A1 A1a E2 - A1 D2s C2

@Jack The Box|Classic Acid|Line|seq|124
wave=sq cut=.4 res=.68 env=.5 dec=.25 acc=.75
> F1 F2a F1 - F1 G#1s F1 F2a - F1 C2 F1a D#2s F1 - F2

@Rubber Soul|Classic Acid|Line|seq|121
cut=.33 res=.72 env=.48 dec=.5 sld=.7 model=Tape_Sat drive=.3
> D2a ~ D2 F2s D2 - A2a D2 C3s D2 - D2a G2 F2s D2 -

@Violet Smile|Classic Acid|Line|seq|125
cut=.42 res=.82 env=.62 dec=.28 acc=.8 drive=.3 dl=1/8D dr=1/8D dfb=.3 dwet=.15
> E2a E2 E3s E2 G2 E2a B2s A2 E2 E2a D3s E2 G2a E2 B1s D2

@Basement 87|Classic Acid|Line|seq|123
wave=sq cut=.34 res=.76 env=.58 dec=.38 model=Diode_Crunch drive=.35
> G1a G1 G2 G1 A#1s G1 G1a D2 G1 F2as G1 G1 D#2 G1a C2s A#1

@Squelch School|Classic Acid|Line|seq|126
cut=.28 res=.88 env=.72 dec=.42 acc=.78
> A1a A2s A1 C2 A1a D2s E2 A1 G2as A1 A1 F2 A1a ~ D2s C2

@Lazy Slide|Classic Acid|Line|seq|118
cut=.37 res=.7 env=.4 dec=.6 sld=.8 acc=.5 model=Tube_Warm
> A1 ~ C2s ~ D2s ~ E2 - A1a ~ G2s ~ E2s D2 C2s -

@Night Bus|Classic Acid|Line|seq|122
wave=sq cut=.31 res=.78 env=.55 dec=.33
> sh=.3 ; D2 - D2a D3s D2 - C3 D2a - D2 A2s G2 D2a - F2s D2

@Tweak Session|Classic Acid|Line|seq|127
cut=.45 res=.9 env=.45 dec=.2 acc=.85 adec=.1
> D3a D2 D2 D3a D2 F2 D3as C3 D2 D3a D2 A2s D2 C3a G2 D2

@Minor Ritual|Classic Acid|Line|seq|120
cut=.32 res=.8 env=.6 dec=.5 rmix=.15 dl=1/8 dr=1/8 dwet=.12
> G2a D2 G2s A#2 D2 C3a D2 G2 D2 D3as C3 A#2 D2 G2a A2s A#2

@Paper Tape|Classic Acid|Line|seq|119
cut=.35 res=.66 env=.5 dec=.3 model=Tape_Sat drive=.45 color=.45
> E1 E2 E1a E1 G1s E1 E2a B1 E1 D2s E1 E1a A1 E1 B1s D2
)",

// ------------------------------------------------------------------------------------------------ ACID HOUSE
R"(
@Violet Squelch|Acid House|Line|seq|124
cut=.34 res=.84 env=.68 dec=.42 acc=.75 drive=.35 dl=1/8D dr=1/8D dwet=.14
> C2a C2 C3s C2 D#2 C2a G2s F2 C2 C2a A#1 C2s C3a G2 D#2s F2

@Second Summer|Acid House|Line|seq|125
wave=sq cut=.38 res=.75 env=.55 dec=.35 cmix=.25
> A1 A2a A1 A1 C2s A1 E2a A1 A1 G2s A1 A2a - A1 D2s E2

@Piano Room Bass|Acid House|Bass|seq|123
cut=.3 res=.55 env=.4 dec=.3 acc=.5
> C2 - C2 C3 - C2 - A#1 C2 - C2 D#2 - C2 G1s A#1

@Lilac Bounce|Acid House|Line|seq|124
cut=.36 res=.78 env=.6 dec=.3
> sh=.4 ; F2a F2 - F3s F2 - D#2a F2 - F2 C3s F2 G#2a - A#2s F2

@Sunday Rave|Acid House|Line|seq|126
cut=.4 res=.8 env=.5 dec=.55 sld=.65 rmix=.2 rsize=.6 dl=1/4 dr=1/4 dwet=.12
> D2a ~ F2s D2 A2a D2 C3s A2 G2a D2 - D3s C3 A2 G2s F2

@Tube Station|Acid House|Line|seq|124
wave=sq model=Tube_Hot drive=.4 cut=.33 res=.7 env=.55 dec=.4
> G1a G1 G2s G1 - G1 F2s G1 G1a - G1 A#1s G1 D2 - G1

@Disco Acid|Acid House|Line|seq|122
cut=.44 res=.7 env=.45 dec=.22
> C2 C3 C2 C3a C2 C3 D#2 D#3a F2 F3 F2 F3a G2 G3s A#2 C3

@Hands In The Air|Acid House|Line|seq|128
cut=.37 res=.86 env=.7 dec=.5 acc=.8 model=Diode_Crunch drive=.4 dl=1/8D dr=1/8D dwet=.2 rmix=.15
> F1a F2s F1 G#1 C2s A#1 F1a ~ D#2 F1 F2as D#2 C2 G#1s A#1 F1

@Plum Acid|Acid House|Line|seq|124
cut=.34 res=.78 env=.6 dec=.6 sld=.7 model=Tape_Sat cmix=.2
> sh=.3 ; C2a ~ D#2s C2 F2a C2 G2s F2 D#2a C2 - C3s A#2 G2 F2s D#2

@Garage Door|Acid House|Bass|seq|126
wave=sq cut=.3 res=.62 env=.5 dec=.26 acc=.7
> E2 - E2a E2 - G2 E2 - E2a D2s E2 - B1 E2a - D2
)",

// ------------------------------------------------------------------------------------------------ ACID TECHNO
R"(
@Free Party|Acid Techno|Line|seq|140
cut=.33 res=.86 env=.7 dec=.4 acc=.85 model=Rodent drive=.55
> E1a E2s E1 E1 G1a E1 E2s D2 E1a E1 B1s A1 E1a G1s A1 B1

@Squat Rig|Acid Techno|Line|seq|142
wave=sq model=Orange_Dist drive=.6 cut=.3 res=.82 env=.66 dec=.45
> C2a C3s C2 C2a D#2 C2 C3as A#2 C2 C2a G2s F2 C2a D#2 C3s C2

@Up All Night|Acid Techno|Line|seq|145
model=Diode_Crunch drive=.65 cut=.36 res=.9 env=.75 dec=.38 acc=.9 dyn=.4 post=1
> C2a C2a C2 C3s C2 C2a C2 D#3s C2 C2a C2 G2s C2 C2a A#2s C3

@Tunnel Vision|Acid Techno|Line|seq|138
model=Muff_Wall drive=.5 cut=.28 res=.84 env=.7 dec=.5
> A1a ~ A1 A2as G2 A1 - A1a C2s D2 A1 A1 E2as D2 C2 A1

@Hammer And Tongs|Acid Techno|Line|seq|141
wave=sq model=Metal_Scoop drive=.6 cut=.32 res=.88 env=.7 dec=.35
> D2a D2 D3s D2 F2a D2 G2s D2 D2a C3s D2 A2 D2a F2s G2 A2

@Crusty Van|Acid Techno|Line|seq|139
model=Fuzz_Silicon drive=.5 cut=.3 res=.8 env=.65 dec=.42
> G1a G1 G2s G1 A#1a G1 F2s D#2 G1 G1a C2s D2 G1 G2a F2s D2

@Strobe Tunnel|Acid Techno|Line|seq|140
model=Transistor_Bite drive=.5 cut=.38 res=.92 env=.55 dec=.18 acc=.9 adec=.1
> A2a A1 A1 A2a A1 A1 C3as A2 A1 G2a A1 A1 E2s A1 G2a A1

@Three AM|Acid Techno|Line|seq|136
model=Rodent drive=.45 cut=.3 res=.86 env=.66 dec=.5
> F1a F1 F1s G1 G#1a F1 F1s C2 F1a F1 F1s D#1 F1a F1 G#1s G1

@Wet Cobra|Acid Techno|Line|seq|135
model=Transistor_Bite drive=.4 cut=.34 res=.8 env=.68 dec=.42 rmix=.2 dl=1/8D dr=1/8 dwet=.22
> D2a D2s F2 D2 - D2a A2s G2 D2 C2s D2 - F2a D2 C3s A#2

@Lilac Burn|Acid Techno|Line|seq|136
model=Diode_Crunch drive=.55 cut=.27 res=.9 env=.8 dec=.55 acc=.85
> G1a G2s G1 A#1 G1a C2s D2 G1 F2as G1 G1 D#2 G1a ~ C2s A#1

@Concrete Floor|Acid Techno|Bass|seq|138
wave=sq model=Blown_Speaker drive=.5 cut=.3 res=.78 env=.6 dec=.3
> F1a F1 F1 F2s F1 F1a D#2s F1 F1 F1a G#1 F1 C2as F1 F1 D#2s

@Rave Signal|Acid Techno|Lead|seq|142
model=Octave_Fuzz drive=.45 cut=.4 res=.85 env=.6 dec=.3
> E2a E3s E2 G2 E3a E2 B2s E2 D3a E2 E3s B2 G2a E2 A2s B2

@Acid Rain|Acid Techno|Line|seq|138
model=Rodent drive=.5 cut=.32 res=.88 env=.68 dec=.4 acc=.8
> C2a C2 C3s C2 D#2 C2a C2 G2s C2 C2a A#1s C2 C3a C2 D#2s C2 C2a C2 C3s C2 F2 C2a C2 G#2s G2 C2a D#2s C2 C3a A#2 G2s D#2

@Machine Elves|Acid Techno|Line|seq|137
wave=sq model=Wavefolder drive=.4 cut=.35 res=.8 env=.6 dec=.4
> B1a B1 B2s B1 D2 B1a F#2s E2 B1 B1a A2s B1 D2a B1 F#2s A2
)",

// ------------------------------------------------------------------------------------------------ HARD ACID
R"(
@Hard Mauve|Hard Acid|Line|seq|150
model=Metal_Scoop drive=.85 cut=.34 res=.92 env=.78 dec=.36 acc=.95 dyn=.6 post=1
> A1a A1a A1 A2s A1 A1a C2 A2s A1 A1a A1 E2s A1 A1a G2s A2

@Rotterdam Squeal|Hard Acid|Lead|seq|160
model=Blown_Speaker drive=.7 cut=.45 res=.95 env=.6 dec=.2
> A1a A2 A1a A2 A1a A2 C3as A2 A1a A2 A1a A2 G2a A2s E3 A2

@Industrial Estate|Hard Acid|Line|seq|150
wave=sq model=Rectifier drive=.6 cut=.3 res=.85 env=.7 dec=.4
> D1a D2s D1 D1a F1 D1 D2as C2 D1a D1 G#1s A1 D1a D1 D2s F2

@Meltdown|Hard Acid|Line|seq|155
model=Bit_Crush drive=.5 cut=.36 res=.88 env=.7 dec=.3
> F#1a F#2 F#1 F#1a A1s F#1 F#2a E2 F#1 C#2as F#1 F#1 B1a F#1 E2s F#2

@Core Reactor|Hard Acid|Line|seq|152
model=Fuzz_Silicon drive=.8 dyn=.7 post=1 cut=.3 res=.9 env=.8 dec=.45
> E1a E1 E2s E1a E1 G1s E1 E1a E2 E1 B1as E1 E1a D2s E1 G1

@Dome Of Noise|Hard Acid|Line|seq|165
wave=sq model=Muff_Wall drive=.8 cut=.33 res=.86 env=.72 dec=.3
> G1a G1a G2s G1 G1a A#1 G1 G2as G1 G1a F2s G1 G1a D2 C#2s G1

@Loop Hammer|Hard Acid|Bass|seq|150
model=Orange_Dist drive=.75 cut=.3 res=.8 env=.65 dec=.3
> C2a C2 C2 C2a C2 C2 C3as C2 C2a C2 C2 C2a C2 D#2s C2 C2

@Screamer|Hard Acid|Lead|seq|150
model=Octave_Fuzz drive=.7 cut=.5 res=.95 env=.5 dec=.6 sld=.5
> A2a ~ C3s A2 E3a ~ D3s C3 A2a G2s A2 - E3a D3s C3 A2

@Panic Room|Hard Acid|Line|seq|158
wave=sq model=Transistor_Bite drive=.7 cut=.38 res=.9 env=.75 dec=.22
> C2a C3 C2a C3 D#2a D#3 C2a C3 F2a F3 C2a C3 G2as F#2 F2s D#2

@Black Orchid|Hard Acid|Line|seq|148
model=Tube_Hot drive=.8 cut=.26 res=.88 env=.82 dec=.5
> D#1a D#1 D#2s D#1 F#1a D#1 D#1 A#1s D#1a D#1 C#2s D#1 D#1a G#1 F#1s D#1
)",

// ------------------------------------------------------------------------------------------------ HYPNOTIC TECHNO
R"(
@Hypno Loop|Hypnotic Techno|Line|seq|132
model=Tape_Sat drive=.3 cut=.3 res=.84 env=.5 dec=.5 rmix=.18 rsize=.6 dl=1/8D dr=1/8D dwet=.15
> A1a A1 A1s B1 C2a A1 A1s E2 A1a A1 A1s G1 A1a A1 C2s B1

@Deep Corridor|Hypnotic Techno|Bass|seq|130
wave=sq cut=.22 res=.7 env=.35 dec=.6 acc=.4 model=Tube_Warm drive=.2 rmix=.3 rsize=.75 rdec=.6
> F1 - F1 F1 - F1 F1a - F1 - F1 F1s G#1 - F1 F1

@Rolling Fog|Hypnotic Techno|Line|seq|133
cut=.26 res=.8 env=.45 dec=.45 rmix=.25 dl=1/8T dr=1/8 dwet=.15
> D2 D2 D2a D2 D2 D2s F2 D2 D2 D2a D2 D2 D2 D2s C2 D2 D2 D2 D2a D2 D2 D2s F2 D2 D2 D2a D2 D2 A2s G2 F2s D2

@Mind Engine|Hypnotic Techno|Line|seq|134
cut=.28 res=.88 env=.4 dec=.7 sld=.6 drive=.3 dl=1/8D dr=1/4 dfb=.55 dwet=.25
> G1a ~ G1 G1s A#1 G1 G1a ~ G1 G1s D2 G1 G1a G1 F1s G1

@Hypnotic Pad|Hypnotic Techno|Pad|seq|130
atk=.8 dec=.95 cut=.3 res=.55 env=.35 sld=.85 drive=.1 cmix=.5 crate=.25 rmix=.45 rsize=.85 rdec=.7 dl=1/4D dr=1/4 dwet=.2
> sc=1/8 g=1 ; A1 ~ ~s C2 ~ ~s E2 ~s G2 ~ ~s E2 ~s D2 ~s B1s

@Subterranean|Hypnotic Techno|Bass|seq|128
wave=sq cut=.2 res=.6 env=.3 dec=.8 model=Tube_Warm rmix=.35 rsize=.8
> sc=1/8 ; C1 ~ ~ C1 - C1 ~ D#1s C1 ~ ~ C1 - C1 G1s D#1

@Pulse Ritual|Hypnotic Techno|Stab|seq|132
cut=.33 res=.9 env=.3 dec=.25 acc=.7 dl=1/8D dr=1/8 dfb=.6 dwet=.3 dtype=BP dcut=.55 rmix=.2
> E2a - - E2 - - E2a - - E2 - E2s G2 - E2 -

@Monolith|Hypnotic Techno|Line|seq|131
model=Green_Drive drive=.4 cut=.25 res=.82 env=.55 dec=.55
> C2a C2 C2 C2s D#2 C2 C2a C2 C2 C2s G1 C2 C2a C2 C2 C2 C2a C2 C2 C2s D#2 C2 C2a C2 C2 C2s A#1 C2 C2a C2 G2s F2

@Night Shift|Hypnotic Techno|Line|seq|129
wave=sq cut=.3 res=.75 env=.5 dec=.35 cmix=.3 dl=1/8D dr=1/8D dwet=.2 rmix=.2
> B1 B1a - B1 B1 - B1a D2s B1 B1 - B1a B1 - A1s B1

@Polar Drift|Hypnotic Techno|Pad|seq|128
wave=sq atk=.7 dec=1 cut=.35 res=.6 env=.3 sld=.9 vdp=.3 rmix=.5 rsize=.9 rdec=.75 rmod=.6 cmix=.5
> sc=1/8 g=1 ; F1v ~ ~ ~ G#1sv ~ ~ ~s C2v ~ ~s A#1 ~ ~s G1 ~s

@Iron Lung|Hypnotic Techno|Line|seq|134
model=Rodent drive=.35 cut=.24 res=.86 env=.6 dec=.6
> G1a G1 A#1s G1 G1 G1a G1 G2s G1 G1 G1a F1s G1 G1 D2as C2

@Tunnel Echo|Hypnotic Techno|Stab|seq|131
cut=.5 res=.6 env=.5 dec=.2 dl=1/8D dr=1/4 dfb=.65 dwet=.4 dtype=BP dcut=.6 dreso=.3 rmix=.3 rsize=.7
> - - D3a - - - - - - - D3 - - F3s D3 -

@Slow Burner|Hypnotic Techno|Line|seq|127
cut=.2 res=.9 env=.65 dec=.9 model=Tape_Sat drive=.4 rmix=.2
> E1a ~ ~ E1 E2s E1 ~ E1 E1a ~ G1s E1 ~ E1 D2s B1

@Circular Motion|Hypnotic Techno|Line|seq|133
cut=.32 res=.82 env=.5 dec=.4 dl=1/8D dr=1/8D dwet=.18 rmix=.18
> sc=1/16T ; A1a A1 A1 C2 A1 A1 E2a A1 A1 D2 A1 A1 G2a E2 D2 C2 A1 A1 A1a A1 A1 C2s A1 A1
)",

// ------------------------------------------------------------------------------------------------ MINIMAL
R"(
@Minimal Tick|Minimal|Line|seq|126
cut=.34 res=.6 env=.45 dec=.12 acc=.6 drive=.2 dl=1/8D dr=1/8D dwet=.18
> C2a - C2 - - C2 - C2a - - C2s D#2 - C2 - -

@Tight Pluck|Minimal|Line|seq|127
cut=.3 res=.65 env=.6 dec=.08 adec=.05
> G1a G2 G1 G2 G1a G2 F2 G1 G1a G2 A#1 G2 G1a G2 D2 G2

@Click Bass|Minimal|Bass|seq|125
wave=sq cut=.26 res=.5 env=.5 dec=.1
> D2 - - D2 - D2a - - D2 - D2s F2 - - D2a -

@Bounce House|Minimal|Line|seq|126
wave=sq cut=.33 res=.7 env=.5 dec=.2
> sh=.45 ; A1 - A2a A1 - A1 G2s A1 A1 - A2a - E2 A1 - G1

@Rubber Floor|Minimal|Bass|seq|126
model=Tape_Sat drive=.3 cut=.3 res=.62 env=.45 dec=.3
> C2a C2 C3s C2 - C2 A#1s C2 C2a - C2 D#2s C2 F2 - C2

@Micro Funk|Minimal|Line|seq|125
cut=.4 res=.72 env=.4 dec=.15
> sh=.3 ; E2a - E2 G2s E2 - - E2a - B2 E2 - D3as B2 - E2

@Dry Martini|Minimal|Line|seq|124
wave=sq cut=.36 res=.66 env=.45 dec=.18
> F2 - F2a - F2 F3s D#3 - F2 - C3a - F2 G#2s - F2

@Afterhours Sub|Minimal|Bass|seq|124
cut=.18 res=.4 env=.3 dec=.5 acc=.4 model=Tube_Warm drive=.15
> C2 - - C2 - - C2a - - C2 - - C2s C3 - -
)",

// ------------------------------------------------------------------------------------------------ DUB TECHNO
R"(
@Dub Orchid|Dub Techno|Line|seq|120
model=Tape_Sat drive=.3 cut=.3 res=.72 env=.55 dec=.7 dl=1/8D dr=1/4 dfb=.62 dwet=.4 dcut=.5 rmix=.3 rsize=.8
> sh=.2 ; C2a - - D#2s F2 - - C2 - C2a - G2s F2 - D#2 -

@Channel Stab|Dub Techno|Stab|seq|122
wave=sq cut=.48 res=.5 env=.45 dec=.22 atk=.5 cmix=.45 dl=1/8D dr=1/8D dfb=.7 dwet=.45 dtype=BP dcut=.5 dreso=.25 rmix=.4 rsize=.85 rdec=.65
> - - - C3a - - - - - - C3 - - - D#3s C3

@Tape Echo Acid|Dub Techno|Line|seq|118
model=Tape_Sat drive=.4 cut=.32 res=.8 env=.62 dec=.6 dl=1/8D dr=1/8D dfb=.55 dwet=.38 dcut=.4 cmix=.2
> A1a - E2s A1 - - G2a - A1 - C3s B2 - A1a - -

@Cathedral Acid|Dub Techno|Line|seq|100
cut=.27 res=.86 env=.7 dec=.85 rsize=.95 rdec=.8 rmix=.45 dl=1/8D dr=1/4 dwet=.2
> D2a ~ ~ F2s A2 ~ - - D2 - C3as A2 ~ - G2 -

@Harbour Fog|Dub Techno|Pad|seq|116
wave=sq atk=.75 dec=1 cut=.3 res=.5 env=.3 sld=.9 cmix=.5 rmix=.55 rsize=.9 rdec=.8 dl=1/4 dr=1/4 dwet=.25
> sc=1/8 g=1 ; D2 ~ ~ ~s F2 ~ ~s A2 ~ ~ ~s G2 ~ ~s E2 ~s

@Lavender Steam|Dub Techno|Line|seq|119
model=Tube_Hot drive=.3 cut=.26 res=.8 env=.64 dec=.7 dl=1/8T dr=1/8D dfb=.58 dwet=.33 rmix=.28 cmix=.18
> sh=.3 ; G1a - G2s - D2 - F2a ~ G1 - - A#1s C2 - D2a -

@Low Tide|Dub Techno|Bass|seq|118
wave=sq cut=.28 res=.5 env=.4 dec=.55 model=Tube_Warm drive=.2 cmix=.25
> F1a ~ - F1 F2s F1 - G#1 F1a - C2s F1 - D#1 F1 -

@Smoke Signal|Dub Techno|Stab|seq|121
cut=.55 res=.45 env=.4 dec=.3 dl=1/4 dr=1/8D dfb=.7 dwet=.5 dtype=HP dcut=.3 rmix=.35
> sc=1/8 ; - A2a - - - A2 - C3s
)",

// ------------------------------------------------------------------------------------------------ PSYTRANCE
R"(
@Psy Roller|Psytrance|Bass|seq|145
cut=.3 res=.35 env=.5 dec=.1 adec=.08 acc=.3 drive=.15
> g=.6 ; - E1 E1 E1 - E1 E1 E1 - E1 E1 E1 - E1 E1 E1

@Offbeat Driver|Psytrance|Bass|seq|140
wave=sq cut=.28 res=.3 env=.45 dec=.14
> - - F1 - - - F1 - - - F1 - - - F1 F1

@Triplet Gallop|Psytrance|Bass|seq|142
cut=.32 res=.4 env=.5 dec=.12
> sc=1/16T ; - G1 G1 - G1 G1 - G1 G1 - G1 G1 - G1 G1 - G1 G1 - G1 G1 - G1 G2a

@Psy Lead Spiral|Psytrance|Lead|seq|145
cut=.42 res=.9 env=.55 dec=.3 model=Diode_Crunch drive=.4 dl=1/8D dr=1/16D dfb=.5 dwet=.3 rmix=.15
> E2a E3 F3s E3 D3 E3a B2 E3 E2a G3s F3 E3 D3a E3 C3s B2 E2a E3 F3s E3 A3a G3s F3 E3 D3 E3a C3 B2s A2 B2a D3s E3

@Psytrance Stab|Psytrance|Stab|seq|145
wave=sq cut=.5 res=.8 env=.7 dec=.12 acc=.9 model=Transistor_Bite drive=.4 dl=1/8D dr=1/8D dfb=.45 dwet=.3
> - - - E3a - - E3 - - - - E3a - G3s E3 -

@Squelch Monster|Psytrance|FX|seq|146
cut=.3 res=.95 env=.9 dec=.35 acc=1 model=Diode_Crunch drive=.5
> E1a E2s E1 E3a E1 E2s G2 E1a E1 E2s E3a B2 E1a D2s E2 E1

@Forest Creature|Psytrance|Line|seq|150
wave=sq cut=.34 res=.92 env=.7 dec=.22 model=Wavefolder drive=.35 dl=1/16 dr=1/8T dfb=.5 dwet=.28
> D2a D3s D2 F2 G#2a D2 D3s C3 D2a G#2s D2 F3a D2 C3s G#2 F2

@Sunrise Lead|Psytrance|Lead|seq|142
cut=.5 res=.8 env=.5 dec=.45 sld=.55 model=Tube_Hot drive=.4 dl=1/8D dr=1/4 dfb=.5 dwet=.32 rmix=.25 cmix=.2
> A2a ~ C3s A2 E3a D3s C3 A2 G2a A2s C3 E3 G3as E3 D3s C3

@Night Growl|Psytrance|Bass|seq|148
cut=.22 res=.85 env=.75 dec=.3 model=Fuzz_Germanium drive=.5
> F1a F1 F2s F1 F1a G#1 F1 F1 D#2as F1 F1 F1a C2s F1 G#1 F1

@Acid Twirl|Psytrance|FX|seq|145
cut=.45 res=.88 env=.5 dec=.15 dl=1/8D dr=1/8D dwet=.25
> sc=1/32 ; E2a E3 B2 E3 G2a E3 B2 E3 A2a E3 C3 E3 B2a E3 D3s E3

@Hi-Tech Zap|Psytrance|FX|seq|150
wave=sq cut=.6 res=.95 env=1 dec=.1 acc=1 adec=.05 model=Bit_Crush drive=.3
> C3a - C4a - C3a C4 - C3a - - C4a - C3 - C4a C3

@Morning Glide|Psytrance|Lead|seq|140
cut=.46 res=.78 env=.45 dec=.6 sld=.75 cmix=.3 dl=1/8D dr=1/8D dwet=.3 rmix=.3
> B2a ~ D3s ~ F#3s E3 D3s B2 A2a ~ B2s D3 E3as D3 B2s A2

@Tribal Pulse|Psytrance|Bass|seq|144
wave=sq cut=.3 res=.5 env=.5 dec=.15
> - A1 A1a A1 - A1 C2s A1 - A1 A1a A1 - E2 D2s A1

@Alien Talk|Psytrance|FX|seq|143
cut=.4 res=.9 env=.5 dec=.6 vsp=.8 vdp=.9 dl=1/8D dr=1/4 dwet=.3 rmix=.25
> G2av ~ ~ A#2sv ~ G2 - D3av ~ C3sv ~ - G2v F2sv G2 -
)",

// ------------------------------------------------------------------------------------------------ GOA
R"(
@Goa Gate|Goa|Line|seq|142
cut=.38 res=.85 env=.6 dec=.35 model=Diode_Crunch drive=.35 dl=1/8D dr=1/8D dfb=.55 dwet=.3 rmix=.2
> E2a E2 E3s E2 F2 E2a G#2s F2 E2 E2a B2s A2 G#2 E2a F2s E2 E2a E2 D3s E2 F2 E2a C3s B2 E2 E2a A2s G#2 F2 E2a D2s E2

@Eastern Sunrise|Goa|Lead|seq|140
cut=.44 res=.8 env=.5 dec=.4 dl=1/8D dr=1/4 dwet=.35 rmix=.25 cmix=.2
> A2a B2 C3s E3 F3a E3 C3s B2 A2a C3 E3s F3 A3as F3 E3s C3

@Temple Dance|Goa|Line|seq|143
wave=sq cut=.36 res=.86 env=.62 dec=.3 dl=1/8D dr=1/8D dwet=.28
> D2a D3 D2 D#3s D2 D3a F#2 D2 A2as D2 D3 C3s D2 A#2a A2s F#2

@Six Oh Four|Goa|Line|seq|145
model=Rodent drive=.35 cut=.34 res=.84 env=.64 dec=.34 dl=1/16D dr=1/8D dwet=.22
> G1a G2s G1 G#1 G1a B1s D2 G1 F2as G1 G#2 G2s G1a D2 B1s G#1

@Spiral Staircase|Goa|Line|seq|141
cut=.42 res=.78 env=.45 dec=.25 dl=1/8D dr=1/8D dwet=.3 rmix=.2
> C2a D#2 G2 C3a D#3 G3s C3 G2 D#2a C2 A#1 D2a F2 A#2s F2 D2

@Moon Temple|Goa|Pad|seq|138
cut=.35 res=.8 env=.5 dec=.9 rmix=.4 rsize=.85 dl=1/8D dr=1/4 dwet=.3 cmix=.3
> sc=1/8 ; E2a ~ F2s E2 ~ G#2s ~ A2 B2a ~ A2s G#2 ~ F2s E2 ~

@Ninety Six|Goa|Line|seq|140
cut=.36 res=.82 env=.6 dec=.32 model=Tube_Hot drive=.3 dl=1/8D dr=1/8D dwet=.25
> A1a A1 A2s A1 C2 A1a E2s A1 A1a G2 A1 F2s A1a E2 D2s C2

@Dark Goa|Goa|Line|seq|146
wave=sq cut=.3 res=.88 env=.7 dec=.4 model=Diode_Crunch drive=.45 dl=1/8D dr=1/8D dwet=.2 rmix=.15
> F1a F2s F1 F#1 F1a A1s C2 F1 D#2as F1 F2 F#2s F1a C2 A1s F#1
)",

// ------------------------------------------------------------------------------------------------ ACID TRANCE
R"(
@Long Build|Acid Trance|Line|seq|138
cut=.3 res=.9 env=.65 dec=.45 drive=.35 dl=1/8D dr=1/8D dfb=.5 dwet=.25 rmix=.2
> A1a A1 A2s A1 A1 C2a A1 A1 E2s A1 A1a A1 G2s A1 A1 A1a A1 A1 A2s A1 A1 D2a A1 A1 F2s E2 A1a A1 C3s A2 G2s E2

@Amethyst Rave|Acid Trance|Line|seq|138
cut=.36 res=.82 env=.65 dec=.5 acc=.8 model=Orange_Dist drive=.4 dl=1/8D dr=1/8D dwet=.25 dfb=.45
> E2a E2 E3as E2 G2 E2 B2s A2 E2a E2 D3s E2 G2a E2 B1s D2

@Resonant Spiral|Acid Trance|Line|seq|136
cut=.24 res=.92 env=.75 dec=.7 acc=.7 model=Fuzz_Germanium drive=.35 dl=1/4D dr=1/4D dwet=.3 dfb=.5
> A1a A2s A1 C2 E2s D2 A1a ~ G2 A1 A2as G2 E2 C2s D2 A1

@Euphoria Line|Acid Trance|Lead|seq|140
cut=.45 res=.8 env=.5 dec=.35 dl=1/8D dr=1/4 dwet=.3 rmix=.3 cmix=.2
> C2a C3 G2 C3s D#3 C3 G2a C3 A#2 C3s G2 D#3a C3 G2s D#2 G2

@Gel Acid|Acid Trance|Line|seq|137
cut=.27 res=.88 env=.72 dec=.33 acc=.82 model=Blown_Speaker drive=.4
> E2a E2 E2 E3s E2 E2a D3s E2 E2 E2a G2s E2 E2 A2a G2s E2

@Chirp Factory|Acid Trance|Line|seq|140
cut=.4 res=.95 env=.55 dec=.12 acc=.9 adec=.1 model=Diode_Crunch drive=.3 color=.6
> C3a C2 C2 C3a C2 C2 C3as D#3 C2 C3a C2 A#2s C2 C3a G2 C2

@Sky Opener|Acid Trance|Lead|seq|138
cut=.5 res=.82 env=.45 dec=.7 sld=.6 dl=1/8D dr=1/4 dwet=.35 rmix=.35 cmix=.25
> F2a ~ G#2s C3 ~ D#3s C3 G#2 A#2a ~ C3s D#3 F3as D#3 C3s G#2

@Mauve Morning|Acid Trance|Line|seq|136
cut=.29 res=.83 env=.62 dec=.38 acc=.72 model=Tube_Hot drive=.35 dl=1/8D dr=1/8D dwet=.22
> sh=.25 ; F2a C2 F2s G#2 C2 A#2a C2 F2 C2 C3as A#2 G#2 C2 F2a G2s G#2

@Acid Anthem|Acid Trance|Line|seq|140
wave=sq model=Tube_Hot drive=.45 cut=.4 res=.84 env=.6 dec=.4 dl=1/8D dr=1/8D dwet=.25
> D2a D2 D3s D2 F2 D2a A2s D2 D2a D3 C3s A2 D2a F2 G2s A2

@Hypersleep|Acid Trance|Line|seq|136
cut=.26 res=.93 env=.7 dec=.95 dl=1/4 dr=1/4 dwet=.3 rmix=.35
> sc=1/8 ; A1a ~ E2s A1 C2a ~ G2s E2 A1a ~ D2s A1 B1a C2s E2 G2s
)",

// ------------------------------------------------------------------------------------------------ ELECTRO
R"(
@Electro Shock|Electro|Line|seq|130
wave=sq cut=.36 res=.7 env=.55 dec=.2 model=Transistor_Bite drive=.35
> C2a - C2 C3 - C2a - D#2 C2 - C3a C2 - A#1s C2 -

@Robot Walk|Electro|Line|seq|128
wave=sq cut=.32 res=.75 env=.6 dec=.18 model=Bit_Crush drive=.25
> E1a E1 - E2a - E1 G1s E1 - E1a E2 - D2a - B1s E1

@Broken Acid|Electro|Line|seq|135
model=Rodent drive=.4 cut=.33 res=.8 env=.62 dec=.35
> sh=.2 ; A1a - A2 A1 - C2a - A1 - A1 E2as D2 - A1 G1s -

@Low Rider|Electro|Bass|seq|128
cut=.26 res=.55 env=.5 dec=.25 model=Tube_Warm drive=.3
> F1 - - F1a - F1 - G#1s F1 - - F1a - C2 D#2s -

@Motor City|Electro|Line|seq|132
wave=sq cut=.38 res=.72 env=.5 dec=.25 cmix=.3 dl=1/8D dr=1/8D dwet=.15
> G1a G2 G1 - G1a G2 A#1 - G1a G2 G1 D2s G1a F2 D2s -

@Chrome Dreams|Electro|Lead|seq|126
wave=sq cut=.5 res=.7 env=.4 dec=.6 cmix=.5 rmix=.3 dl=1/8D dr=1/4 dwet=.25
> C3av ~ D#3s C3 G2a ~ A#2s G2 F2av ~ G2s A#2 C3a D#3s C3 -

@Acid Breaks|Electro|Line|seq|134
model=Orange_Dist drive=.4 cut=.35 res=.82 env=.62 dec=.3
> D2a D2 - D3s D2 - F2a - D2 D2 C3s - A2a - G2s F2

@Zapper|Electro|FX|seq|130
cut=.55 res=.93 env=1 dec=.12 acc=1 dl=1/16D dr=1/8 dwet=.3
> C2a - - C3a - - C2a - C4a - - C2 - C3a - -
)",

// ------------------------------------------------------------------------------------------------ AMBIENT
R"(
@Slow Bloom|Ambient|Pad|seq|96
atk=.8 dec=1 cut=.22 res=.75 env=.6 sld=.85 model=Tube_Warm drive=.2 cmix=.4 cdep=.6 rmix=.4 rsize=.8 rdec=.7
> sc=1/8 g=1 ; F1a ~ ~ ~s C2 ~s F2 ~s D#2a ~ ~ ~s C2 ~s A#1 ~s

@Glass Drone|Ambient|Pad|seq|80
wave=sq cut=.4 res=.88 env=.2 dec=1 atk=.9 vsp=.2 vdp=.25 rmix=.6 rsize=.95 rdec=.9 rmod=.7 cmix=.5 dl=1/4D dr=1/4 dwet=.3
> sc=1/4 g=1 ; C2v ~ ~ ~ ~ ~ ~ ~s G1v ~ ~ ~ ~ ~ ~ ~s

@Lullaby Machine|Ambient|Lead|seq|90
cut=.45 res=.6 env=.35 dec=.5 dl=1/8D dr=1/4 dwet=.4 dfb=.55 rmix=.4 cmix=.3
> sc=1/8 ; C3 G2 D#3s D3 G2 C3 A#2s G2 G#2 D#2 C3s A#2 G2 D#2 F2s G2

@Sofa Acid|Ambient|Line|seq|100
cut=.33 res=.8 env=.6 dec=.6 model=Tape_Sat drive=.35 dl=1/8D dr=1/4 dwet=.3 rmix=.3
> sh=.35 ; A1a - - A2s G2 - A1 - - E2a - D2s C2 - A1 -

@Deep Space Signal|Ambient|FX|seq|90
cut=.5 res=.9 env=.4 dec=.5 dl=1/4D dr=1/4 dfb=.75 dwet=.5 dtype=BP dcut=.6 dreso=.4 rmix=.5 rsize=.95 rdec=.85
> sc=1/8 ; E3a - - - - B2s E3 - - - G3a - - - - -

@Warm Bath|Ambient|Pad|seq|85
wave=sq cut=.26 res=.4 env=.25 atk=.85 dec=1 sld=.9 model=Tape_Sat drive=.3 cmix=.6 crate=.2 rmix=.5
> sc=1/8 g=1 ; D2 ~ ~ ~s A2 ~ ~ ~s G2 ~ ~s F2 ~ ~s E2 ~s

@Smoky Bass|Ambient|Bass|seq|88
cut=.24 res=.5 env=.45 dec=.4 model=Tube_Warm drive=.35
> sh=.3 ; G1a - - G1 - A#1s G1 - - - G2a - F2s D2 - -

@Aurora|Ambient|Pad|seq|100
atk=.7 dec=1 cut=.36 res=.7 env=.4 sld=.8 cmix=.5 dl=1/8D dr=1/4 dwet=.3 rmix=.55 rsize=.9 rdec=.8
> sc=1/8 g=1 ; A1 ~s E2 ~s A2 ~s B2 ~s C3 ~s B2 ~s G2 ~s E2 ~s
)",

// ------------------------------------------------------------------------------------------------ LEADS / BASSES (play them from MIDI)
R"(
@Purple Lead|Lead|Lead|ext|130
cut=.5 res=.72 env=.4 dec=.9 sld=.6 vdp=.35 drive=.45 dl=1/8D dr=1/8D dwet=.3 rmix=.25
> D3a ~ F3s D3 A2a ~ C3s D3 F3a E3s D3 - A2a C3s D3 F3

@Screaming Iris|Lead|Lead|ext|138
cut=.55 res=.92 env=.3 dec=1 model=Orange_Dist drive=.65 dl=1/8D dr=1/4 dwet=.28 rmix=.3
> E2a ~ G2s B2 ~ D3as B2 G2 A2a ~ B2s D3 E3as D3 B2s G2

@Square Whistle|Lead|Lead|ext|126
wave=sq cut=.6 res=.6 env=.25 dec=1 model=Tube_Warm drive=.3 cmix=.4 rmix=.3
> C3 ~ D#3s C3 G2 ~ A#2s G2 F2 ~ G2s A#2 C3 D#3s C3 -

@Solo Voice|Lead|Lead|ext|120
cut=.48 res=.65 env=.35 dec=.8 atk=.6 vdp=.45 cmix=.3 rmix=.35 dl=1/8D dr=1/4 dwet=.2
> D3v ~ ~ F3sv ~ D3 - A2v ~ C3sv ~ - D3v E3sv F3 -

@Laser Lead|Lead|Lead|ext|140
cut=.45 res=.95 env=.8 dec=.25 dl=1/16D dr=1/8 dwet=.3
> E3a - E3 G3s E3 - B2a - E3 D3s E3 - G3a - A3s G3

@Glide King|Lead|Lead|ext|128
wave=sq sld=.85 cut=.42 res=.78 env=.5 dec=.7 model=Tube_Hot drive=.4 dl=1/8D dr=1/8D dwet=.25
> G2as ~ A#2s ~ D3s C3 A#2s G2 F2as ~ G2s A#2 C3s D3 C3s A#2

@Formant Lead|Lead|Lead|ext|132
model=Tri_Folder drive=.4 res=.88 cut=.5 env=.3 dec=.9 cmix=.3 rmix=.2
> A2a ~ B2s D3 E3a ~ D3s B2 A2a ~ G2s A2 B2a D3s E3 -

@Night Flute|Lead|Lead|ext|110
wave=sq atk=.7 cut=.5 res=.3 env=.2 dec=1 vdp=.3 rmix=.45 cmix=.3 dl=1/8D dr=1/4 dwet=.2
> sc=1/8 ; E3v ~ G3s E3 D3v ~ B2s ~ A2v ~ B2s D3 E3v ~ - -

@Classic Sub|Bass|Bass|ext|125
cut=.2 res=.3 env=.3 dec=.5 model=Tube_Warm drive=.2
> C2 - - C2 - - C2a - - C2 - C2 - G1s C2 -

@Pluck Bass|Bass|Bass|ext|126
cut=.3 res=.6 env=.6 dec=.12
> A1a A1 - A1 A2s A1 - A1a - A1 E2s A1 - G1 A1a -

@Rubber Bass|Bass|Bass|ext|124
wave=sq cut=.3 res=.7 env=.5 dec=.3 sld=.7 model=Tape_Sat drive=.3
> F1a ~ F2s F1 - F1 D#2s F1 F1a - C2s F1 - G#1s F1 -

@Growl Bass|Bass|Bass|ext|135
model=Fuzz_Germanium drive=.5 cut=.25 res=.8 env=.6 dec=.4
> D1a D1 D2s D1 - D1a F1s D1 D1 - D1a A1s D1 C2 - D1

@Wide Bass|Bass|Bass|ext|128
cmix=.5 crate=.3 cdep=.5 cut=.3 res=.4 env=.3 dec=.8
> sc=1/8 ; E1 ~ ~ E1 - G1s E1 ~ E1 ~ - E1 D2s B1 E1 -

@Hollow Bass|Bass|Bass|ext|122
wave=sq cut=.34 res=.55 env=.4 dec=.35 eg1=4
> G1 - G1a G1 - A#1 G1 - G1a - D2s G1 - F1 G1 -
)",

// ------------------------------------------------------------------------------------------------ ARPEGGIATOR
R"(
@Arp Prism|Arp|Arp|arp|132
cut=.4 res=.75 env=.55 dec=.3 dl=1/8D dr=1/8D dwet=.3 rmix=.2
~ 1a 2 3 4s 3+ 2 1 2a 3 4 1+s 4 3 2 1a 3

@Arp Ladder|Arp|Arp|arp|138
model=Green_Drive drive=.35 cut=.36 res=.82 env=.6 dec=.28
~ 1 2 3 4 1+ 2+ 3+ 4+ 1a 2 3 4 1+a 2+s 3+ 4+

@Arp Bounce|Arp|Arp|arp|126
wave=sq model=Transistor_Bite drive=.3 cut=.36 res=.72 env=.5 dec=.35 cmix=.25
~ sh=.3 ; 1a 1+ 2 2+ 3a 3+ 4 4+s 1a - 2+ 3 4a - 3+s 2

@Arp Tripwire|Arp|Arp|arp|140
model=Diode_Crunch drive=.5 cut=.32 res=.88 env=.7 dec=.4 acc=.8
~ 1a 3 2s 4 1 3a 2 4s 1+ 3 2a 4 1 3s 2 4a

@Arp Undertow|Arp|Arp|arp|124
model=Tape_Sat drive=.35 cut=.26 res=.84 env=.66 dec=.5 dl=1/4D dr=1/4 dwet=.28 dfb=.5
~ sh=.2 ; 1a - 1- 2s 3 - 1a 2- - 3s 4 3 1a - 2s 1-

@Arp Dub Chords|Arp|Stab|arp|120
wave=sq cut=.5 res=.5 env=.4 dec=.2 dl=1/8D dr=1/4 dfb=.65 dwet=.45 dcut=.5 rmix=.35 rsize=.8 cmix=.3
~ sc=1/8 ; - 1a 2 3 - - 1 3s

@Arp Psy Runner|Arp|Arp|arp|145
cut=.42 res=.85 env=.55 dec=.2 dl=1/8D dr=1/8D dwet=.25
~ 1a 2 3 1+ 2+ 3+ 1++ 3+ 2+ 1+ 3 2 1a 3 2+ 3+

@Arp Triplets|Arp|Arp|arp|130
cut=.38 res=.8 env=.5 dec=.3 rmix=.2 dl=1/8T dr=1/4T dwet=.25
~ sc=1/16T ; 1a 2 3 1+ 2 3 1a 3 2 1+ 3 2

@Arp Glide|Arp|Arp|arp|118
sld=.7 cut=.4 res=.8 env=.4 dec=.6 cmix=.3 rmix=.3
~ 1as 2s 3s 4 3s 2s 1 - 1+as 4s 3s 2 3s 4s 1+ -

@Arp Octaver|Arp|Arp|arp|128
wave=sq cut=.36 res=.7 env=.5 dec=.25 dl=1/8D dr=1/8D dwet=.2
~ 1a 1+ 1 1+ 2a 2+ 2 2+ 3a 3+ 3 3+ 2a 2+ 1+ 1++
)",

// ------------------------------------------------------------------------------------------------ MORE STABS, PADS, LEADS AND BASSES PER STYLE
R"(
@Sub Jack|Classic Acid|Bass|seq|122
cut=.22 res=.45 env=.4 dec=.25 acc=.5 model=Tube_Warm drive=.25
> C2 - C2a - C2 C2 - C2a - C2 - C2 C3s C2a - C2

@House Stab|Classic Acid|Stab|seq|124
wave=sq cut=.5 res=.55 env=.5 dec=.15 acc=.7 dl=1/8D dr=1/8D dfb=.4 dwet=.25 rmix=.15
> - - A2a - - A2 - - - - A2a - - C3s A2 -

@Sunset Lead|Acid House|Lead|seq|124
cut=.48 res=.76 env=.45 dec=.6 sld=.65 model=Tube_Warm drive=.3 dl=1/8D dr=1/4 dwet=.3 rmix=.25 cmix=.2
> E3a ~ G3s E3 B2a ~ D3s E3 G3a F#3s E3 - B2a D3s E3 -

@Balearic Pad|Acid House|Pad|seq|118
atk=.8 dec=1 cut=.34 res=.5 env=.3 sld=.85 cmix=.5 crate=.3 rmix=.5 rsize=.85 rdec=.7 dl=1/4 dr=1/4D dwet=.2
> sc=1/8 g=1 ; D2 ~ ~s F#2 ~ ~s A2 ~s B2 ~ ~s A2 ~s F#2 ~s E2s

@Piano Stab Acid|Acid House|Stab|seq|126
cut=.52 res=.6 env=.55 dec=.18 acc=.75 dl=1/8D dr=1/8D dfb=.35 dwet=.22 rmix=.2
> - - C3a - - C3 - D#3s - - C3a - - G2 A#2s -

@Warehouse Stab|Acid Techno|Stab|seq|138
model=Rodent drive=.45 cut=.5 res=.8 env=.6 dec=.14 acc=.9 dl=1/8D dr=1/8D dfb=.5 dwet=.3 rmix=.2
> - - - A2a - - A2 - - - - A2a - C3s A2 -

@Tunnel Pad|Acid Techno|Pad|seq|136
atk=.75 dec=1 cut=.3 res=.7 env=.35 sld=.8 model=Muff_Wall drive=.3 cmix=.4 rmix=.5 rsize=.9 rdec=.75
> sc=1/8 g=1 ; A1 ~ ~ ~s C2 ~ ~ ~s E2 ~ ~s D2 ~ ~s C2 ~s

@Siren Stab|Hard Acid|Stab|seq|155
model=Blown_Speaker drive=.6 cut=.55 res=.92 env=.7 dec=.2 acc=1 sld=.5 dl=1/8D dr=1/8D dfb=.4 dwet=.25
> - - E3as G3 - - E3a - - - E3as A3 - G3s E3 -

@Kick Rumble|Hard Acid|Bass|seq|150
model=Fuzz_Germanium drive=.6 cut=.16 res=.5 env=.45 dec=.3 acc=.5 rmix=.35 rsize=.7 rdec=.5
> - F1 F1 F1a - F1 F1 F1 - F1 F1 F1a - F1 F1s G#1

@Hypno Lead|Hypnotic Techno|Lead|seq|132
cut=.46 res=.86 env=.4 dec=.45 sld=.6 model=Tape_Sat drive=.35 dl=1/8D dr=1/4 dfb=.6 dwet=.35 rmix=.3
> A2a - - A2 C3s A2 - - A2a - E3s D3 - A2 - -

@Radar Ping|Hypnotic Techno|FX|seq|130
cut=.6 res=.95 env=.3 dec=.2 acc=.6 dl=1/8D dr=1/4 dfb=.7 dwet=.5 dtype=BP dcut=.65 dreso=.4 rmix=.4 rsize=.9
> sc=1/8 ; G3a - - - - - - - - - - G3 - - - -

@Micro Stab|Minimal|Stab|seq|126
wave=sq cut=.5 res=.6 env=.5 dec=.1 acc=.7 dl=1/16D dr=1/8 dfb=.4 dwet=.25
> - - D3a - - - - D3 - - F3s - - D3a - -

@Glass Lead|Minimal|Lead|seq|125
cut=.5 res=.8 env=.35 dec=.4 dl=1/8D dr=1/8D dwet=.3 cmix=.25 rmix=.2
> E3a - - G3s E3 - B2 - - E3a - D3s - B2 E3 -

@Chord Memory|Dub Techno|Stab|seq|120
cut=.46 res=.55 env=.5 dec=.25 atk=.45 cmix=.5 cdep=.5 dl=1/8D dr=1/4 dfb=.72 dwet=.5 dcut=.45 rmix=.45 rsize=.9 rdec=.7
> sh=.2 ; - - - - F2a - - - - - - G#2s F2 - - -

@Dub Siren|Dub Techno|FX|seq|118
wave=sq cut=.55 res=.9 env=.6 dec=.8 sld=.9 vsp=.3 vdp=.8 dl=1/4 dr=1/8D dfb=.7 dwet=.45 rmix=.4
> sc=1/8 ; C3av ~ ~s C4v ~ ~s C3 - - - - - - - - -

@Psy Atmosphere|Psytrance|Pad|seq|145
atk=.85 dec=1 cut=.38 res=.8 env=.3 sld=.9 vdp=.2 cmix=.5 rmix=.6 rsize=.95 rdec=.85 rmod=.6 dl=1/4D dr=1/4 dwet=.3
> sc=1/4 g=1 ; E2v ~ ~ ~s F2v ~ ~ ~s G2v ~ ~s F2 ~ ~s E2 ~s

@Goa Bassline|Goa|Bass|seq|142
cut=.28 res=.4 env=.5 dec=.14 acc=.4
> E1 E2 E1 E1 E1 E2 E1 E1a E1 E2 E1 E1 G1 E2 E1 D2s

@Goa Stab|Goa|Stab|seq|142
wave=sq cut=.52 res=.82 env=.65 dec=.14 acc=.9 model=Diode_Crunch drive=.35 dl=1/8D dr=1/8D dfb=.5 dwet=.3
> - - E3a - - F3s E3 - - - E3a - G#3 - F3s E3

@Trance Offbeat|Acid Trance|Bass|seq|138
cut=.27 res=.45 env=.5 dec=.2 acc=.4 model=Tube_Warm drive=.25
> - - A1 - - - A1 - - - A1 - - - A1 A2s

@Rave Stab|Acid Trance|Stab|seq|140
cut=.55 res=.7 env=.6 dec=.16 acc=.85 model=Orange_Dist drive=.35 dl=1/8D dr=1/8D dfb=.45 dwet=.28 rmix=.25
> A2a - - A2 - - A2a - C3 - - C3a - D3s C3 -

@Breakdown Pad|Acid Trance|Pad|seq|138
atk=.85 dec=1 cut=.32 res=.75 env=.4 sld=.85 cmix=.5 rmix=.55 rsize=.9 rdec=.8 dl=1/8D dr=1/4 dwet=.25
> sc=1/8 g=1 ; A1 ~ ~ ~ ~ ~ ~ ~s F1 ~ ~ ~ ~ ~s G1 ~s

@Electro Stab|Electro|Stab|seq|130
wave=sq cut=.5 res=.65 env=.55 dec=.12 acc=.8 model=Bit_Crush drive=.2 dl=1/16D dr=1/8 dwet=.22
> C3a - - C3 - - D#3a - - C3 - - A#2a - C3s -

@Neon Pad|Electro|Pad|seq|126
wave=sq atk=.75 dec=1 cut=.36 res=.5 env=.3 sld=.8 cmix=.6 crate=.35 rmix=.45 rsize=.8 dl=1/8D dr=1/4 dwet=.2
> sc=1/8 g=1 ; C2 ~ ~ ~s G2 ~ ~ ~s A#2 ~ ~s G2 ~ ~s D#2 ~s

@Bell Tones|Ambient|Lead|seq|92
wave=sq cut=.58 res=.88 env=.25 dec=.5 acc=.5 dl=1/8D dr=1/4 dfb=.6 dwet=.4 rmix=.5 rsize=.9 rdec=.8
> sc=1/8 ; G3a - D3 - - A#3s G3 - - D3 - F3a - - D3 -
)",

// ------------------------------------------------------------------------------------------------ VERSION 3: the ACID DRIVE models
// Program numbers depend on the order, so scenes are only ever added at the end.
R"(
@Concrete Acid|Acid Techno|Line|seq|138
cut=.34 res=.86 env=.6 dec=.36 acc=.85 acid=Drive_Dirty drive=.45 dl=1/8D dr=1/16D dfb=.3 dwet=.14
> A1a A1 C2s A1 - A2a G2s E2 A1 A1a - D#2s E2 A1 G1a A2s

@Tunnel Drill|Acid Techno|Lead|seq|140
cut=.5 res=.9 env=.45 dec=.5 acc=.8 acid=Rodent_Clean drive=.5 dl=1/8D dr=1/4 dfb=.45 dwet=.24 rmix=.18
> E3a - E3 G3s F#3 - E3a D3s E3 - B3a A3s G3 E3 - D#3s E3a - E3 G3s A3 - B3a C4s B3 - G3a F#3s E3 - D3s D#3

@Boiler Stab|Acid Techno|Stab|seq|136
wave=sq cut=.5 res=.66 env=.55 dec=.13 acc=.85 acid=Drive_+_Low_Cut_I drive=.4 dl=1/8D dr=1/8 dfb=.45 dwet=.28 rmix=.2
> - - D3a - - D3 - - F3a - - - D3s C3 - -

@Steel Mist|Acid Techno|Pad|seq|134
atk=.8 dec=1 cut=.36 res=.72 env=.35 sld=.85 acid=Diode_+_Low_Cut_I drive=.35 cmix=.45 cdep=.45 rmix=.5 rsize=.88 rdec=.75 dl=1/4D dr=1/4 dwet=.2
> sc=1/8 g=1 ; D2 ~ ~ ~ ~ ~s F2 ~ ~ ~ ~ ~s C2 ~ ~ ~s

@Pressure Valve|Hard Acid|Line|seq|152
cut=.38 res=.88 env=.66 dec=.3 acc=.92 acid=Fuzzy_Drive drive=.5 color=.55
> F1a F1 F2 G#1s F1a F1 - C2s F1a D#2 F1 F2s F1a - G#2s G2

@Bone Saw|Hard Acid|Lead|seq|155
cut=.52 res=.92 env=.5 dec=.42 acc=.9 acid=Drive_+_Tilt_II drive=.5 dl=1/8D dr=1/8D dfb=.4 dwet=.2
> G2a - G3s G2 A#2a - G2 F3s G2a D3 - C#3s D3a - G#2s G2

@Siren District|Hard Acid|FX|seq|150
wave=sq cut=.58 res=.95 env=.4 dec=.9 sld=1 vsp=.35 vdp=.7 acid=Diode_Whistle drive=.45 dl=1/4 dr=1/8D dfb=.6 dwet=.35 rmix=.35 lgain=.02
> sc=1/8 g=1 ; A2v ~ ~s A3v ~ ~s D#3 ~s A2v ~ ~s G#3v ~ ~s A3 -

@Iron Pulse|Hard Acid|Bass|seq|150
cut=.26 res=.42 env=.5 dec=.18 acc=.55 acid=Drive_+_Bias drive=.45 eg1=3
> - E1 E1 E1a - E1 E1 G1 - E1 E1 E1a - E1 B1s E1

@Slow Hypnosis|Hypnotic Techno|Line|seq|133
cut=.3 res=.8 env=.42 dec=.55 acc=.55 sld=.55 acid=Diode_+_Bias drive=.35 dl=1/8D dr=1/4 dfb=.55 dwet=.24 rmix=.22
> C2 - C2a D#2s C2 - G1 - C2 D#2s C2 - A#1a - C2 C2s C2 - C2a D#2s C2 - G1 - C2 F2s D#2 - C2a - A#1 -

@Velvet State|Hypnotic Techno|Pad|seq|130
atk=.85 dec=1 cut=.3 res=.68 env=.35 sld=.9 vdp=.15 acid=Diode_+_Low_Boost drive=.3 cmix=.5 crate=.25 rmix=.5 rsize=.92 rdec=.8 dl=1/8D dr=1/4 dfb=.55 dwet=.2 lgain=.07
> sc=1/8 g=1 ; F1 ~ ~ ~ ~ ~ ~s G#1 ~ ~ ~ ~s G1 ~ ~ ~s

@Night Metro|Hypnotic Techno|Stab|seq|132
cut=.48 res=.6 env=.5 dec=.14 acc=.75 acid=Drive_+_Low_Cut_II drive=.42 dl=1/8D dr=1/4 dfb=.62 dwet=.36 dcut=.6 rmix=.3 rsize=.8
> - - - G2a - - - - - - A#2 - - - G2s F2

@Inner Orbit|Hypnotic Techno|Lead|seq|134
cut=.44 res=.84 env=.38 dec=.5 acc=.6 sld=.6 acid=Diode_+_Mid_Punch drive=.35 dl=1/8D dr=1/8 dfb=.6 dwet=.32 rmix=.28 rsize=.85
> sc=1/16 ; D3 - - F3s E3 - D3a - - A2 - C3s D3 - - - D3 - - F3s G3 - A3a - - G3 - F3s D3 - - -

@Neon Chakra|Psytrance|Stab|seq|145
wave=sq cut=.54 res=.8 env=.6 dec=.15 acc=.9 acid=Drive_Coloured drive=.42 dl=1/8D dr=1/8 dfb=.5 dwet=.3 rmix=.22
> - - E3a - F3 - - E3a - - G#3s F3 - - E3a -

@Liquid Serpent|Psytrance|Lead|seq|146
cut=.48 res=.9 env=.55 dec=.34 acc=.85 sld=.6 acid=Diode_+_Tilt drive=.42 dl=1/8D dr=1/8D dfb=.45 dwet=.26 cmix=.2 rmix=.18
> F#3a G3s F#3 D3s C#3 - F#2a F#3s A3 G3s F#3a - E3s D3 C#3s B2 F#3a G3s F#3 D3s C#3 - B3a A#3s B3 G3s F#3a - D3s C#3 - A2s

@Forest Roller|Psytrance|Bass|seq|147
cut=.27 res=.38 env=.48 dec=.13 acc=.35 acid=Drive_Clean drive=.35 lgain=.22
> - F#1 F#1 F#1 - F#1 F#1 F#1 - F#1 F#1 A1 - F#1 G1 F#1

@Portal Squeal|Psytrance|FX|seq|146
cut=.5 res=.97 env=.7 dec=.7 acc=.8 sld=.95 vsp=.6 vdp=.45 acid=Rodent_+_Low_Cut drive=.5 dl=1/8D dr=1/4 dfb=.65 dwet=.4 dtype=BP dcut=.65 rmix=.35 lgain=.02
> sc=1/8 ; F#2a ~s F#4 ~s C#4v - - F#3s C5a ~s G3v ~ - - D#4s E4

@Desert Sunrise|Goa|Lead|seq|142
cut=.46 res=.84 env=.5 dec=.4 acc=.75 acid=Drive_+_Tilt_I drive=.38 dl=1/8D dr=1/8D dfb=.5 dwet=.3 rmix=.25 cmix=.2
> E3a F3 G#3s A3 G#3a F3s E3 - E3 B2s D3a E3 - F3s D3 B2 E3a F3 G#3s A3 B3a C4s B3 - G#3 F3s E3a D3 - C3s B2 D3

@Temple Fog|Goa|Pad|seq|140
atk=.85 dec=1 cut=.34 res=.78 env=.35 sld=.9 vdp=.2 acid=Diode_Pure drive=.3 cmix=.5 rmix=.55 rsize=.93 rdec=.82 rmod=.5
> sc=1/4 g=1 ; D2v ~ ~ ~s D#2v ~ ~ ~s F#2v ~ ~s D#2 ~ ~s D2 ~s

@Basement Jack|Acid House|Line|seq|124
cut=.38 res=.78 env=.55 dec=.3 acc=.78 acid=Diode_Pure drive=.35 dl=1/8D dr=1/8 dfb=.3 dwet=.13
> sh=.18 ; G1a G1 - A#1s C2 - G1a F2s G1 - D2a C2s A#1 - G2a G1

@Warehouse Keys|Acid House|Stab|seq|123
wave=sq cut=.48 res=.5 env=.45 dec=.16 acc=.75 acid=Drive_Clean drive=.4 cmix=.3 dl=1/8D dr=1/8 dfb=.35 dwet=.2 rmix=.2
> sh=.2 ; - - C3a - - C3 - - D#3a - - C3 - A#2s C3a -

@Rubber Heel|Classic Acid|Bass|seq|122
cut=.28 res=.55 env=.45 dec=.26 acc=.6 acid=Diode_+_Low_Boost drive=.3 lgain=.03
> D1a - D1 D2s D1 - F1a - D1 D1s A1 - C2a - D1s E1

@Silver Mouth|Classic Acid|Lead|seq|126
wave=sq cut=.44 res=.88 env=.48 dec=.45 acc=.8 sld=.55 acid=Diode_+_Mid_Punch drive=.4 dl=1/8D dr=1/8D dfb=.38 dwet=.2
> C3a D#3s C3 - G3a F3s D#3 - C3 C3a A#2s G2 - C3s D#3a D3

@Pocket Click|Minimal|Bass|seq|126
cut=.27 res=.48 env=.42 dec=.12 acc=.5 acid=Diode_+_Bias drive=.3 lgain=.23
> sh=.12 ; G1a - - G1 - - A#1 - G1 - - F1s G1a - - -

@Paper Stab|Minimal|Stab|seq|125
cut=.5 res=.58 env=.48 dec=.1 acc=.7 acid=Diode_+_Low_Cut_II drive=.4 dl=1/16D dr=1/8D dfb=.42 dwet=.26 rmix=.15 lgain=.19
> - - - A2a - - C3 - - - A2a - - E3s - -

@Deep Chord Rain|Dub Techno|Stab|seq|119
cut=.44 res=.5 env=.45 dec=.24 atk=.4 acid=Diode_+_Low_Cut_I drive=.35 cmix=.5 cdep=.5 dl=1/8D dr=1/4 dfb=.72 dwet=.48 dcut=.5 rmix=.42 rsize=.9 rdec=.7
> sh=.15 ; - - D2a - - - - F2s D2 - - - - - - - - - D2a - - - - C2s A1 - - - - - - -

@Pier Echo|Dub Techno|Line|seq|120
cut=.32 res=.64 env=.4 dec=.35 acc=.5 acid=Drive_Clean drive=.3 dl=1/8D dr=1/4D dfb=.66 dwet=.36 dcut=.5 rmix=.35 rsize=.88 lgain=.21
> A1 - - A1a - - C2s A1 - - E2 - - D2s A1 -

@Euphoric Climb|Acid Trance|Lead|seq|140
cut=.48 res=.84 env=.48 dec=.45 acc=.75 sld=.5 acid=Drive_+_Tilt_I drive=.4 dl=1/8D dr=1/4 dfb=.5 dwet=.3 cmix=.25 rmix=.3 rsize=.8
> A2a C3 E3s A3 - E3a C3s E3 F3a A3 C4s F3 - A3a G3s F3 G3a B3 D4s G3 - D3a B2s D3 E3a G#3 B3s E4 - D4a C4s B3

@Skyline Stab|Acid Trance|Stab|seq|138
wave=sq cut=.54 res=.64 env=.58 dec=.18 acc=.85 acid=Drive_Coloured drive=.38 dl=1/8D dr=1/8D dfb=.48 dwet=.3 cmix=.3 rmix=.28
> D3a - - D3 - - F3a - - E3 - - A2a - C3s D3

@Circuit Breaker|Electro|Line|seq|128
wave=sq cut=.4 res=.74 env=.55 dec=.22 acc=.85 acid=Rodent_Clean drive=.42 dl=1/16D dr=1/8 dfb=.3 dwet=.15
> C2a - C2 - C3s A#2 - C2a - D#2 - C2 F#2a F2s D#2 -

@Voltage Bass|Electro|Bass|seq|130
wave=sq cut=.27 res=.4 env=.5 dec=.2 acc=.6 acid=Fuzzy_Drive drive=.35 eg1=3 lgain=.02
> C1a - - C1 - - D#1s C1 - C1a - - G1 - F1s D#1

@Ice Cathedral|Ambient|Pad|seq|90
wave=sq atk=.85 dec=1 cut=.4 res=.74 env=.25 sld=.9 vsp=.2 vdp=.2 acid=Diode_Whistle drive=.25 cmix=.5 rmix=.6 rsize=.97 rdec=.88 dl=1/4D dr=1/4 dfb=.5 dwet=.25
> sc=1/8 g=1 ; A2 ~ ~ ~ ~ ~s E3 ~ ~ ~s C3 ~ ~ ~ ~ ~s D3 ~ ~ ~ ~ ~s B2 ~ ~ ~s G2 ~ ~ ~ ~ ~s

@Arp Furnace|Arp|Arp|arp|138
cut=.4 res=.84 env=.55 dec=.32 acc=.85 acid=Drive_Dirty drive=.45 dl=1/8D dr=1/8D dfb=.35 dwet=.18
~ 1a 1+ 3s 2 1a 4 3s 2+ 1a 3 2s 4 3a 2 1+s 1

@Arp Halo|Arp|Arp|arp|130
wave=sq cut=.44 res=.7 env=.4 dec=.4 acc=.6 acid=Diode_+_Tilt drive=.3 cmix=.35 dl=1/8D dr=1/4 dfb=.55 dwet=.32 rmix=.35 rsize=.88
~ 1 - 3 2+s 4 - 1+a - 2 3+s 4 - 1++ - 3+ 2s

@Mercury Lead|Lead|Lead|ext|134
cut=.48 res=.86 env=.5 dec=.5 acc=.8 sld=.5 acid=Drive_+_Bias drive=.42 dl=1/8D dr=1/4 dfb=.42 dwet=.24 rmix=.2 lgain=.06
> E2a E3s D3 - B2a E2 G2s A2 E2 - D3a C#3s B2 - G2s A#2

@Granite Bass|Bass|Bass|ext|132
cut=.28 res=.46 env=.48 dec=.24 acc=.55 acid=Diode_+_Low_Boost drive=.3 eg1=-3 lgain=0
> A1a - A1 A1s E1 - A1a G1 - A1 A1s C2 - A1a E2s D2
)" };
