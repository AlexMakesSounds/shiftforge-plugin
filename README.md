# ShiftForge (v0.4)

A pitch + frequency shifting effect for sound design: monsters, magic, sci-fi, UI, robots, weapons and vehicles.
Built with JUCE 8 (VST3, AU on macOS, Standalone).

## Signal flow

```
input ─(+ feedback)─► Pitch Shift ─► Frequency Shift ─► Echo line ─► wet ─► Mix ─► Output
                         ▲                                  │
                         └──────── tanh + DC block ◄────────┘   (the shifters sit INSIDE the feedback loop)
```

- **Pitch Shift** – two-tap crossfaded delay-line shifter (±24 st + fine, grain 10–200 ms). Gritty, characterful, zero latency.
- **Frequency Shift** – single-sideband (Hilbert) shifter, ±2000 Hz. Positive = every partial moves up by N Hz, so harmonics become inharmonic.
  *Stereo Spread* sends the left channel +N Hz and the right −N Hz.
- **Echo / Feedback** – because the shifters are inside the loop, every repeat is shifted again (shimmer, endless rise/fall).
- **Modulation** – 2 LFOs (sine, triangle, saw up/down, square, sample & hold, smooth random; 0.01–200 Hz) and an
  envelope follower, each routable to Pitch (±24 st) and Frequency (±2000 Hz).
- 11 starter presets (Monster Growl, Magic Shimmer, Laser Zap, Robot Voice, ...).

Notes: the pitch shifter's wet signal is not latency-compensated (it averages ~half a grain), so Mix < 100 % gives a slight
comb/phasing character -- usually desirable for design work, but print wet-only for tight layering.
Grain lengths that are not a whole number of the source's periods add sidebands at the grain rate (an inherent trait of this algorithm).

## Build

Requires CMake 3.22+ and a C++17 compiler. JUCE is downloaded automatically.

```
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release -DSF_COPY_AFTER_BUILD=ON
cmake --build build --config Release
```

`SF_COPY_AFTER_BUILD=ON` copies the VST3 into your system plugin folder. Otherwise find it in
`build/ShiftForge_artefacts/Release/VST3/`.

**No compiler?** Push this folder to a GitHub repository; the included workflow (`.github/workflows/build.yml`)
builds Windows and macOS binaries and attaches them as downloadable artifacts under the Actions tab.
Unsigned macOS plugins may need: `xattr -cr ShiftForge.vst3` after download.

## DSP tests (no JUCE needed)

```
g++ -std=c++17 -O2 -o dsp_test Tests/dsp_test.cpp && ./dsp_test && python3 Tests/analyze.py
```

Checks: freq shift lands exactly +/-N Hz (image rejection ~49 dB), pitch shift lands on target (+12/-12/+7 st), stereo spread, bypass
transparency, and feedback stability with all modulation at maximum.

## License note

JUCE is AGPLv3 or commercial. Fine for personal use; if you distribute the plugin you must either open-source it
under AGPLv3 or buy a JUCE license.

## Roadmap ideas

Formant shift, multiband shifting, tempo-synced LFOs, drawable curve envelope (Doppler / power-down),
MIDI-played pitch, a quantise-to-scale mode for UI sounds, oversampling around the frequency shifter, a nicer UI.


---

## v0.2 additions

- **Modulation matrix** -- LFO 1, LFO 2, LFO 3, the envelope follower and the curve envelope each have 3 routing slots:
  *Target* (any parameter with a target label), *Depth* (fraction of the target's full range) and *Polarity*:
  **Bipolar** swings +/- around the knob value, **Uni (+)** only pushes it up, **Uni (-)** only pushes it down.
  The direct "> Pitch" / "> Freq" knobs on LFO 1/2 and the envelope follower are kept as a separate, audio-rate route.
  Slots are evaluated at ~1.5 kHz; for fast pitch/frequency modulation (growls above ~25 Hz) use the direct routes.
- **On/off per section** (Pitch, Formant, Frequency, Echo, LFO 1-3, Envelope, Curve). A switched-off modulation source outputs 0,
  so its slots do nothing. **Bypass** in the Output section crossfades to the latency-aligned dry signal and is exposed to the host.
- **Width** 0-200 % (mid/side) in the Output section. 0 % = mono.
- **Formant shift** (spectral-envelope warp; adds ~2048 samples of latency, reported to the host) and a **drawable curve envelope**
  (loop or one-shot, triggered by input level or free-running) that can drive Pitch / Freq / Formant directly or any parameter through its slots.
- **Live displays** for every LFO, the envelope follower and the curve playhead.
- **MIDI learn** on every control: right-click a knob, menu or switch -> *MIDI Learn*, then move a knob/fader on your controller.
  Mappings are stored with the project. (The track needs MIDI input routed to the plugin; some hosts do not deliver MIDI to effects.)
- **UI scale** 100 / 125 / 150 / 175 / 200 % (also resizable by dragging the corner).
- **User presets**: *Save...* in the header writes a `.sfpreset` file; *Folder* opens the preset folder
  (macOS: `~/Library/Application Support/ShiftForge/Presets`, Windows: `%APPDATA%\ShiftForge\Presets`). Bypass and MIDI mappings are not part of a preset.

### Tests

```
g++ -std=c++17 -O2 -o dsp_test Tests/dsp_test.cpp && ./dsp_test && python3 Tests/analyze.py        # DSP only, no JUCE
cmake --build build --target sf_processor_test && ./build/sf_processor_test                       # the real processor (21 checks)
SF_SNAPSHOT=editor.png ./build/sf_processor_test                                                  # also renders the editor to a PNG
```


---

## v0.3 additions

### Re-orderable module chain
The five processing modules -- **Pitch Shift, Formant, Freq Shift, Delay, Filter Cut** -- can be put in any order. Click and hold a
module's **name** (the grip dots) and drag it left or right; the other boxes slide out of the way and the small number badge shows its
position. The **Output** box (Gain, Width, Mix, Bypass) always stays last. The order is saved with the project and with user presets.
Because the Delay's feedback loop wraps the whole chain, whatever sits before the Delay is re-processed on every repeat.
(The order switches instantly, so changing it while audio is playing can click once.)

### Modulation: drag sources onto knobs, rings show the result
- Every source header (**LFO 1, LFO 2, LFO 3, Envelope, Curve**) is a coloured chip. **Drag it onto any knob** to route it into the
  first free slot of that source (depth 35 %, bipolar -- adjust in the slot rows). While you drag, valid knobs glow.
- Knobs with modulation get a **ring in the source's colour**: the arc is the range the source can add (both sides for bipolar, one side
  for Uni +/-), the dot is the live position. The "> Pitch" / "> Freq" amount knobs on the sources show up on the Pitch / Freq Shift knobs too.
- Right-click a knob: *Modulate with* (menu alternative to dragging) and *Remove ... modulation*.
- **LFO 3 Delay** (0-5 s): after a retrigger -- a MIDI note-on, the transport starting, or the input starting after silence -- LFO 3 stays
  neutral for the delay time, then fades in from phase 0. At 0 ms LFO 3 free-runs as before.

### Modules
- **Every module has its own Mix** (Pitch, Formant, Freq Shift, Delay, Filter Cut); Output order is now Gain, Width, Mix.
- **Delay** (was Echo / Feedback): time mode **Msec / Note / Dotted / Triplet** with note values 1/1 ... 1/64 from the host tempo
  (120 bpm if the host gives none). Repeats stay on the grid even when the Formant stage (which has latency) sits before the Delay.
- **Formant**: shift +/-24 st. *Detail* is replaced by **Character**: 48 profiles in 8 categories x 6 -- Creatures (Ogre, Troll, Goblin, Demon,
  Dragon, Ghoul), Robots (Vocoder, Metal Tube, Android, Servo, Mech Suit, Tin Bot), Animals (Bird, Cat, Dog, Frog, Whale, Insect),
  Devices (Telephone, Radio, Walkie, Megaphone, Old TV, Tiny Speaker), Vehicles (Engine, Diesel, Motorbike, Jet, Helicopter, Train),
  Sci-Fi (Plasma, Force Field, Alien, Hologram, Warp Core, Laser), Spaces (Small Tube, Long Pipe, Bottle, Barrel, Tunnel, Cave),
  Materials (Metal Plate, Glass, Wood, Stone, Plastic, Ice). Profiles are zero-phase spectral colourings (resonances, tilt, band limits, combs) applied inside the
  formant FFT, so they add **no extra latency, no phase distortion** and cost almost nothing. The Character knob is the amount.
  **Grit** adds pre-emphasised, anti-aliased saturation (even + odd harmonics) and, above 50 %, bit / sample-rate crush.
  These are hand-built spectral shapes, not measured impulse responses -- tune by ear.
- **Filter Cut**: Low Cut and High Cut (20 Hz - 20 kHz), each with its own slope **12 / 24 / 36 / 48 / 72 / 96 dB/oct or Brickwall (192 dB/oct)**, plus Mix.

### Bypass, locks, randomiser
- **Bypass** greys out every module and source box and shows their On switches disengaged (the real settings are kept and come back when you leave bypass).
- **Padlock** on each module: locked modules (and their position in the chain) are not touched by **RANDOMISE**. The randomiser changes On states, all
  module parameters, character profiles and (with **Shuffle order** on) the order of the unlocked modules. It never touches the Output section,
  the modulation sources or the routing slots.

### Notes
- The plugin reports a fixed latency (2047 samples at 48 kHz, 4095 at 96 kHz) at all times; the dry path is aligned to it.
- Slot modulation runs at ~1.5 kHz control rate; use the direct "> Pitch" / "> Freq" knobs for fast growl-rate modulation.
- Fixed in this version: delay-time changes could leave the echo a few samples off the set time (float smoother stall).
- Old projects still load; the removed *Formant Detail* control is ignored. The v0.2 "Echo" parameters keep their ids.

### Tests

```
g++ -std=c++17 -O2 -o dsp_test Tests/dsp_test.cpp && ./dsp_test && python3 Tests/analyze.py        # DSP: 67 checks, no JUCE
cmake --build build --target sf_processor_test && ./build/sf_processor_test                       # real processor + editor: parameters, order, drag, randomiser, routing, bypass
SF_SNAPSHOT=editor.png ./build/sf_processor_test                                                  # also writes editor.png and editor_bypass.png
```
(Headless Linux needs `xvfb-run -a` in front of the processor test.)


---

## v0.4 additions

### Fixed: the Delay could be heard at 0 % Mix
In v0.3 the repeats were fed back into the *input* of the module chain, so with Feedback above 0 they reached the output on
their own, whatever the Delay's Mix said (switching the box off was the only way to silence them). Now the repeats travel
their own loop: delay output -> feedback -> their own copy of the modules that sit before the Delay -> back into the delay.
They are still re-processed on every repeat (shimmer, endless rise/fall work as before), but only the **Delay Mix** decides
how loud they are: 0 % is silent. Old projects with feedback may sound a little drier: v0.3 effectively added the
feedback amount on top of the Mix, so turn the Delay Mix up a touch if you miss it.

### Pitch Shift: +-36 semitones
The Pitch knob now goes from -36 to +36 st. Saved values load unchanged. Modulation slots on *Pitch: Pitch* (whose depth is a
fraction of the knob's range) are rescaled when an older project or preset is loaded, so they swing by the same number of
semitones as before. (Host automation lanes and MIDI-learn mappings on the Pitch knob are stored as 0..1 by the host, so
they cover the wider range now.)

### LFOs: tempo sync
Each LFO has a **Sync** menu (*Hz / Note / Dotted / Triplet*) and a note value (*8 Bars ... 1/64*). In Hz mode the Rate knob
sets the speed as before; in the note modes the speed follows the host tempo, and while the transport runs the LFO is locked
to the host's beat position (it lands on the same point of the bar every time you press play). LFO 3 is locked only when its
Delay and Spin are off (otherwise its retrigger decides the phase).

### LFO 3: Spin
New knob, -4 ... +4 octaves per second. After a retrigger (MIDI note, transport start, or sound after silence -- the same
triggers as LFO 3's Delay) the LFO **speeds up** (+) or **slows down** (-) continuously: turbines and engines spinning up, a
wobble that accelerates into a buzz, a power-down that winds to a stop. +1 doubles the speed every second. The rate stays
between 0.01 and 200 Hz; every new trigger starts again from the Rate knob. Try the presets *Turbine Spin-Up* and
*Power-Down Wobble*.

### Randomiser: LFOs and the envelope
RANDOMISE now also changes LFO 1, LFO 2, LFO 3 and the envelope follower, each with its own **padlock** in its header.
It stays in safe, musical ranges: rates 0.1-12 Hz (now and then a 12-40 Hz growl on LFO 1/2, then with a shallow pitch
depth), pitch swings of a few semitones (envelope up to +-6 st), frequency swings up to 150 Hz (envelope up to 400 Hz),
sensible attack / release / sensitivity, sometimes a tempo sync, an LFO 3 delay or spin. It never touches the routing slots,
the curve, or the Output section.

### Oversampling (OS menu in the Output box)
*Off / 2x / 4x / 8x*, for the two stages that create new frequencies:
- **Pitch Shift** -- shifting up reads the signal faster, which pushes high partials above the Nyquist frequency (half the
  sample rate). Without oversampling they fold back down as inharmonic, metallic "aliasing". The higher the shift, the more
  of the spectrum is affected (+12 st: everything above ~12 kHz at 48 kHz; +36 st: everything above ~3 kHz).
  2x makes shifts up to +12 st alias-free (and +24 st nearly so), 4x covers the whole +36 st range, 8x leaves headroom for
  modulation on top (LFOs / envelope can push the pitch to +48 st).
- **Grit** -- saturation adds harmonics that alias in the same way. The bit / sample-rate crush keeps its rate (that crunch
  is the effect), but oversampled it is smoother.

Not oversampled, because they do not need it: the **Freq Shifter** (it moves frequencies without adding any; content pushed
past Nyquist by a large positive shift is the top few kHz only, and a negative shift folding through 0 Hz is a property of
frequency shifting, not aliasing), the **Formant** stage (spectral), the **Filter Cut** and the **Delay**.

The resamplers are linear-phase half-band filters (flat to 0.45 x sample rate, ~87 dB image rejection). They add a little
latency, always reported to the host: 55 samples (2x), 61 (4x), 63 (8x) per oversampled stage (so 110 / 122 / 126 in all).
Every module's own dry path is delayed to match, so the module Mix knobs and Bypass stay perfectly aligned.
CPU: 2x roughly doubles the cost of Pitch Shift and Grit, 8x roughly 8x. New instances start at **2x**; projects from older
versions load with **Off**, so their pitch shifting and grit sound as before. Oversampling is a session setting: presets do not change it.
Changing it restarts the modules (one short gap) and the host re-aligns to the new latency.

### Safety limiter (LIMIT switch in the Output box)
A transparent look-ahead peak limiter at the very end: the output never goes above **-0.3 dBFS**, so it cannot clip.
1.5 ms look-ahead, ~80 ms release, stereo-linked; below the ceiling it does nothing at all. It is a safety net for wild
feedback / resonance moments, not a loudness tool. The switch lights orange while it is reducing the level.
Its look-ahead (72 samples at 48 kHz) is part of the latency whether it is on or off, so switching it never shifts the timing.
It works on sample peaks (inter-sample peaks can still be up to ~0.3 dB higher after conversion). Presets do not change it.

### Smaller window sizes
The Scale menu now has **50 %** and **75 %** (690 x 425 and 1035 x 638) as well as 100-200 %, and the window can be dragged
down to 50 %. On a 14" laptop 75 % is comfortable; 50 % is very compact (small text).

### Also
- Presets saved by v0.2 into `~/Library/ShiftForge/Presets` are listed again (v0.3 only looked in `~/Library/Application Support/ShiftForge/Presets`).
- Three new factory presets: *Turbine Spin-Up*, *Power-Down Wobble*, *Tempo Wobble 1/8*.
- Factory presets with modulation on Pitch were rescaled for the wider range (same sound).
- Fixed latency: formant stage (2047 samples at 48 kHz) + oversampling + limiter look-ahead (71 samples at 48 kHz).

### Tests
```
g++ -std=c++17 -O2 -o dsp_test Tests/dsp_test.cpp && ./dsp_test && python3 Tests/analyze.py        # DSP (+ oversampler / limiter / delay-mix checks in C++)
cmake --build build --target sf_processor_test && ./build/sf_processor_test                       # processor + editor, incl. the v0.4 features
```

## New look (UI Designer)

The window has a new design, made in `UI Designer/shiftforge-ui-designer.html` and saved in `UI Designer/shiftforge-design.json`:
Ocean colours with a yellow highlight, a Blanka logo with a gradient and an anvil emblem, Saira Condensed box titles, IBM Plex Sans text,
hardware-style knobs with tick marks, LED On/Off switches, hexagon order badges, bold padlocks, colour-dot source chips, small icons in
every title, a fine grain background and soft box shadows. The fonts are built into the plugin (`Fonts/`, licences in `Fonts/README.txt`),
so it looks the same on every computer. The LIMIT switch now lights yellow (the highlight colour) while it is limiting.
The drawing code lives in `Source/Theme.h/.cpp` and `Source/UiComponents.h`.

## v0.4.1

- **Name:** the plugin is now called **ShiftForge by AMS**, with **AMS** as the developer, as in "SLM by AMS". The internal plugin codes are unchanged, so existing projects still load it. Delete the old `ShiftForge.vst3` / `ShiftForge.component` from your plugin folders so the DAW doesn't list it twice.
- **Window size:** opens at **85 %** by default (new 85 % entry in the Scale menu). Before, the window often opened at 50 % because the saved size was overwritten when the window first appeared; projects saved before this fix open at 85 %.
- **Undo / Redo:** two arrow buttons next to the Scale menu, plus Cmd/Ctrl+Z and Cmd/Ctrl+Shift+Z (or Ctrl+Y) while the plugin window has focus. They cover everything changed in the window: knobs, switches, presets, Randomise, module order, modulation routing, the curve and MIDI-learn mappings (up to 100 steps). Automation from the DAW is not recorded. Loading a project starts a fresh history.
