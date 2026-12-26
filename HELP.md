# Chord Stage Help

Chord Stage is a chord helper instrument for the MPC. You play loosely, landing near the right keys, and it plays the right chords in your key with its own sound. It can follow a chord progression and shows you which chord comes next.

This guide covers version 2.1. It is also in the repo as a PDF: `docs/Chord-Stage-Help.pdf`.

## Contents

1. Install and update
2. Quick start
3. The PLAY page
4. The modes
5. Progressions and progression files
6. The SONG page: repeats, key changes and a bridge
7. The FREE page: play a song's chords in any order
8. The CHORDS page
9. The FEEL page
10. The SOUND page
11. Presets
12. Tips for small keyboards
13. Troubleshooting

## 1. Install and update

**You need** an MPC with MPC OS 3.10.1 or later, with **Preferences → Enhancements (Beta) → Enable Enhancements** and **External Plugin Support** turned on. Restart the MPC after turning them on.

**To install or update:**

1. Put the MPC's SD card (or a USB drive) in your computer, or connect to the MPC's own drive over the network (it shows up on a Mac as `NVMe` when the MPC shares its drive).
2. Copy the folder `Germanikkus - VST - Chord Stage` into the `VST2 Plugins` folder at the top of the drive. Make `VST2 Plugins` if it isn't there. When updating over the network, follow **Updating over the network** below first. Your progression files in `Content/Progressions` stay where they are. Over the network, copy straight into `VST2 Plugins`: the share won't let you rename or move folders. The `._` files a Mac shows there aren't real files on the MPC.
3. Put the card back in the MPC (if you used one).
4. Make a **Plugin** track and pick **Germanikkus → Chord Stage**, or tap its tile in **Sounds → Plugins**. Set the track's MIDI input to your keyboard (or All).

**Updating over the network.** Replacing the plugin while the MPC is using it can crash the MPC. It then starts with "recovered from internal error" and turns Enhancements off. To avoid that:

1. On the MPC, load an empty project, so nothing is using Chord Stage.
2. Delete the old `.so` files from the plugin's `VST` folder, then copy the new version in.
3. Eject the MPC's drive on your computer **before** you restart the MPC.

Adding progression files doesn't need any of this: just copy them in and reload the project.

After installing or updating, **restart the MPC fully** (power off and on). New screens, the Sounds tile and the presets only show up after a full restart; rescanning plugins isn't enough.

## 2. Quick start

1. Open the **Sounds** button → **Plugins** and tap the **Chord Stage** tile, or load it on a Plugin track. It starts with the **EP Chords** preset; pick another from the **Preset** menu.
2. Set **Key** and **Scale** on the PLAY page.
3. Play any key: you hear that key's chord in your key. Wrong notes snap to the nearest note in the key.
4. To follow a progression, pick a preset in the style you want (Neo Soul Lock, Lo-fi Keys, Trap Bells…), pick a progression with **Progression** (or **Prog File**), set **Mode** to **Sloppy** or **Lock**, and watch **NEXT**: press a key with that chord's root letter. The preset's style decides which progressions and files those two dials offer (section 5).

## 3. The PLAY page

![The PLAY page](docs/images/play.png)

This is **Neo Soul Lock** with a progression file picked and nothing played yet. The file is what plays, so NEXT shows its first chord: press an **F** to start. The purple lines under Progression and Prog File are the actual chords.

The top half shows what to play:

| Display | What it shows |
|---|---|
| **NOW** | The chord you just played. `-` until you play one. |
| **NEXT** (purple, big) | The chord to play next. With a progression, that's the progression's next chord. Without one, it's a suggestion of a chord that often comes next. |
| **STEP** | Where you are in the progression, for example `4/8`. `-` with no progression. |
| **RESTART** (button) | Tap it to go back to step 1 of the progression, for example when you've lost your place. NOW clears and NEXT shows the first chord. |
| **STYLE** (small, bottom of NEXT) | The preset's style, for example `Neo Soul & R&B`. Progression and Prog File only offer progressions and files of this style. `All` offers everything. |
| **PART** (small, bottom of NEXT) | Which part of the song you're in, for example `Main 2/3` or `Bridge`. `-` when Song Form is Off. See section 6. |

The controls below:

| Control | What it does |
|---|---|
| **Step** | Turn it to jump to a step of the progression. It also follows along as you play. Pressing Play from the start of the sequence, changing the progression or changing the Key sends it back to step 1. |
| **Progression** | A built-in progression of the preset's style, or None. See section 5. |
| **Prog File** | An MPC `.progression` file of the preset's style, from the plugin's folder. While a file is picked, it replaces the Progression. See section 5. |
| **Chord lines** (purple, under Progression and Prog File) | The actual chords behind the name. Progression shows numerals (`I V vi IV` for Pop), because its chords follow the Key. Prog File shows chord names (`Ebmaj7 Cmin9 Ab/C Bb7`). A chord that repeats is listed once, and `..` means there are more. |
| **Mode** | Chords, Sloppy, Lock or Free. See section 4. |
| **Key**, **Scale** | The key. Scales: Major, Minor, Harmonic Minor, Dorian, Mixolydian, Major Pentatonic, Minor Pentatonic, Blues. |
| **7ths** | On: each key plays the 7th chord of its scale degree (Cmaj7, Dm7…) instead of the triad. |
| **Smooth** | On: each chord takes the inversion closest to the last one, so the hand (and the sound) moves as little as possible. Off: chords play in root position near the key you pressed. |

The **Mode** buttons, **7ths** and **Smooth** switches can be tapped directly; the knobs turn with a finger or a Q-Link.

**Q-Links:** the orange **Q** frame shows which controls the Q-Link knobs move. Touch a control to move the frame there.

## 4. The modes

| Mode | A key that matches the next chord | Any other key |
|---|---|---|
| **Chords** | Plays its own chord in the key. If that happens to be the next chord, the progression moves on. | Plays its own chord in the key. |
| **Sloppy** | Plays the progression's chord (with a file, its exact notes) and moves on. | Plays its own chord in the key; the progression waits. |
| **Lock** | Plays the progression's chord and moves on. | Silent. |
| **Free** | Plays it. The root of any other chord in the section plays that chord, too. See section 7. | Silent. |

**What counts as a match** (Sloppy and Lock):

- The key's letter is the **root** of the next chord: an **A** for `Am7`, a **G** for `G/B`. The root comes from the chord's name, not its lowest note, so `Emin7/B` is played from an **E**.
- A wrong note that snaps to the root counts: C# in C major snaps to C.
- **Near misses count too:** a key a half step either side of the root also plays it. For `Abmin7` in F major, A, Ab and G all work. In Sloppy, an exact hit wins over a near miss.
- **Sloppy** looks two chords ahead, so you can skip a chord. **Lock** only takes the next one.
- In **Lock**, keys pressed within 150 ms after a chord are treated as the same hand landing and stay silent.

**Tip:** Lock is the most forgiving way to play a progression with "not-so-precise" fingers: only the right chord can sound. Sloppy lets you play other chords in the key between progression chords.

## 5. Progressions and progression files

**Preset, Progression or Prog File?**

| | What it is | What it changes |
|---|---|---|
| **Preset** (top of the screen) | A complete setup | Everything: sound, feel, mode, key, progression and style |
| **Progression** | A built-in chord pattern | Only which chords come next. It follows the Key you set. |
| **Prog File** | A file of exact chords | Which chords come next, their exact notes, and the Key and Scale |

The preset's style decides what the other two offer. If both are set, **Prog File wins**: the Progression dial still shows its name, but the file is what plays.

**Built-in progressions** (Roman numerals counted from the major scale):

| Name | Chords |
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

They follow the Key you set. Plain numerals become 7th chords when **7ths** is on.

**Styles.** Every preset has a style, and the Progression and Prog File dials only offer what fits it. With **Keys – Neo Soul Lock** loaded, Progression offers Jazz ii-V, Turnaround, Neo Soul and R&B 9ths, and Prog File offers only the R&B, soul and jazz files. The style shows at the bottom of the NEXT panel.

| Style | Built-in progressions | Files whose names contain | Presets |
|---|---|---|---|
| All | all 15 | every file | EP Chords, Soft Piano, Pad Arp, Synth Keys Arp |
| Pop | Pop, Doo-Wop, Sad Pop, Canon, Royal Road, Rock bVII | pop, ballad | Sloppy Pop, Bell Ballad, Strings Strum |
| Neo Soul & R&B | Jazz ii-V, Turnaround, Neo Soul, R&B 9ths | r&b, rnb, soul, neo, jazz, funk | Neo Soul Lock, Wurli Soul, Syn Pad Lock |
| Blues & Gospel | Turnaround, Gospel, Blues 12 | blues, gospel | Blues Lock, Gospel Organ |
| Lo-fi & Hip Hop | Jazz ii-V, Turnaround, Neo Soul, R&B 9ths, Royal Road | lo-fi, lofi, hip hop, boom bap | Lo-fi Keys |
| Trap & Minor | Minor Pop, Andalusian, Dark Minor | trap, drill, minor, dark | Minor Pad, Trap Bells |
| House & EDM | Pop, Sad Pop, Minor Pop | house, edm, future bass, techno, trance, dance | House Stabs |
| Reggaeton & Latin | Sad Pop, Minor Pop, Andalusian | reggaeton, latin, dembow, salsa, bossa | Reggaeton Keys |
| Free Play | none | songs: files whose chords are in named sections, whatever their name | Free Play |
| Other | none | none of the words above (Candy, Zoon…) | Other Music |

- **A file's style comes from its name** (capitals don't matter). "Bb Blues Jazz" is in both Blues & Gospel and Neo Soul & R&B. To move a file to a style, rename it, for example "Candy" → "Lo-fi Candy".
- **To use another style,** load a preset of that style. Presets you save keep their style.
- **Projects** remember the style with everything else.

**Progression files.** Chord Stage also plays MPC `.progression` files, the MPC's own chord progression format.

- **Where they go:** `VST2 Plugins/Germanikkus - VST - Chord Stage/Content/Progressions/` on the card.
- **Picking one:** turn **Prog File** on the PLAY page. It shows the names of the files in the preset's style, A–Z. **None** goes back to the built-in Progression.
- **Key and Scale** switch to the file's when you pick it.
- **Exact notes:** each chord plays the notes written in the file. Smooth, Root Bass and 7ths don't change them; Chord Oct, Strum and Arp still apply.
- **Sharps and flats:** files in keys like C and G show sharps, so a Bb chord appears as A# and an Ab chord as G#. The keys to press are the same.
- **New files** show up after you reload the plugin or the project, because the folder is read when Chord Stage loads.
- **Projects** remember the file by name. If the file is removed, the project falls back to None.
- **Limits:** up to 100 files of up to 256 chords each. The Step knob reaches the first 32 steps; longer files still play all the way through.

**Example: gospel walk-downs and runs.** Files with "Gospel" in the name show up under Gospel Organ and Blues Lock. These eight were made for this MPC and aren't part of the plugin download:

| File | Key | Steps | What it is |
|---|---|---|---|
| Gospel Walkdown | C | 6 | Steps down from the 1 chord to the 6. Start with this one. |
| Gospel Walkup | C | 9 | Diminished chords climbing to the 6 chord |
| Gospel Run to 2 | C | 8 | Passing chords leading to the 2 chord |
| Gospel Run to 3 | C | 6 | Passing chords leading to the 3 chord |
| Gospel 2-5 in C | C | 7 | From the 2 chord to the 5, with passing chords between |
| Gospel 2-5 in F | F | 4 | A shorter 2-5 |
| Gospel 2-5 in G | G | 5 | Another 2-5 |
| Gospel Blues 2-5-1 | C | 12 | A blues with 2-5-1s added |

To play one:

1. Load **Keys → Gospel Organ** and turn **Prog File** to the file.
2. Set **Mode** to **Lock**.
3. Press the key NEXT names, one chord at a time. Go slowly at first: every passing chord needs its own key press.
4. Use keys from C3 up. Below C3, Gospel Organ plays single bass notes instead of chords.
5. Lost your place? Tap **RESTART**.

**MIDI chord clips** (from Splice packs and the like) can be turned into progression files on a computer with `tools/midi2progression.py` (see the README).

## 6. The SONG page: repeats, key changes and a bridge

![The SONG page](docs/images/song.png)

This is an 8-chord progression file with **Step Down** and Repeats at 1. It's on step 6 of 8 in the first part, and the next chord is `G7`. After step 8, the whole progression plays once a step lower.

A progression normally loops the same way forever. **Song Form** plays it as a song instead: a few times as written, then a change, then back to the top. It works with built-in progressions and progression files.

| Control | What it does |
|---|---|
| **Song Form** | What happens after the repeats (below). Off: the progression just loops. |
| **Repeats** | How many times the progression plays before the change, 1 to 8. |

| Song Form | What plays |
|---|---|
| **Off** | The progression, looping |
| **Step Down** | Main × Repeats, then once a whole step lower |
| **Step Up** | Main × Repeats, then once a whole step higher |
| **Lift Twice** | Main × Repeats, then once a half step higher, then once another half step higher |
| **Up a 4th** | Main × Repeats, then once in the key a 4th higher |
| **Bridge** | Main × Repeats, then a bridge |
| **Full Song** | Main × Repeats, bridge, a whole step down, then once at home |

- **Main** is the whole progression. After the last part, the song starts over.
- **The bridge** is four chords of the key: IV V iii vi, or VI VII iv v in a minor key. In C major that's F G Em Am.
- **The progression moves on when you play the next chord,** the same as without Song Form. **PART** and **STEP** show where you are, and NEXT shows the new key's chords, for example `Main in Bb`.
- **RESTART**, and pressing Play from the start of the sequence, go back to the first part. The Step knob moves inside the part you're in.
- **Projects** remember Song Form and Repeats. Loading a preset turns Song Form Off.

**With a recorded part, use Lock mode.** In Lock, a part that has moved key can be played with the new key's keys or the same keys as before. So you can copy your recorded clip along the song and the chords change key by themselves. Two things to know:

- **Your clip should go through the whole progression,** ending on its last chord. A 12-chord clip over an 8-chord progression drifts out of step, and Lock stays silent until the keys line up again.
- **The bridge has its own chords,** so record its four keys where it comes in. NEXT names them.

## 7. The FREE page: play a song's chords in any order

![The FREE page](docs/images/free.png)

This picture is a preview with a made-up song, not a photo of the MPC. G was just played, so that key is lit. The green bar marks the next chord's key.

**Free Play** lets you play a song's own chords in any order, each from its own root key. Load the preset **Keys → Free Play**, pick a song with **Prog File**, and play.

| Control or display | What it does |
|---|---|
| **Section** | Which part of the song is on the keys: Verse, Chorus, Bridge… It stops at the song's last section. |
| **Prog File** | The song. With the Free Play preset, only songs are offered. |
| **RESTART** | Back to the section's first chord. |
| **Mode** | **Free** for this page. The other modes play the song's chords in order, as usual. |
| **NOW / NEXT** | The chord you just played, and the one that follows it in the song. |
| **STEP** | Where NEXT is in the section: `3/14` is the third of its 14 chords. |
| **SONG BPM** | The song's tempo. Set the MPC's own tempo to it: a plugin can't change the MPC's tempo. |
| **The keyboard** | One octave, with the chord each key plays. Every octave of your keyboard plays the same. |

- **Play a chord from its root:** Bbmaj7 from **Bb**, Am7 from **A**, G/B from **G**. The plain letter works too (**B** for Bbmaj7), unless the section has a chord on that note.
- **Chords that share a root take turns in song order.** If the section goes Bbmaj7, Bb6, Am7, the Bb key plays Bbmaj7 and then Bb6. The key shows the one it plays next.
- **Follow the green bar** to play the section in order, or play any other chord: the song carries on from the chord you played.
- **Keys marked `-`** are silent, so you can't land on a wrong chord.
- **Each chord plays the notes in the song's file.** Chord Oct, Strum and Arp still work. Split and Bass Split work too, for melody or bass beside the chords.
- **Song Form** does nothing in Free mode. PART on the PLAY page shows the section.
- **No song picked:** every key plays its own chord in the key, like Chords mode. With a built-in progression, Free plays that progression's chords.

**What makes a file a song:** its chords are in named sections. Songs show up under the Free Play preset (and under All), not under Other.

**Making a song from sheet music:** write its chord names in a text file with the sections, and turn it into a song on a computer with `tools/chart2progression.py` (see the README). It adds the tempo too. If the chart only has words such as "Fast Rock Beat", the BPM is an estimate, so check it by ear. The same file opens in the Chord Stage web app and sets its Beat to that BPM.

## 8. The CHORDS page

![The CHORDS page](docs/images/chords.png)

| Control | What it does |
|---|---|
| **Split** | Keys at or above this note play the **Upper** zone. Off: the whole keyboard plays chords. Note names use middle C = **C4**. |
| **Upper** | What the Upper zone plays: **Melody** (single notes, snapped into the key) or **Chords**. |
| **Root Bass** | On: adds the chord's root low under every chord. |
| **Chord Oct** | Moves chords up or down by octaves (−2 to +2). |
| **Bass Split** | Keys below this note are the **bass zone**: single bass notes in the key, moved down into bass range. Off: no bass zone. |
| **Bass Style** | **Single** note, **Octave** (note + the octave below) or **Fifth** (note + its 5th). |
| **Bass Sound** | **Bass** (the built-in synth bass) or **Main** (the chord sound). |
| **Bass Level** | Volume of the bass zone. |

The keyboard picture below the controls shows the three zones: **BASS** below Bass Split, **CHORDS** in the middle (one key = one chord) and **UPPER** from Split up.

## 9. The FEEL page

![The FEEL page](docs/images/feel.png)

| Control | What it does |
|---|---|
| **Strum** | Rolls each chord one note at a time. The gap is a note length at the MPC's tempo: 1/128 (fastest) up to 1/16. Off plays all notes together. |
| **Strum Dir** | **Up** (low to high), **Down**, or **Alt** (alternates). |
| **Arp** | Plays the held chord one note at a time: **Up**, **Down**, **UpDown** or **Random**. Off plays chords. A low root holds underneath as a drone. |
| **Arp Rate** | Note length of each arp step: 1/4 to 1/32. While the MPC is playing, steps land on its grid. |
| **Arp Oct** | How many octaves the arp climbs (1–3). |
| **Arp Gate** | How long each arp note sounds, as a share of a step. |
| **Arp Latch** | On: the arp keeps going after you let go, until you play the next chord. |
| **Vel Sens** | How much playing harder makes notes louder. 0 = every note the same. |

When Arp is on, it takes priority over Strum.

The picture below the controls shows the current Arp pattern as notes on a grid. With Arp Off it shows the chord played all at once ("plays the chord").

## 10. The SOUND page

![The SOUND page](docs/images/sound.png)

| Control | What it does |
|---|---|
| **Sound** | The instrument (below). |
| **Tone** | Brightness: darker to the left, brighter and with more bite to the right. |
| **Chorus** | A gentle stereo chorus for width. |
| **Volume** | Overall level (dB). |
| **Attack, Decay, Sustain, Release** | The volume shape of each note, in milliseconds (Sustain in %). A long Decay with low Sustain sounds like a piano; high Sustain holds like an organ or pad. |

**The sounds:**

| Sound | Character |
|---|---|
| **E.Piano** | Rhodes-style electric piano |
| **Pad** | Soft, warm synth pad |
| **Strings** | String ensemble with gentle vibrato |
| **Organ** | Drawbar organ |
| **Piano** | Soft acoustic-style piano |
| **Syn Keys** | Plucky synth keys |
| **Wurli** | Reedy, slightly overdriven electric piano |
| **Bell EP** | Glassy 80s bell piano |
| **Syn Pad** | Wide saw pad that slowly opens up |

Pad and Syn Pad add their own slow fade-in on top of Attack.

The picture below the controls changes with **Sound**: a drawing of the instrument, its name and a one-line description.

MIDI from your keyboard: the **sustain pedal**, **pitch bend** (±2 semitones) and **All Notes Off** work.

## 11. Presets

Chord Stage's 19 presets are MPC preset files, sorted into three folders: **Keys**, **Pads** and **Synth**. Open them like the MPC's own instruments:

- **Sounds** button → **Plugins** → the **Chord Stage** tile → pick a preset, or
- the **Preset** menu at the top of the plugin screen.

A `*` after the name means you've changed something since loading it. Presets you save yourself on the MPC go in its **User** bank; these are the **Factory** bank.

| Folder | Preset | Style | What it sets up |
|---|---|---|---|
| Keys | EP Chords | All | E.Piano, one key = one chord. The sound Chord Stage starts with. |
| Keys | Sloppy Pop | Pop | Sloppy mode, Pop progression |
| Keys | Neo Soul Lock | Neo Soul & R&B | Lock mode, Neo Soul, 7ths, light strum |
| Keys | Blues Lock | Blues & Gospel | Lock mode, Blues 12, octave bass zone |
| Keys | Soft Piano | All | Piano |
| Keys | Wurli Soul | Neo Soul & R&B | Wurli, Sloppy, Neo Soul, 7ths |
| Keys | Bell Ballad | Pop | Bell EP, Sloppy, Royal Road, strum |
| Keys | Gospel Organ | Blues & Gospel | Organ, Sloppy, Gospel, bass zone below C3 |
| Pads | Pad Arp | All | Pad with a latched 1/16 arp over two octaves |
| Pads | Minor Pad | Trap & Minor | Pad, A minor, Sloppy, Minor Pop |
| Pads | Syn Pad Lock | Neo Soul & R&B | Syn Pad, Lock mode, R&B 9ths |
| Pads | Strings Strum | Pop | Strings, Sloppy, Canon, 1/32 strum |
| Synth | Synth Keys Arp | All | Syn Keys with a latched arp |
| Keys | Lo-fi Keys | Lo-fi & Hip Hop | E.Piano, Sloppy, Turnaround, 7ths, light strum |
| Keys | Trap Bells | Trap & Minor | Bell EP, F minor, Sloppy, Dark Minor |
| Synth | House Stabs | House & EDM | Short Syn Keys stabs, A minor, Sloppy, Minor Pop, 7ths |
| Keys | Reggaeton Keys | Reggaeton & Latin | Piano, A minor, Sloppy, Minor Pop |
| Keys | Other Music | Other | E.Piano, Sloppy; for the files that fit no style |
| Keys | Free Play | Free Play | E.Piano, Free mode, the first song; see section 7 |

## 12. Tips for small keyboards

On a two-octave keyboard (like the PopuPiano), keys go further with these:

- **Leave Split and Bass Split Off** so every key plays chords.
- **Use Chord Oct** to move chords up or down rather than reaching.
- **Lock mode** is the easiest way to play through a progression: you only need to find one letter at a time, and near misses still count.
- **Arp Latch** keeps an arp going while your hand moves to the next chord.

## 13. Troubleshooting

| Problem | What to check |
|---|---|
| Chord Stage isn't in the plugin list | MPC OS 3.10.1 or later, External Plugin Support on, MPC restarted, and the folder is directly inside `VST2 Plugins`. Effects (like Voice Morph) are listed with insert effects, not instruments. |
| No sound | The track's MIDI input is set to your keyboard; Volume is up; in Lock mode, other keys are silent on purpose. |
| A key plays nothing in Lock | It isn't the next chord's root or a half step from it. Look at NEXT. |
| A new progression file doesn't show | Reload the plugin or the project. Check the file ends in `.progression` and is in `Content/Progressions`. Check STYLE: a file only shows in its own style (section 5), or in a preset whose style is All. |
| Progression shows `- 5` or Prog File shows `Empty 3` | You've turned past the last one of the preset's style. Turn back. |
| A recorded part goes silent when it repeats (Lock) | The clip doesn't end on the progression's last chord, or it has reached the bridge. See section 6. |
| In Free mode a key plays a different chord the second time | The section has more than one chord on that root, and they take turns in song order. The key shows which one comes next. |
| The Free Play preset shows `Empty 1` | There are no songs in `Content/Progressions` yet. Every key plays its own chord until there are. |
| Low keys play single notes, not chords | The preset has a bass zone (Gospel Organ and Blues Lock do, below C3). Play higher, or turn **Bass Split** Off on the CHORDS page. |
| "Recovered from internal error" after an update | The plugin was replaced while the MPC was using it. Turn Enhancements back on and restart. Next time, see **Updating over the network** in section 1. |
| Lost your place in a progression | Tap **RESTART** on the PLAY page (or turn Step to 1). |
| NOW / NEXT show `-` | Nothing played yet, or no progression and no chord yet. |
| The screen, tile or presets look old after an update | Restart the MPC fully (power off and on). |
| Stuck notes | Send All Notes Off, or lift the sustain pedal. |

**What Chord Stage can't do:** a plugin on the MPC can't send MIDI to other tracks, so it plays only its own sounds. To use the chords with another sound, record the plugin track's audio or resample it.
