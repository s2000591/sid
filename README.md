# SID-X 0.12.0

Open **7 SID-X → BITS** and enable SID-X. Raise RAM LEVEL and BIT MIX on the sounding part and try XOR, SPIN, MIRROR or WRAP. See [the command reference](docs/sid-x.md).

Independent experimental branch based on 0.7.0. See [SID-X design and host sync](docs/sid-x.md).

**0.7.0** adds a [keyboard pattern editor](docs/pattern.md) for up to nine independent voices on three SID chips, with optional per-chip MS-20 low-pass filters. Try Trio Loiste, 6 PATTERN, DEMO and F5.

A free SID (Commodore 64) synth plugin with **arpeggios you play from the keyboard**, the way C64 music did them:
hold a chord and the voice cycles through the notes at the 50 Hz screen rate. Only the pitch changes, so there's
no new attack on every step. That's the sound most SID plugins miss.

Sound: [reSIDfp](https://github.com/libsidplayfp/libresidfp), the accurate MOS 6581 / CSG 8580 emulation
(nonlinear 6581 filter, measured combined waveforms, the ADSR bug). On top of it sits a C64-style music routine:
arpeggios, wave tables, pulse sweeps and vibrato, run 50 times a second.

Windows VST3 and standalone. By Attic Workshop.

## Playing

| Mode | What happens |
|---|---|
| **C64 ARP** (default) | One chip, three voices, like a C64. MIDI channel 1 → instrument 1 (hold a chord and it arpeggiates), channel 2 → instrument 2 (bass), channel 3 → instrument 3 (lead). |
| **C64 SPLIT** | Same, but on one channel: keys below the split note play instrument 2 (bass), keys above it play the arpeggio. |
| **POLY 3-12** | Normal polyphonic synth on 1-4 chips (3-12 voices). Chords play as chords. |

In every mode, MIDI channel 4 can play **digis** (see below), and *Chip output: 2SID stereo* adds a second chip:
in ARP and SPLIT both chips play the same part slightly detuned, left and right; in POLY chords spread across the chips.

The sustain pedal works everywhere. Velocity does nothing by default, like on the C64, but each instrument can send it to
sustain level or the filter envelope.

**Arpeggio modes:** *Held notes* = every held key is in the arpeggio. *Chord* = one key plays a chord you write as intervals
(`0 4 7`, `0 3 7 10 12`) or in tracker shorthand: `J47` (major) and `J37` (minor) from Impulse Tracker, `0A47` from Renoise,
`047` from ProTracker. **Speed:** 1 frame (50 steps a second, the classic), 2, 3 … frames, or note values synced to the host tempo.

## Wave table

The table runs 50 times a second (Table speed slows it down). Each step is wave letters + pitch:

- `T S P N` = triangle, saw, pulse, noise (combine them: `PS`), `R` = ring mod, `Y` = sync, `*` = the WAVEFORM buttons,
  `0` = silent, `-` = gate off
- `+n` / `-n` = semitones from the played note, `=n` = fixed MIDI note (drums), `xN` = hold for N steps
- `|` = loop start; without it the last step stays

Examples: kick `N=84 P=50 P=45 P=41 P=38 P=36`, the classic lead attack `N+24 |*`, table arpeggio `|*+0 *+4 *+7`.
The buttons under the table insert these.

## Filter table

Moves the chip's filter while a note plays (the voice needs FILTER on), by default at the wave table speed.
It starts from the Cutoff knob. Steps: `L B H` = low/band/high pass (combine them: `LB`), `=n` sets the cutoff (0–2047),
`+n` / `-n` moves it every tick (`xN` makes a sweep), `Rn` = resonance 0–15, `|` = loop start.

Examples: sweep down `L=1900 -90x6 -25x20 |=380`, wah `LB=400 |+40x18 -40x18`, zap `L=2000 -180x6 =700`.
Half of the classic composers analysed (Tel, Hülsbeck, Follin, Rowlands, Ouwehand, Laxity) move the cutoff almost
constantly: see `docs/sid-analyysi.md`.

## Tracker (0.6.0)

Choose Trio: Loiste, open **5 TRACKER**, load Katkos and hold a chord.
The five drum lanes borrow SID voices while the musical tables keep running.
LOCK LEAD protects the third part. PLAY runs the beat independently of keys.
Three FX lanes control glide, vibrato, retrigger, pitch drops, fades and upward slides.
Use ARP or SPLIT. The beat follows host tempo and starts locally.
[Voice allocation, MIDI notes and demo scores](docs/rytmi.md).

## Instrument Desk (0.5.0)

Choose **Desk: Lyhty**, hold a key on MIDI channel 1, then open **Instrument Desk** in the
table section. Click a step to edit its text above. Double-click to move or clear the loop.
Try `|0 7 12x2 -5` in ARP. Each number transposes the current note by that many semitones.
ARP speed follows frames or host tempo. TABLE sets wave speed. PULSE and FILTER follow it on Link or use their own 1–8 frames per step.
Clear ARP to return to the original pitch. [Design and listening notes](docs/instrumenttipoyta.md).

## Trio bank (0.4.2)

Try *Trio: Loiste*, *Kide*, *Kajo 2SID* and *Kipina 6581*. Hold chords on MIDI channel 1,
play bass on channel 2 and melody on channel 3. Kajo follows the order in which you press
the keys. See [settings and demo scores](docs/triot.md).

## Pulse table and PWM leads

**Try the seven presets starting with PWM: Mouru on MIDI channel 1.** Hold one key for a few seconds. *PWM: Mouru* opens fast
and bends into pitch. *Ilves* adds a moving 6581 filter, *Yosumu* takes a slower sweep, and *Kaksoset*
uses two 8580s. *Vaski*, *Huilu* and *Routa* cover saw, triangle and pulse bass. These use C64 ARP with
the instrument's arpeggiator off. Echo and added dirt are off too.

- **TRI VIB** switches from a sine in semitones to a triangle in SID frequency units.
- **PW MIR** mirrors the second chip's pulse width around 50% in 2SID stereo (ARP and SPLIT only).

See [design notes and measurements](docs/pwm-mouru.md) for details.

The moaning C64 lead is a pulse wave whose width opens quickly at the start of each note and then drifts slowly.
PULSE WIDTH does the slow part (Sweep, Min, Max). The pulse table does the opening: `=n` sets the width (0–4095,
2048 = square), `+n` / `-n` moves it every tick, `xN` repeats, `|` = loop start. It starts from the Width knob, and
without a loop the Sweep knobs carry on from where the table ends.

- Jeroen Tel (Cybernoid): Width 37.5 %, table `+192x2 +160x2 +80x12`, then Sweep 16 between 37.5 and 81 %.
- *New note: Keep running* lets the width carry on from note to note instead of restarting (Rob Hubbard).
- *Scoop* starts every attack a few semitones off and slides to the note (Tel: −2).

The `NEW … (style)` presets are built from register logs of the original tunes and follow their pulse width
frame for frame: see "PWM-leadit" in `docs/sid-analyysi.md`.

Under each table its steps are shown as boxes: the playing step lights up, and clicking a box selects that step in the text.

## Digis

The DIGI tab plays samples the way C64 games did: by writing the chip's 4-bit volume register (`$D418`) thousands of times a
second. The samples run through the emulated chip, so they also shake the volume of the three voices.

- Turn it on with *Play from*: MIDI channel 4, or channel 4 plus the keys C2-G2 on any channel.
- Eight slots with built-in drums. Drop your own files on them (WAV, AIFF, FLAC, OGG, MP3; first 4 seconds). They are saved in the project.
- *Rate* 4-8 kHz is typical C64. The 8580 chip plays digis quietly; *8580 DIGIBOOST* is the classic fix.

## After the chip

Two filters from the Attic Workshop library (Moog, MS-20, SEM, 303-style and more) in series, a ping-pong echo and an output limiter.
All of it can be switched off for the plain chip.

## Windows x64 installation and updates

Use the **SID-X-Windows** Actions artifact from `kehitys/sid-x-kellot`. Only main can
publish releases. For a release, match the tag `sid-x-v<version>` and the exact asset
`SID-X-v<version>-Windows.zip`. Updaters must select the product explicitly, since
both products share a repository. Never fall back to the latest Sid build.

1. Close the host and standalone app. Back up your projects and current binaries.
2. Keep the original **Sid** (`Sid1`) installed. Leave its `Sid.vst3` and `Sid.exe` alone.
   If upgrading an earlier **Sid X** (`Sdx9`) also called `Sid.vst3`, move only that
   old experimental bundle outside all scan paths. Check the audio class in
   `Contents/Resources/moduleinfo.json` if unsure. SID-X uses
   `ABCDEF019182FAEB53326B3553647839`. Avoid two copies of that class.
3. Copy the entire `SID-X.vst3` folder into `%CommonProgramFiles%\VST3`.
   Put `SID-X.exe` in your application folder. Rescan and open a project copy.
   Check its patch and automation before saving. Hosts that remember a file path
   may need manual relinking. Keep the backup for rollback.
4. To retain old standalone settings, before first launch copy
   `%APPDATA%\Sid X\Sid X.settings` to `%APPDATA%\SID-X\SID-X.settings`
   if the source exists and the destination does not. Create the folder if needed.

## Building

```
git clone --recursive --branch kehitys/sid-x-kellot https://github.com/s2000591/sid
cd sid
cmake -B build -A x64
cmake --build build --config Release
```

Render test (plays every preset, writes demo WAVs and screenshots): `-DSD_BUILD_TESTS=ON`, then `RenderTest render`.

## Licence and credits

Sid is free software under the **GNU Affero General Public License v3** (see `LICENSE`).

- reSIDfp / libresidfp: Dag Lem, Antti Lankila, Leandro Nini and contributors, GPL v2 or later (`lib/residfp`)
- [JUCE](https://juce.com) under its AGPLv3 licence
- Filters and effects: the Attic Workshop library (`lib/kirjasto`), used here under the AGPLv3
- Fonts: IBM Plex Mono and VT323, SIL Open Font License (`Resources/`)

For the isolated lead and state checks, use `RenderTest --lead-test`. It writes no audio files.
