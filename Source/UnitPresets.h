#pragma once
// Factory presets of the single units. Same key=value language as PresetData.h (alias table in Presets.cpp), with
//   b1..b4=Hz,dB,octaves   one EQ band
//   time=3/16 or 1/8D,1/4T delay time (left,right)
// Randomizer templates:  n=C..B  o=-1,0,+1,+2,+3  f=slide accent vibrato tie  a=note,slide,accent,vibrato,octave
//
//   #kind
//   @Name|Group/Tag|Group/Tag ...

static const char* const unitPresetText = R"(
#calibration
@Centre Line|Character/Neutral
tcut=.5 tbass=.55 taenv=.5 taamp=.5 tc13=.5 tscale=.5 tpw=.5 tclick=1 tnoise=.12 tdrift=.2
@Back From Service|Character/Neutral|Character/Clean
tcut=.5 tbass=.5 taenv=.5 taamp=.5 tc13=.5 tscale=.5 tpw=.5 tclick=0 tnoise=0 tdrift=0
@Forty Years Old|Character/Worn
tcut=.44 tbass=.66 taenv=.55 taamp=.46 tc13=.62 tscale=.485 tpw=.57 tclick=1 tnoise=.35 tdrift=.6
@Dried Capacitors|Character/Worn|Character/Thin
tcut=.53 tbass=.82 taenv=.5 taamp=.5 tc13=.3 tscale=.49 tpw=.45 tclick=1 tnoise=.28 tdrift=.45
@Hot Accent|Accent/Strong
tcut=.5 tbass=.5 taenv=.74 taamp=.7 tc13=.5 tscale=.5 tpw=.5 tclick=1 tnoise=.12 tdrift=.2
@Polite Accent|Accent/Soft
tcut=.5 tbass=.5 taenv=.32 taamp=.3 tc13=.45 tscale=.5 tpw=.5 tclick=0 tnoise=.05 tdrift=.15
@Long Wow|Accent/Strong|Accent/Slow
tcut=.48 tbass=.52 taenv=.62 taamp=.5 tc13=.86 tscale=.5 tpw=.5 tclick=1 tnoise=.1 tdrift=.2
@Snappy Wow|Accent/Fast
tcut=.5 tbass=.55 taenv=.6 taamp=.55 tc13=.14 tscale=.5 tpw=.5 tclick=1 tnoise=.1 tdrift=.2
@Bright Unit|Character/Bright
tcut=.72 tbass=.6 taenv=.5 taamp=.5 tc13=.5 tscale=.5 tpw=.44 tclick=1 tnoise=.12 tdrift=.2
@Dark Unit|Character/Dark
tcut=.28 tbass=.45 taenv=.5 taamp=.5 tc13=.55 tscale=.5 tpw=.55 tclick=0 tnoise=.08 tdrift=.2
@Full Bass Mod|Character/Deep
tcut=.48 tbass=.08 taenv=.5 taamp=.5 tc13=.5 tscale=.5 tpw=.5 tclick=0 tnoise=.05 tdrift=.1
@Hollow Square|Wave/Square
tcut=.5 tbass=.5 taenv=.5 taamp=.5 tc13=.5 tscale=.5 tpw=.34 tclick=1 tnoise=.1 tdrift=.2
@Nasal Square|Wave/Square|Character/Thin
tcut=.55 tbass=.7 taenv=.52 taamp=.5 tc13=.45 tscale=.5 tpw=.86 tclick=1 tnoise=.12 tdrift=.2
@Stretched Octaves|Character/Worn|Character/Detuned
tcut=.5 tbass=.55 taenv=.5 taamp=.5 tc13=.5 tscale=.68 tpw=.5 tclick=1 tnoise=.15 tdrift=.5
@Noisy Basement|Character/Worn
tcut=.46 tbass=.58 taenv=.56 taamp=.55 tc13=.6 tscale=.5 tpw=.53 tclick=1 tnoise=.85 tdrift=.4

#reverb
@Small Room|Space/Room
rpre=.1 esize=.2 ebri=.75 edif=.35 rsize=.15 rbri=.6 rdif=.6 rmod=.1 rel=.4 rdec=.18 rmix=.16
@Tiled Booth|Space/Room|Tone/Bright
rpre=.06 esize=.12 ebri=1 edif=.15 rsize=.08 rbri=.85 rdif=.45 rmod=.05 rel=.35 rdec=.22 rmix=.2
@Warehouse|Space/Hall
rpre=.3 esize=.7 ebri=.6 edif=.5 rsize=.75 rbri=.5 rdif=.7 rmod=.25 rel=.6 rdec=.5 rmix=.24
@Concrete Hall|Space/Hall|Tone/Dark
rpre=.35 esize=.85 ebri=.45 edif=.6 rsize=.85 rbri=.35 rdif=.75 rmod=.2 rel=.7 rdec=.58 rmix=.28
@Cathedral|Space/Huge
rpre=.45 esize=.95 ebri=.55 edif=.7 rsize=1 rbri=.45 rdif=.85 rmod=.35 rel=.85 rdec=.78 rmix=.36
@Plate Shine|Space/Plate|Tone/Bright
rpre=.12 esize=.3 ebri=1 edif=.9 rsize=.35 rbri=.9 rdif=1 rmod=.3 rel=.9 rdec=.42 rmix=.22
@Dark Plate|Space/Plate|Tone/Dark
rpre=.18 esize=.3 ebri=.4 edif=.9 rsize=.4 rbri=.3 rdif=1 rmod=.25 rel=.9 rdec=.46 rmix=.26
@Slap Walls|Space/Early
rpre=.2 esize=.9 ebri=.8 edif=0 rsize=.3 rbri=.5 rdif=.3 rmod=0 rel=.08 rdec=.15 rmix=.3
@Gated Box|Space/Early
rpre=.05 esize=.45 ebri=.9 edif=.8 rsize=.2 rbri=.7 rdif=.9 rmod=0 rel=.12 rdec=.05 rmix=.34
@Dub Chamber|Space/Room|Tone/Dark
rpre=.4 esize=.5 ebri=.35 edif=.6 rsize=.55 rbri=.25 rdif=.7 rmod=.4 rel=.75 rdec=.55 rmix=.32
@Swimming Notes|Space/Huge|Motion/Modulated
rpre=.3 esize=.6 ebri=.6 edif=.7 rsize=.7 rbri=.55 rdif=.8 rmod=1 rel=.9 rdec=.66 rmix=.4
@Endless|Space/Huge
rpre=.2 esize=.9 ebri=.5 edif=.9 rsize=.95 rbri=.4 rdif=1 rmod=.5 rel=1 rdec=.98 rmix=.45
@Barely There|Space/Room
rpre=.08 esize=.35 ebri=.6 edif=.4 rsize=.3 rbri=.5 rdif=.6 rmod=.1 rel=.5 rdec=.25 rmix=.08

#eq
@Flat|Use/Neutral
b1=80,0,1.5 b2=400,0,1.5 b3=2000,0,1.5 b4=8000,0,1.5 eqsh=0
@Kick Space|Use/Bass
b1=55,-7,1.2 b2=180,2,1.5 b3=2200,1,1.5 b4=9000,0,1.5 eqsh=0
@More Body|Use/Bass
b1=90,4.5,1.6 b2=320,-2,1.4 b3=2400,1,1.5 b4=9000,0,1.5 eqsh=0
@Low Shelf Lift|Use/Bass
b1=110,5,1.5 b2=400,-1.5,1.5 b3=2000,0,1.5 b4=8000,0,1.5 eqsh=1
@Nasal Push|Use/Character
b1=120,-3,1.5 b2=900,7,.9 b3=1700,3,1 b4=7000,-4,1.8 eqsh=0
@Telephone|Use/Character
b1=100,-20,3 b2=800,6,1.4 b3=2000,5,1.2 b4=9000,-20,3 eqsh=0
@Air And Bite|Use/Brighten
b1=70,0,1.5 b2=420,-2.5,1.3 b3=3200,4,1.4 b4=10500,5,1.8 eqsh=0
@Tame The Squeal|Use/Repair
b1=80,0,1.5 b2=500,0,1.5 b3=2600,-6,1 b4=5200,-4,1.6 eqsh=0
@Mud Out|Use/Repair
b1=70,1,1.5 b2=300,-6,1.2 b3=1500,1.5,1.5 b4=8000,1,1.5 eqsh=0
@Scooped|Use/Character
b1=80,4,1.5 b2=650,-8,1.8 b3=1400,-3,1.2 b4=6500,4,1.8 eqsh=0
@Dark Room|Use/Darken
b1=90,2,1.5 b2=400,1,1.5 b3=3000,-5,1.8 b4=9000,-12,2.5 eqsh=1
@Radio Rave|Use/Character
b1=60,-10,2 b2=250,-3,1.5 b3=1800,6,1.2 b4=4500,4,1.2 eqsh=0

#delay
@Dotted Classic|Time/Synced|Use/Acid
sync=1 time=3/16 dfb=.42 dtype=LP dfc=3000 dreso=.1 dspr=.7 dwet=.22
@Straight Eighth|Time/Synced
sync=1 time=1/8 dfb=.35 dtype=LP dfc=4500 dreso=.05 dspr=.5 dwet=.2
@Quarter Note Dub|Time/Synced|Use/Dub
sync=1 time=1/4 dfb=.66 dtype=BP dfc=900 dreso=.25 dspr=.6 dwet=.34
@Three Against Four|Time/Synced|Use/Polyrhythm
sync=1 time=3/16,1/4 dfb=.5 dtype=LP dfc=3500 dreso=.1 dspr=.4 dwet=.28
@Triplet Bounce|Time/Synced|Use/Polyrhythm
sync=1 time=1/8T,1/4T dfb=.46 dtype=HP dfc=350 dreso=.1 dspr=.8 dwet=.26
@Five Sixteenths|Time/Synced|Use/Polyrhythm
sync=1 time=5/16,3/16 dfb=.5 dtype=LP dfc=2600 dreso=.2 dspr=.3 dwet=.3
@One Bar Memory|Time/Long
sync=1 time=1/1 dfb=.4 dtype=LP dfc=2200 dreso=.1 dspr=.2 dwet=.3
@Two Bar Loop|Time/Long
sync=1 time=2/1 dfb=.72 dtype=LP dfc=3800 dreso=0 dspr=0 dwet=.38
@Screaming Feedback|Use/Effect
sync=1 time=1/8D dfb=.95 dtype=BP dfc=1400 dreso=.75 dspr=1 dwet=.32
@Slapback|Time/Free
sync=0 dtime=.5 dfb=.1 dtype=LP dfc=5000 dreso=0 dspr=.2 dwet=.26
@Metal Tube|Time/Free|Use/Effect
sync=0 dtime=.02 dfb=.82 dtype=Off dfc=6000 dreso=0 dspr=.3 dwet=.3
@Wide Doubler|Time/Free
sync=0 dtime=.18 dfb=0 dtype=Off dfc=8000 dreso=0 dspr=1 dwet=.3
@Thin Echoes|Time/Synced
sync=1 time=3/16,1/8 dfb=.55 dtype=HP dfc=1100 dreso=.3 dspr=.9 dwet=.24

#chorus
@Gentle Width|Depth/Subtle
coff=.2 cmode=.5 chp=.35 cvol=.5 cdep=.25 crate=.3 cspa=.9 cmix=.3
@Two Voices|Depth/Medium
coff=.3 cmode=1 chp=.3 cvol=.5 cdep=.4 crate=.42 cspa=.8 cmix=.42
@Single Line|Depth/Medium
coff=.25 cmode=0 chp=.25 cvol=.5 cdep=.45 crate=.45 cspa=.6 cmix=.42
@Seasick|Depth/Extreme
coff=.45 cmode=.8 chp=.2 cvol=.5 cdep=1 crate=.52 cspa=1 cmix=.5
@Slow Drift|Depth/Medium|Motion/Slow
coff=.4 cmode=.7 chp=.3 cvol=.5 cdep=.7 crate=.12 cspa=1 cmix=.45
@Leslie-ish|Depth/Medium|Motion/Fast
coff=.1 cmode=.3 chp=.4 cvol=.5 cdep=.3 crate=.88 cspa=1 cmix=.45
@Flange Edge|Depth/Extreme|Motion/Slow
coff=0 cmode=0 chp=.1 cvol=.48 cdep=.14 crate=.15 cspa=.5 cmix=.5
@Top Only|Depth/Subtle
coff=.25 cmode=.8 chp=.85 cvol=.5 cdep=.5 crate=.4 cspa=1 cmix=.5
@Thick Lead|Depth/Medium
coff=.55 cmode=1 chp=.4 cvol=.53 cdep=.5 crate=.38 cspa=.9 cmix=.48

#limiter
@Safety Net|Use/Protect
lthr=.1275 lrat=.8 latt=.3 lrel=.45 lknee=.4 lgain=.12 lclip=1
@Transparent|Use/Protect
lthr=.06 lrat=.7 latt=.45 lrel=.5 lknee=.7 lgain=.05 lclip=0
@Brick Wall|Use/Loud
lthr=.2 lrat=1 latt=0 lrel=.3 lknee=0 lgain=.35 lclip=1
@Glue|Use/Compress
lthr=.3 lrat=.25 latt=.65 lrel=.6 lknee=.8 lgain=.22 lclip=0
@Even Notes|Use/Compress
lthr=.42 lrat=.45 latt=.35 lrel=.35 lknee=.5 lgain=.4 lclip=1
@Pumping|Use/Compress|Use/Effect
lthr=.5 lrat=.75 latt=.55 lrel=.8 lknee=.2 lgain=.5 lclip=1
@Clip It|Use/Loud|Use/Effect
lthr=0 lrat=0 latt=.3 lrel=.4 lknee=.4 lgain=.55 lclip=1
@Keep The Accents|Use/Compress
lthr=.3 lrat=.4 latt=.85 lrel=.4 lknee=.6 lgain=.25 lclip=1

#randomizer
@Scale - Minor|Notes/Scale
n=101101011010 o=01100 f=sa a=.75,.25,.3,0,.3
@Scale - Phrygian|Notes/Scale
n=110101011010 o=01100 f=sa a=.75,.25,.3,0,.3
@Scale - Dorian|Notes/Scale
n=101101010110 o=01100 f=sa a=.75,.25,.3,0,.3
@Scale - Harmonic Minor|Notes/Scale
n=101101011001 o=01100 f=sa a=.75,.25,.3,0,.3
@Scale - Minor Pentatonic|Notes/Scale
n=100101010010 o=01100 f=sa a=.75,.25,.3,0,.3
@Scale - Blues|Notes/Scale
n=100101110010 o=01100 f=sa a=.75,.25,.3,0,.3
@Scale - Phrygian Dominant|Notes/Scale
n=110011011010 o=01100 f=sa a=.75,.25,.3,0,.3
@Scale - Locrian|Notes/Scale
n=110101101010 o=01100 f=sa a=.75,.25,.3,0,.3
@Scale - Major|Notes/Scale
n=101011010101 o=01100 f=sa a=.75,.25,.3,0,.3
@Scale - Mixolydian|Notes/Scale
n=101011010110 o=01100 f=sa a=.75,.25,.3,0,.3
@Scale - Chromatic|Notes/Scale
n=111111111111 o=01100 f=sa a=.75,.25,.3,0,.3
@Chord - Minor|Notes/Chord
n=100100010000 o=01100 f=sa a=.7,.25,.3,0,.4
@Chord - Minor 7|Notes/Chord
n=100100010010 o=01100 f=sa a=.7,.25,.3,0,.35
@Chord - Major|Notes/Chord
n=100010010000 o=01100 f=sa a=.7,.25,.3,0,.4
@Chord - Sus 4|Notes/Chord
n=100001010000 o=01100 f=sa a=.7,.25,.3,0,.4
@Root And Octaves|Notes/Root
n=100000000000 o=11100 f=sa a=.8,.3,.35,0,.5
@Root And Fifth|Notes/Root
n=100000010000 o=11100 f=sa a=.75,.25,.3,0,.45
@Dark Semitone|Notes/Root
n=110000000000 o=11100 f=sa a=.8,.3,.35,0,.4
@Busy Squelch|Density/Busy
n=100101010010 o=01100 f=sa a=1,.4,.45,0,.35
@Sparse Dub|Density/Sparse
n=100101010010 o=01100 f=sat a=.35,.3,.25,0,.3
@Five Octave Madness|Density/Busy
n=100101011010 o=11111 f=sav a=.9,.35,.4,.1,.75
@Sliding Bass|Density/Busy
n=101101010010 o=11000 f=sat a=.7,.6,.2,0,.4
@Accents Only|Parts/Attributes
n=000000000000 o=00000 f=a a=0,0,.35,0,0
@Slides Only|Parts/Attributes
n=000000000000 o=00000 f=s a=0,.3,0,0,0
@Octaves Only|Parts/Octaves
n=000000000000 o=01100 f= a=0,0,0,0,.4
@New Notes, Same Rhythm|Parts/Notes
n=101101011010 o=00000 f= a=1,0,0,0,0
)";
