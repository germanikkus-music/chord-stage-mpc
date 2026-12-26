# Chord Stage Test Script

A step-by-step check of everything Chord Stage does, on the MPC with your keyboard. Work through the sections in order: each one starts from a known setup. Tick **OK** when the result matches, and for anything that doesn't, note the test number (like **C4**) and take a screenshot.

This script is for version 2.1. Allow about an hour for all of it. Sections A–D cover the core, and you can stop there for a quick check.

**Written for the PopuPiano** (two octaves). Where a test says "press D", any D works. The split tests (F and G) don't assume note numbers: you turn the split until it lands inside your two octaves. Tests that need a sustain pedal, pitch bend or touch-sensitive keys say to skip them if the PopuPiano doesn't have that.

**Note names.** Chord Stage calls middle C **C4**; the MPC may call it C3.

**Starting point for every section:** load the preset **Keys → EP Chords** (Preset menu at the top), unless the section says otherwise. That resets everything: Key C, Scale Major, Mode Chords, Progression None, Smooth On, 7ths Off, Root Bass On, Split and Bass Split Off, Strum and Arp Off, sound E.Piano, STYLE **All** (bottom of the NEXT panel), so Progression and Prog File offer everything.

## A. Install and the MPC side

| # | Do | You should see or hear | OK |
|---|---|---|---|
| A1 | Start the MPC. | No "recovered from internal error" message. Preferences → Enhancements (Beta) still has Enhancements and External Plugin Support on. | ☐ |
| A2 | Press **Sounds** (or Browse) → **Plugins**. | A violet **Chord Stage** tile with a picture. | ☐ |
| A3 | Tap the tile. | The preset list, in folders **Keys** (12), **Pads** (4) and **Synth** (2). | ☐ |
| A4 | Load **Keys → EP Chords** on a track. Open **Track Edit**. | The Chord Stage icon on the Track Edit button. | ☐ |
| A5 | Open the plugin screen. | Five tabs along the bottom: PLAY, SONG, CHORDS, FEEL, SOUND. Violet background, every control labelled. | ☐ |
| A6 | Play any key. | Sound. If there's none: the track's MIDI input should be your keyboard or All. | ☐ |

## B. Chords mode (one key = one chord)

Setup: EP Chords. Turn **Smooth Off** for B1–B9 so each chord plays in root position.

| # | Do | You should see or hear | OK |
|---|---|---|---|
| B1 | Press **C**. | A C major chord. NOW **C**, NEXT **F** (a suggestion). | ☐ |
| B2 | Press **D**. | D minor. NOW **Dm**, NEXT **G**. | ☐ |
| B3 | Press **E**. | NOW **Em**, NEXT **Am**. | ☐ |
| B4 | Press **F**, then **G**. | NOW **F** (NEXT **G**), then NOW **G** (NEXT **C**). | ☐ |
| B5 | Press **A**, then **B**. | NOW **Am** (NEXT **F**), then NOW **Bdim** (NEXT **C**). | ☐ |
| B6 | Press **C#** (a wrong note). | It snaps down to C: plays **C**. | ☐ |
| B7 | Press **F#**, then **A#**. | F# plays **F**; A# plays **Am** (ties snap down). | ☐ |
| B8 | Turn **7ths On**. Press C, D, G, B. | **Cmaj7**, **Dm7**, **G7**, **Bm7b5**: four-note chords. | ☐ |
| B9 | 7ths Off. Hold a chord, press another, and listen for a low note. | Each chord has a low root under it (Root Bass is On). | ☐ |
| B10 | Turn **Smooth On**. Play C, F, G, C slowly. | The chords stay in about the same place on the keyboard (inversions) instead of jumping up and down. Compare with Smooth Off. | ☐ |
| B11 | Change **Key** to **G**. Press G, then A. | **G**, then **Am**. The chords follow the new key. | ☐ |
| B12 | Key back to C. Change **Scale** to **Minor**, press C, D, E. | **Cm**, **Ddim**, **Eb** (C minor's chords). Scale back to Major. | ☐ |

## C. Progressions, Step and Restart

Setup: EP Chords, then **Progression: Pop** (C G Am F). Mode stays **Chords**.

| # | Do | You should see or hear | OK |
|---|---|---|---|
| C1 | Look at the display. | NEXT **C**, STEP **1/4**, the Step knob **1/4**. | ☐ |
| C2 | Press **C**. | Plays C. STEP **2/4**, NEXT **G**. | ☐ |
| C3 | Press **E** (not the next chord). | Plays **Em**; the progression waits (still NEXT **G**, STEP **2/4**). | ☐ |
| C4 | Press **G**, then **A**. | STEP moves to **3/4** then **4/4**; NEXT **Am** then **F**. | ☐ |
| C5 | Press **F**. | Wraps around: STEP **1/4**, NEXT **C**. | ☐ |
| C6 | Turn the **Step** knob to **3**. | STEP **3/4**, NEXT **Am**. | ☐ |
| C7 | Tap **RESTART**. | STEP **1/4**, NOW **-**, NEXT **C**. The button flashes and comes back up. | ☐ |
| C8 | Play C and G, then change **Key** to D. | STEP goes back to **1/4**, NEXT **D**. Key back to C. | ☐ |
| C9 | Change **Progression** to **Jazz ii-V**. | STEP **1/4**, NEXT **Dm7** (the progression's own 7ths, even with 7ths Off). | ☐ |
| C10 | Try a few more: **Canon** (8 steps), **Blues 12** (12 steps), **Andalusian**. | STEP shows **1/8**, **1/12**, **1/4**. | ☐ |
| C11 | **Transport:** make a sequence, play C and G so STEP is 3/4, then press **Play Start** (play from the top). | STEP goes back to **1/4**. | ☐ |
| C12 | Turn **Progression** through a few and read the purple line under it. | The actual chords: Pop **I V vi IV**, Neo Soul **IVmaj7 iii7 ii7 Imaj7**, Blues 12 **I7 IV7 I7 V7 IV7 I7 V7**. None shows **-**. The line changes with the name and doesn't touch the Scale dial. | ☐ |
| C13 | Pick any **Prog File** and read the purple line under it. | The file's first chords by name, ending in **..** if there are more. Set Prog File back to None. | ☐ |
| C14 | Watch **STEP** while you turn Progression from **Pop** to **Canon** to **Blues 12**, then pick a Prog File. | STEP and the Step knob change straight away: **1/4**, **1/8**, **1/12**, then the file's own count. (Before 1.9.1 the old count stayed until you played a chord.) | ☐ |

## D. Sloppy and Lock modes, near misses

Setup: EP Chords, **Progression: Pop**, **Mode: Sloppy**.

| # | Do | You should see or hear | OK |
|---|---|---|---|
| D1 | Press **C**. | Plays C, NEXT **G**. | ☐ |
| D2 | Press **D** (not next). | Plays **Dm** in the key; the progression waits (NEXT still **G**). | ☐ |
| D3 | Press **A** (skipping G). | Sloppy looks two ahead: plays **Am**, NEXT **F**. | ☐ |
| D4 | NEXT is F: press **F#**. | A near miss still counts: plays **F**, NEXT **C**. | ☐ |
| D5 | Change Key to **A**, Scale **Minor**, Progression **Andalusian** (Am G F E). Press A, G, F, then **E**. | The last chord is **E major** (not Em), taken from the progression. | ☐ |
| D6 | Key C, Scale Major, Progression **Jazz ii-V**, **Mode: Lock**. Press **C** while NEXT shows Dm7. | Silence: in Lock only the next chord's key plays. | ☐ |
| D7 | Press **D**. | **Dm7**, NEXT **G7**. | ☐ |
| D8 | Press **F#** (a half step below G). | Near miss: plays **G7**, NEXT **Cmaj7**. | ☐ |
| D9 | Press **C** and **E** together, like a whole hand landing. | Only **Cmaj7** sounds, once. The extra key is ignored. | ☐ |
| D10 | **Progression: None** with Mode still **Lock**. Play any keys. | Every key plays its chord, as in Chords mode (no progression to lock to). | ☐ |

## E. Progression files (Prog File)

Setup: EP Chords. Your progression files must be in `VST2 Plugins/Germanikkus - VST - Chord Stage/Content/Progressions/`.

| # | Do | You should see or hear | OK |
|---|---|---|---|
| E1 | Turn **Prog File**. | File names, A to Z, after **None**. | ☐ |
| E2 | Pick a file. | **Key** and **Scale** change to the file's. STEP shows **1/N** (N = the file's chord count). NEXT shows its first chord. | ☐ |
| E3 | Mode **Lock**, then press the key named by NEXT. | That chord plays with the file's exact notes. STEP moves on. | ☐ |
| E4 | Turn **Smooth**, **7ths** and **Root Bass** on and off and play the same step. | No change: file chords keep their exact notes. | ☐ |
| E5 | Turn **Chord Oct** to +1. | File chords move up an octave. Back to 0. | ☐ |
| E6 | Turn Prog File back to **None**. | The **Progression** setting is back in charge. | ☐ |
| E7 | Pick a file, save the project, load another project, then reload this one. | The same file is still picked (remembered by name). | ☐ |

**Styles.** Each preset's style decides what the Progression and Prog File dials offer. It shows at the bottom of the NEXT panel.

| # | Do | You should see | OK |
|---|---|---|---|
| E8 | Load **Keys → Neo Soul Lock**. | STYLE **Neo Soul & R&B**. Progression **Neo Soul**. | ☐ |
| E9 | Turn **Progression** all the way down, then up one step at a time. | None, Jazz ii-V, Turnaround, Neo Soul, R&B 9ths, then `- 5` and higher (past the end: nothing). | ☐ |
| E10 | Turn **Prog File** up from None. | Only Bb Blues Jazz, Big Soul, Jazzos, Neo Classy, Neo Funk, R&B 1–6 and Rnb Soul, then `Empty …`. No Lo-fi, Trap or Pop files. | ☐ |
| E11 | Load **Keys → Lo-fi Keys** and turn Prog File. | STYLE **Lo-fi & Hip Hop**. Only the Hip Hop and Lo-fi files. | ☐ |
| E12 | Load **Keys → Other Music** and turn Prog File. | STYLE **Other**. Only the files with no genre in their name: Aminty, Candy, Chordy, Chunk, Falla, Fluff, Glassy, Gooveen, Gymnopedie No 1, Izm, Low Cee, Maak, Matazz, Sugga, Tense, Zoon. Progression offers only None. | ☐ |
| E13 | Load **Keys → EP Chords** and turn Prog File. | STYLE **All**. All your files again. | ☐ |
| E14 | In Neo Soul Lock, pick **R&B 2**, save the project, load another project, then reload this one. | STYLE Neo Soul & R&B, Prog File R&B 2. | ☐ |
| E15 | Load **Keys → Gospel Organ** and turn Prog File. | STYLE **Blues & Gospel**. The four Bb Blues files, then eight Gospel files (2-5 in C, 2-5 in F, 2-5 in G, Blues 2-5-1, Run to 2, Run to 3, Walkdown, Walkup), then `Empty …`. | ☐ |
| E16 | Pick **Gospel Walkdown**, Mode **Lock**, and press the key NEXT names, six times. Use keys from C3 up. | Key C, STEP starts at **1/6**. Each chord plays in turn, stepping down and back up at the end, then STEP returns to 1/6. | ☐ |
| E17 | Do the same with the other seven Gospel files. | Every step plays a chord, and NEXT always names a key that works. Gospel 2-5 in F sets Key F; Gospel 2-5 in G sets Key G. | ☐ |
| E18 | Load **Neo Soul Lock**, then **Blues Lock**, then **Gospel Organ**. Look at **Progression** each time. | **Neo Soul**, then **Blues 12**, then **Gospel**. (1.7.0 showed the wrong names here; fixed in 1.7.1.) | ☐ |

## F. CHORDS page: Upper zone, Root Bass, Chord Oct

Setup: EP Chords, **CHORDS** tab.

| # | Do | You should see or hear | OK |
|---|---|---|---|
| F1 | Look at the page. | A keyboard picture with BASS, CHORDS and UPPER zones. | ☐ |
| F2 | **Upper: Melody.** Turn **Split** down one note at a time, pressing your top key each time, until it plays a single note instead of a chord. Then turn it a few notes lower so the top 4–5 keys are the Upper zone. Play them. | Single notes, snapped into C major: black keys play the white note below. | ☐ |
| F3 | Keys below Split. | Still chords. | ☐ |
| F4 | **Upper: Chords.** Play keys above Split. | Chords there too. Split back to **Off**. | ☐ |
| F5 | **Root Bass Off.** Play C. | No low root under the chord, only the chord. Back On. | ☐ |
| F6 | **Chord Oct** +1, then −1. | Chords an octave higher, then lower. Back to 0. | ☐ |

## G. Bass zone

Setup: EP Chords, CHORDS tab. **Find the bass zone:** turn **Bass Split** up one note at a time, pressing your bottom key each time, until it plays a single low note instead of a chord. Turn it a few notes higher so the bottom 4–5 keys are the bass zone. (Keys below Bass Split are always bass, so if your keyboard's range is high, Bass Split has to be high too.)

| # | Do | You should see or hear | OK |
|---|---|---|---|
| G1 | Play the bottom keys. | Single low bass notes in the key (the synth bass). | ☐ |
| G2 | Play a black key down there. | Snaps to the white note below (in C major). | ☐ |
| G3 | **Bass Style: Octave**. | Each bass note with the octave below it. | ☐ |
| G4 | **Bass Style: Fifth**. | Each bass note with its fifth. | ☐ |
| G5 | **Bass Sound: Main**. | The bass zone uses the chord sound (E.Piano) instead of the synth bass. | ☐ |
| G6 | **Bass Level** down to 20, then back to 80. | The bass zone gets quieter, then louder; chords stay the same. | ☐ |
| G7 | Play bass with the left hand and chords with the right. | Both at once, no stuck notes. Bass Split back to **Off**. | ☐ |

## H. FEEL page: Strum, Arp, Velocity

Setup: EP Chords, **FEEL** tab. For H7 and H12, make a sequence on the MPC so the transport can play.

| # | Do | You should see or hear | OK |
|---|---|---|---|
| H1 | Look at the picture with Arp Off. | "plays the chord" with stacked notes. | ☐ |
| H2 | **Strum: 1/16.** Play chords. | Each chord rolls up, note by note (slow and obvious at 1/16). | ☐ |
| H3 | **Strum Dir: Down**, then **Alt**. | Rolls top-down; then alternates up and down on each chord. | ☐ |
| H4 | Strum 1/128. | A fast, subtle roll. Strum **Off**. | ☐ |
| H5 | **Arp: Up**, **Arp Rate: 1/8**. Hold C. | The chord's notes play one at a time going up, over a held low root. The picture shows "Arp Up". | ☐ |
| H6 | Arp **Down**, **UpDown**, **Random**. | Each pattern sounds as named, and the picture changes with it. | ☐ |
| H7 | Press Play on the MPC with Arp on; change the MPC tempo. | The arp follows the tempo and lands on the beat. | ☐ |
| H8 | **Arp Rate** 1/16, then 1/32. | Faster each time. | ☐ |
| H9 | **Arp Oct** 2, then 3. | The arp climbs 2, then 3 octaves. | ☐ |
| H10 | **Arp Gate** 10, then 100. | Short staccato notes, then smooth legato. | ☐ |
| H11 | **Arp Latch On**. Press C and let go. Then press G. | The arp keeps going after you let go, then switches to G. Latch Off: it stops when you let go. | ☐ |
| H12 | Turn **Strum** on with the arp running. | Arp wins: no change while Arp is on. Arp **Off**. | ☐ |
| H13 | **Vel Sens 0**: play soft and hard. Then **100**. (Skip if the PopuPiano's keys aren't touch-sensitive.) | At 0 all notes are the same volume. At 100 soft playing is much quieter. | ☐ |

## I. SOUND page

Setup: EP Chords, **SOUND** tab. Play a few chords after each change.

| # | Do | You should see or hear | OK |
|---|---|---|---|
| I1 | Turn **Sound** through all nine: E.Piano, Pad, Strings, Organ, Piano, Syn Keys, Wurli, Bell EP, Syn Pad. | Each sounds as named. The picture and its name change with every one. | ☐ |
| I2 | Listen for a sound that's much louder or quieter than the rest. | Levels roughly even. Note any that stand out. | ☐ |
| I3 | **Tone** 0, then 100. | Dark and soft, then bright with bite. Back to 50. | ☐ |
| I4 | **Chorus** 0, then 100. | Dry and narrow, then wide and shimmering. | ☐ |
| I5 | **Attack** 500. | Notes fade in. Back to 2. | ☐ |
| I6 | **Sustain** 100, hold a chord. Then **Sustain** 0. | It holds steady (organ-like); then it fades away while held (piano-like). | ☐ |
| I7 | **Release** 2000. | A long tail after you let go. Back to 350. | ☐ |
| I8 | **Volume** down and up. | Overall level follows. | ☐ |
| I9 | Pad and Syn Pad with Attack 2. | Still a slow fade-in of their own (expected). | ☐ |

## J. Presets

Load each preset from the **Preset** menu (or the Sounds tile), check the settings it shows, then play a few chords. It loads with Key C unless the table says otherwise. Each one shows its STYLE at the bottom of the NEXT panel.

| # | Preset | Check the settings | Play it | OK |
|---|---|---|---|---|
| J1 | Keys → EP Chords | STYLE All; Chords mode, Progression None, E.Piano | Any keys play chords | ☐ |
| J2 | Keys → Sloppy Pop | STYLE Pop; Sloppy, Pop | C G Am F as in section D | ☐ |
| J3 | Keys → Neo Soul Lock | STYLE Neo Soul & R&B; Lock, Neo Soul, 7ths On, Strum 1/64 | NEXT **Fmaj7**: F, E, D, C keys (Fmaj7 Em7 Dm7 Cmaj7) | ☐ |
| J4 | Keys → Blues Lock | STYLE Blues & Gospel; Lock, Blues 12, Bass Split C3, Octave | C7 ×4, F7 ×2, C7 ×2, G7 F7 C7 G7. If your keys are all above C3, there's no bass zone; that's expected. | ☐ |
| J5 | Keys → Soft Piano | STYLE All; Piano, long decay | Soft piano that fades | ☐ |
| J6 | Keys → Wurli Soul | STYLE Neo Soul & R&B; Sloppy, Neo Soul, Wurli | Fmaj7 Em7 Dm7 Cmaj7 | ☐ |
| J7 | Keys → Bell Ballad | STYLE Pop; Sloppy, Royal Road, Bell EP, Strum 1/32T | Fmaj7 G7 Em7 Am7, rolled | ☐ |
| J8 | Keys → Gospel Organ | STYLE Blues & Gospel; Sloppy, Gospel, Organ, Bass Split C3 | C C7 F Fm C Am Dm7 G7 (bass zone only if your keys reach below C3) | ☐ |
| J9 | Pads → Pad Arp | STYLE All; Pad, Arp Up, 2 octaves, Latch On, 7ths On | The arp keeps going after you let go | ☐ |
| J10 | Pads → Minor Pad | STYLE Trap & Minor; A minor, Sloppy, Minor Pop, Pad | Am F C G | ☐ |
| J11 | Pads → Syn Pad Lock | STYLE Neo Soul & R&B; Lock, R&B 9ths, Syn Pad | Dm9 G9 Cmaj9 Am9 | ☐ |
| J12 | Pads → Strings Strum | STYLE Pop; Sloppy, Canon, Strings, Strum 1/32 | C G Am Em F C F G | ☐ |
| J13 | Synth → Synth Keys Arp | STYLE All; Syn Keys, Arp Up, Latch On, 7ths On | Plucky latched arp | ☐ |
| J16 | Keys → Lo-fi Keys | STYLE Lo-fi & Hip Hop; Sloppy, Turnaround, 7ths On, E.Piano | Cmaj7 Am7 Dm7 G7, lightly rolled | ☐ |
| J17 | Keys → Trap Bells | STYLE Trap & Minor; F minor, Sloppy, Dark Minor, Bell EP | Fm Bbm Db C | ☐ |
| J18 | Synth → House Stabs | STYLE House & EDM; A minor, Sloppy, Minor Pop, 7ths On, Syn Keys | Short stabs: Am7 Fmaj7 Cmaj7 G7 | ☐ |
| J19 | Keys → Reggaeton Keys | STYLE Reggaeton & Latin; A minor, Sloppy, Minor Pop, Piano | Am F C G | ☐ |
| J20 | Keys → Other Music | STYLE Other; Sloppy, Progression None | Chords per key until you pick a Prog File (E12) | ☐ |
| J21 | Keys → Free Play | STYLE Free Play; Mode Free, Prog File on your first song | See section M | ☐ |

| # | Do | You should see | OK |
|---|---|---|---|
| J14 | Change any setting. | A `*` after the preset name. | ☐ |
| J15 | Save it with the save icon (top right) as **My Test**. Load another preset, then load My Test from the User bank. | Your changes come back. | ☐ |

## K. MPC integration and stability

| # | Do | You should see or hear | OK |
|---|---|---|---|
| K1 | Move the **Q-Link** knobs on each page. | The orange **Q** frame shows which controls they move, and those controls follow. | ☐ |
| K2 | Play quickly for a minute: NOW, NEXT and STEP while playing. | The display keeps up as you play. | ☐ |
| K3 | Set up a song state (key, progression, sound, step). Save the project, load another, reload it. | Everything comes back as it was. | ☐ |
| K4 | Hold a chord and switch presets, or change Sound. | No stuck notes. If one sticks, lifting all keys or the sustain pedal clears it. | ☐ |
| K5 | Sustain pedal (skip if the PopuPiano has none): hold a chord, pedal down, let go of the keys. | The chord holds until the pedal is up. | ☐ |
| K6 | Pitch bend (skip if the PopuPiano has none). | Bends up or down by up to 2 semitones. | ☐ |
| K7 | Put Chord Stage on two tracks and play both. | Both work; no glitches or dropouts. | ☐ |
| K8 | Remove Chord Stage from a track and add it again. | It loads with EP Chords. | ☐ |
| K9 | Shut down with the power button's **shut-down prompt**. Start again. | No "recovered from internal error" message, and Enhancements still on. | ☐ |

## L. SONG page: Song Form

Setup: EP Chords, **Progression: Pop** (C G Am F), Mode **Lock**. Do these in order: each one carries on from the last.

| # | Do | You should see or hear | OK |
|---|---|---|---|
| L1 | Open the **SONG** page. | Song Form **Off**, Repeats **3**, PART **-**, NEXT **C**. The picture shows one MAIN box. | ☐ |
| L2 | Turn **Song Form** through its settings. | The picture changes with each: Step Down, Step Up, Lift Twice, Up a 4th, Bridge, Full Song. | ☐ |
| L3 | Song Form **Step Down**, Repeats **1**. | PART **Main**, STEP **1/4**. | ☐ |
| L4 | Press C, G, A, F. | PART changes to **Main in Bb**, NEXT **Bb**. | ☐ |
| L5 | Press Bb, F, G, Eb. | Bb, F, Gm, Eb. Then PART **Main**, NEXT **C**. | ☐ |
| L6 | RESTART. Press C, G, A, F twice through. | The second time, the same keys play **Bb F Gm Eb**. | ☐ |
| L7 | Repeats **2**, Song Form **Bridge**. Press C, G, A, F. | PART goes from **Main 1/2** to **Main 2/2**. | ☐ |
| L8 | Press C, G, A, F again, then F, G, E, A. | PART **Bridge**; F, G, Em, Am. Then back to **Main 1/2**. | ☐ |
| L9 | Song Form **Lift Twice**, Repeats **1**. Press C, G, A, F three times. | C G Am F, then Db Ab Bbm Gb, then D A Bm G. | ☐ |
| L10 | In the middle of a part, tap **RESTART** on PLAY. | PART goes back to the first part, NEXT **C**. | ☐ |
| L11 | Look at PLAY while a form is on. | PART shows at the bottom right of NEXT, not touching anything else. | ☐ |
| L12 | Pick a **Prog File**, Song Form **Step Down**, Repeats **1**. Play it through twice with the same keys. | The second time, the file's chords sound a whole step lower, and NOW / NEXT show the new names. | ☐ |
| L13 | Save the project, load another, reload it. | Song Form and Repeats come back. | ☐ |
| L14 | Pick a Prog File far down the list with the style on All (Trap 1, for example). | NOW and NEXT show that file's own chords. (Before 1.8, files after the 64th showed another file's names.) | ☐ |

## M. FREE page: Free Play

Load **Keys → Free Play** and open the **FREE** page. They work with any song; have its chart beside you.

| # | Do | You should see | OK |
|---|---|---|---|
| M1 | Turn **Prog File** through its range. | Only songs are offered, then `Empty` and a number. Go back to your song. | ☐ |
| M2 | Look at the page. | Section shows the song's first section and SONG BPM its tempo. Each chord's name is on its root key, the green bar is on the first chord's key, and STEP starts at 1. | ☐ |
| M3 | Press the key with the green bar, and keep following the bar through the section. | You hear the section's chords in the chart's order. The key you press lights, NOW names its chord and NEXT the one after. After the last chord it starts again. | ☐ |
| M4 | Find a root with several chords in the section (Bbmaj7 and Bb6, say) and press that key a few times. | They take turns in song order. The name on the key changes to the one it plays next. | ☐ |
| M5 | Play a chord that isn't the next one, in any octave. | It plays the chord written on the key. The green bar moves to the chord that follows it in the song. | ☐ |
| M6 | Press some keys marked `-`. For a flat chord (Bbmaj7), press its plain letter (B). | The `-` keys are silent and nothing moves. The plain letter plays the flat chord, unless the section has a chord on that note. | ☐ |
| M7 | Turn **Section** to the next one, play two chords, then tap **RESTART**. | The keys change straight away and STEP starts at 1. RESTART goes back to the section's first chord. | ☐ |
| M8 | Keep turning Section past the last one. | It stays on the song's last section. | ☐ |
| M9 | Look at PLAY. | NEXT and STEP are the same as on FREE, and PART shows the section. | ☐ |
| M10 | Set the MPC's tempo to SONG BPM. On FEEL, try **Strum**, then **Arp**. | The chords roll or arpeggiate in time. | ☐ |
| M11 | Set Mode to **Lock** on the FREE page. | The keys on the screen turn to `-`, and NEXT on PLAY shows the song's first chord: the song now plays in order. | ☐ |
| M12 | Back to **Free**, a section other than the first. Save the project, load another, reload it. | The song, Free mode and the section come back. | ☐ |

## Reporting

For anything that failed, send:

- the test number (like **D8**),
- what you did and what happened instead,
- a screenshot of the plugin page if it's a display problem.
