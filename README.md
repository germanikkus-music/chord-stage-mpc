# Chord Stage for MPC

The MPC version of [Chord Stage](https://germanikkus-music.github.io/chord-stage). It's an instrument plugin for the MPC Live III (it also runs on 32-bit MPCs) that turns loose, "not-so-precise" fingering on a keyboard like the Akai MPK mini Plus II into the right chords, played with its own built-in sound.

- **Key + scale correction.** Wrong notes snap to the nearest note in the key (ties go down).
- **One key = one chord.** Each key plays the diatonic triad (or 7th) on its scale degree.
- **Progressions.** Pick one of 15 built-in progressions, filtered by the preset's style (Neo Soul & R&B, Lo-fi & Hip Hop, Trap & Minor…). The actual chords (`I V vi IV`) show under the name. **Sloppy** mode plays the progression's exact chord when you land near the next chord's root. **Lock** mode makes only that root key sound; every other key stays silent.
- **Song Form.** Plays the progression as a song: 1–8 repeats, then a step down or up, a double half-step lift, up a 4th, a bridge, or all of it (**Full Song**). In Lock, a recorded part can repeat the same keys and the chords change key.
- **Free Play.** Plays a song's own chords, one section (Verse, Chorus…) at a time, each from its own root key. Play them in any order; the screen shows which key plays which chord and marks the next one.
- **Smooth voicing.** Each chord takes the inversion closest to the last one, like the web app's voice leading.
- **Strum and Arp** follow the MPC tempo. While the transport plays, arp steps land on the MPC's grid.
- **Bass zone** on the far left (single notes, octaves or root + 5th), kept in key.
- **Sounds:** E.Piano (Rhodes-style), Pad, Strings, Organ, Piano (soft), Syn Keys, Wurli, Bell EP and Syn Pad, plus a synth bass for the bass zone and a light chorus.
- **Big Now / Next display.** The top half of the PLAY page shows the chord to play **next** in large type, with the chord you just played and the step beside it.
- **Your own MPC progressions.** Drop `.progression` files into the plugin's `Content/Progressions` folder and pick one with **Prog File**. Its chords play with the file's exact notes.

**Testing on the MPC:** [docs/Test-Script.md](docs/Test-Script.md) is a step-by-step checklist of every feature (also as a PDF: [docs/Chord-Stage-Test-Script.pdf](docs/Chord-Stage-Test-Script.pdf)).

**Full guide:** [HELP.md](HELP.md), with screenshots of every page, also as a PDF: [docs/Chord-Stage-Help.pdf](docs/Chord-Stage-Help.pdf). To rebuild the PDF after editing HELP.md, run `python3 docs/make_help_pdf.py`.

## Install

1. Put the MPC's SD card (or a USB drive) in your computer. Or, when the MPC shares its internal drive over the network, mount it on the Mac (it appears as `NVMe`) and copy straight onto it. Over the share, copy straight into `VST2 Plugins` (the share refuses to move folders, so copy-then-rename doesn't work). The `._` files Finder shows there are how macOS displays the share's file information; they aren't real files on the MPC. **Updating while the MPC is on:** first load an empty project (no Chord Stage track), or delete the old `VST/*.so` files before copying the new ones. Copying over the plugin file the MPC is running crashes it, and it then turns Enhancements off. Eject the share before you restart. After installing or updating, restart the MPC fully.
2. Make a folder called `VST2 Plugins` at the top of the card if it isn't there yet.
3. Copy the whole folder `build/Germanikkus - VST - Chord Stage` into `VST2 Plugins`. You get `VST2 Plugins/Germanikkus - VST - Chord Stage/`, which holds `plugin.json`, `version.xml`, `VST/` and `Plugin Skins/`.
4. Eject the card and put it in the MPC.
5. The MPC needs **MPC OS 3.10.1 or later** and **Preferences → Enhancements (Beta) → Enable Enhancements and External Plugin Support** turned on. Restart the MPC after you turn it on.
6. Make a **Plugin** track and choose **Germanikkus → Chord Stage** as its instrument. Set the track's MIDI input to your keyboard (or All).

## Playing it

The plugin is an instrument, so it plays its own sound. Plugins on the MPC can't send MIDI on to other tracks or programs. If you want the chords in another sound, record the plugin track's audio or resample it.

| Page | Top row | Next rows |
|---|---|---|
| **PLAY** | Big NEXT chord (with the preset's STYLE and the Song Form PART under it), with NOW, STEP and a **Restart** button beside it | Step · Progression · Prog File · Mode / Key · Scale · 7ths · Smooth |
| **SONG** | Song Form, with PART, STEP and NEXT beside it | Repeats, and a picture of the form |
| **FREE** | Section · RESTART, with NOW, NEXT, STEP and the song's BPM beside them | Prog File · Mode, and a keyboard with each key's chord |
| **CHORDS** | Split · Upper · Root Bass · Chord Oct | Bass Split · Bass Style · Bass Sound · Bass Level |
| **FEEL** | Strum · Strum Dir · Arp · Arp Rate | Arp Oct · Arp Gate · Arp Latch · Vel Sens |
| **SOUND** | Sound · Tone · Chorus · Volume | Attack · Decay · Sustain · Release |

- **Mode.** **Chords** means every key plays its key's chord. If a progression is loaded and you play its next chord (or the one after), Step moves on. **Sloppy** means a key whose note, or the in-key note it snaps to, is the root of the next (or next-but-one) progression chord plays that chord, including chords from outside the key such as the E major in the Andalusian progression. Any other key plays its own chord in the key. **Lock** means only the next chord's root key plays (that chord). Keys pressed within 150 ms after it count as the same hand and stay silent.
- **Near misses count.** In Sloppy and Lock, a key a half step from the next chord's root also plays it, so for `Abmin7` in F major, A, Ab and G all work. In Sloppy an exact hit wins over a near miss.
- **Step** shows where you are (`3/8`). Turn it to jump. The **Restart** button under NOW goes back to step 1 at any time. Pressing Play from the start of the sequence sends the progression back to step 1, and so does changing the Progression or the Key.
- **Split / Upper.** Keys at or above Split play the Upper zone: single notes in key (**Melody**) or chords. Off means the whole keyboard plays chords.
- **Bass Split.** Keys below it play bass notes in key, moved down so the zone sits in bass range. **Bass Sound** is the built-in synth bass, or **Main** for the chord sound.
- **Root Bass** adds the chord root under every chord. **Chord Oct** moves chords up or down by octaves.
- **Strum** rolls each chord with a note gap set as a tempo division (`1/32` at 120 BPM is about 62 ms). **Dir** is Up, Down or Alt (alternating).
- **Arp** plays the held chord one note at a time at **Arp Rate**. A low root holds underneath as a drone. **Latch** keeps the arp going after you let go, until the next chord.
- Sustain pedal (CC64), pitch bend (±2 semitones) and All Notes Off work.
- Note names follow the web app: MIDI 60 = **C4** (the MPC itself may label it C3).

### MPC progression files

Put `.progression` files (the MPC's own chord progression files, the same ones the web app imports) in this folder on the card. Make the last two folders yourself:

`VST2 Plugins/Germanikkus - VST - Chord Stage/Content/Progressions/`

- **Prog File** (bottom row of PLAY) picks one. It shows the file name, sorted A–Z, and **None** goes back to the Progression presets. While a file is picked, it replaces the Progression preset. Only files of the preset's **Style** show: a file's style comes from words in its name (`R&B 3`, `Lo-fi 2`, `Deep House 1`); names with none of them are **Other**. See HELP.md section 5 for the full table.
- Picking a file sets **Key** and **Scale** to the file's. A file with no scale ("Chromatic") gets Major or Minor, whichever fits more of its notes.
- Each chord plays the **exact notes in the file**: Smooth, Root Bass and 7ths don't change them, but Chord Oct, Strum and Arp still apply. Sloppy and Lock find the chord by the root in its name, so `G#/C` plays from an Ab key. Names are respelled for the key, so in Eb, `D#maj7` shows as `Ebmaj7`.
- Files are read when the plugin loads. After adding or removing files, reload the plugin (or the project) to see them.
- A project remembers the file by name. If you remove that file, the project falls back to None.
- Up to 100 files of up to 256 chords each. Step jumps only reach the first 32 chords; longer files still play all the way through and show `45/78` on Step.

### MIDI chord clips → progression files

`tools/midi2progression.py` turns MIDI chord clips (Splice packs and the like) into `.progression` files that Chord Stage and the MPC can read:

```bash
python3 tools/midi2progression.py ~/MPC/Splice_Genre_Progressions --out converted --show
```

- **Chords:** notes that start together make a chord.
- **Cleanup:** two-note fills are skipped, melody notes on top of a chord are dropped, repeated chords are kept once, and a loop played twice is kept once.
- **Arpeggios:** an arpeggio clip gets one chord per bar.
- **Key:** taken from the file name (`Trap 1 - A minor.mid` becomes `Trap 1` in A minor), or guessed from the notes; set it with `--key "A minor"`.
- **Check it:** `--show` prints each file's chords so you can check them before copying the files to the card.

### Song charts → Free Play songs

`tools/chart2progression.py` turns the chords of a chart, typed as text with named sections, into a song file:

```
title: My Song
key: D minor
tempo: 96
[Verse] Gm Am7 Dm/C Dm/B
[Chorus] Bbmaj7 Bb6 Am7 Dm
```

```bash
python3 tools/chart2progression.py my-song.txt
```

- **Voicings:** the slash or root note goes in the bass, and the other notes move as little as possible from chord to chord.
- **Tempo:** a number is used as it is. Words ("Fast Rock Beat") become an estimated BPM, and the script says so. It is saved as `chordStage.bpm`, which the web app uses to set its Beat; the plugin shows it as **SONG BPM**, because a plugin can't change the MPC's tempo.
- **A file is a song** when its chords have `section` names. Keep songs from published sheet music out of the repo.

### Presets and the Sounds tile

Chord Stage has a tile in the MPC's **Sounds → Plugins** grid and an icon on the **Track Edit** button, like the MPC's own instruments. The art is drawn by `skin/make_tile_art.py`, and the SDK's `make_tile.py` turns it into `browser_images/`.

Its 19 presets are MPC preset files (`Presets/*.xpl`), made at build time from `presets/presets.json`, in three folders:
- **Keys:** EP Chords (the default), Sloppy Pop, Neo Soul Lock, Blues Lock, Soft Piano, Wurli Soul, Bell Ballad, Gospel Organ, Lo-fi Keys, Trap Bells, Reggaeton Keys, Other Music, Free Play
- **Pads:** Pad Arp, Minor Pad, Syn Pad Lock, Strings Strum
- **Synth:** Synth Keys Arp, House Stabs

**Every preset sets a Style** (the `style` parameter). The style decides which progressions and files the Progression and Prog File dials offer, so "Neo Soul Lock" only offers Neo Soul & R&B material. The sound-only presets use **All**. In `presets.json`, `prog` is the progression's position *within the style's list* (0 = None), not its position in the full list; the styles' lists are `kProgPresets` in `src/theory.h`, and the test checks the main ones.

Confirmed on an MPC Live III (MPC OS 3.10.x): the factory presets and the tile show up after a **full restart** of the MPC; a plugin rescan alone kept the old, empty list. Presets you save on the MPC go in `MPC Documents/Plugin Presets/Instruments/Germanikkus - VST - Chord Stage/` (the User bank).

To change or add one, edit `presets/presets.json` (values by parameter id) and rebuild. `python3 ../mpc-plugin-builder-sdk/tools/presets.py check .` checks them.

### Progressions

| Name | Chords (numerals counted from the major scale) |
|---|---|
| Pop | I V vi IV |
| Doo-Wop | I vi IV V |
| Sad Pop | vi IV I V |
| Canon | I V vi iii IV I IV V |
| Jazz ii-V | ii7 V7 Imaj7 Imaj7 |
| Turnaround | Imaj7 vi7 ii7 V7 |
| Neo Soul | IVmaj7 iii7 ii7 Imaj7 |
| R&B 9ths | ii9 V9 Imaj9 vi9 |
| Royal Road | IVmaj7 V7 iii7 vi7 |
| Gospel | I I7 IV iv I vi ii7 V7 |
| Blues 12 | I7 ×4, IV7 ×2, I7 ×2, V7 IV7 I7 V7 |
| Minor Pop | i bVI bIII bVII |
| Andalusian | i bVII bVI V |
| Dark Minor | i iv bVI V |
| Rock bVII | I bVII IV I |

Plain numerals (no 7 or 9) become 7th chords when **7ths** is on and the chord belongs to the key. Pick Key and Scale yourself; the minor progressions sound right with Scale set to Minor, though they play correctly in any scale.

## The screen (skin)

`ui.json` lays out the pages. The big Now / Next display on PLAY is added by `skin/make_skin.py`, because ui.json can't size text. That script writes `skins/`, which the build copies as is. After changing ui.json:

```bash
python3 skin/make_skin.py && python3 ../mpc-plugin-builder-sdk/tools/build.py .
```

## Build and test

The plugin builds with the [MPC Plugin SDK](https://github.com/inmusic-software/mpc-plugin-builder-sdk) 1.2, checked out next to this folder as `../mpc-plugin-builder-sdk`:

```bash
python3 ../mpc-plugin-builder-sdk/tools/build.py .
```

That builds `VST/chord-stage-arm32.so` and `VST/chord-stage-arm64.so` into `build/Germanikkus - VST - Chord Stage/`, plus a native copy for testing. Two tests:

```bash
../mpc-plugin-builder-sdk/.sdk-tools/host_sim build/native/chord-stage.dylib test --notes 60 --wav build/test.wav
```

```bash
test/run.sh
```

`test/run.sh` plays a scripted performance and writes `build/script.wav`. It covers Chords, Sloppy and Lock modes, Smooth voicing, the bass zone, strum timing, and arp steps on the grid while the transport plays. It also loads progression files from `test/fixture/Content/Progressions`, a stand-in for the card. It checks every chord's pitches in the audio and the Now / Next text, and plays every sound to check its level (`build/sounds.wav` is a demo of all nine), It also checks that each Style offers the right progressions and files. It plays every kind of Song Form too. It plays Free Play songs section by section. 238 checks in all.

## Honest notes

- **Now / Next refresh.** To get the MPC to redraw it, the plugin bumps the display parameters' values and tells the host they changed (`audioMasterAutomate`), at most every 30 ms and only when the text changes. On the MPC Live III the display updates as you play.
- **Not ported from the web app:** typing your own progressions (the MPC has no text entry), custom song forms with your own sections, the drum beat, loop recording, melody-over, the wind controller and MIDI out to other tracks.
- **No reverb**, to keep CPU low. Put the MPC's own reverb on the track.
- **CPU:** up to 16 voices. E.Piano, Piano, Wurli, Bell EP and Organ are table-lookup sines. Pad, Strings, Syn Keys and Syn Pad use 2–3 anti-aliased saws and a filter per voice, so they cost the most. In the simulator the plugin uses well under 1% of a desktop core; expect a few percent on the Live III.
- Parameter ids and order are fixed now that projects can be saved. New parameters will only be added at the end.

## License

MIT © Germanikkus. Built on the MPC Plugin SDK framework (MIT).
