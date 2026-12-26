// Chord Stage - an MPC instrument plugin by Germanikkus
//
// The MPC version of the Chord Stage web app: play "not-so-precise" fingering on a
// keyboard and hear the right chords, with a built-in sound.
//
// Signal flow
//   MIDI from the track (any channel)
//     -> zones: [Bass zone] below Bass Split | [Chord zone] | [Upper zone] at/above Split
//     -> key + scale correction (wrong notes snap to the nearest note in the key)
//     -> chord choice:
//          Chords  one key = one chord: the diatonic triad / 7th on that key's degree
//          Sloppy  a key near the next chord of the Progression plays that exact chord
//          Lock    only the next chord's root key plays (that chord); every other key is silent
//          Free    every chord of the song's Section plays from its own root key, in any order
//     -> voicing: Smooth (voice leading, like the web app) or root position, + root bass
//     -> Strum (notes rolled at a tempo-synced spacing) or Arp (tempo-synced, follows the
//        MPC grid while the transport plays)
//     -> Engine (synth.h): E.Piano / Pad / Strings / Organ voices, Bass voice, chorus
//     -> stereo out
//   The read-only "Now / Next" parameter shows the chord you played and the one to play next.
//   "Prog File" picks an MPC .progression file from Content/Progressions instead of a preset;
//   its chords play with the file's exact notes, and Key / Scale follow the file.
//
// MIDI: notes, sustain pedal (CC64), pitch bend (+-2), all notes off (CC120/123).
// The transport restarting from the top of the song sends the progression back to step 1.

#include "mpc_plugin.h"
#include "dsp/tempo.h"
#include "theory.h"
#include "synth.h"
#include "progfile.h"

#include <atomic>
#include <climits>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace {

using namespace cs;

// Parameter order is permanent: append new ones at the end.
enum P
{
    kVolume = 0,   // master volume, dB (parameter 0: harmless when the MPC nudges it)
    kKey,          // C..B
    kScale,        // Major, Minor, ...
    kMode,         // Chords / Sloppy / Lock / Free
    kProg,         // built-in progression: 0 = None, n = the n-th one of the Style (see progsByStyle_)
    kStep,         // progression position (turn it to jump; it follows as you play)
    kNowNext,      // read-only display: "Now > Next" chord names
    kSevenths,     // diatonic chords as 7ths
    kSmooth,       // voice leading
    kRootBass,     // add the root an octave or so below each chord
    kChordOct,     // shift chords by octaves
    kSplit,        // keys at/above this play the Upper zone (Off = all chords)
    kUpper,        // Upper zone: Melody (single notes in key) or Chords
    kBassSplit,    // keys below this are the bass zone (Off = none)
    kBassStyle,    // Single / Octave / Fifth
    kBassSound,    // Bass (own synth bass) or Main (the chord sound)
    kBassLevel,    // %
    kStrum,        // Off or a note division between strummed notes
    kStrumDir,     // Up / Down / Alt
    kArp,          // Off / Up / Down / UpDown / Random
    kArpRate,      // note division
    kArpOct,       // 1..3 octaves
    kArpGate,      // % of a step
    kVelSens,      // velocity sensitivity %
    kArpLatch,     // arp keeps going after you let go, until the next chord
    kSound,        // E.Piano / Pad / Strings / Organ / Piano / Syn Keys / Wurli / Bell EP / Syn Pad
    kTone,         // brightness %
    kChorus,       // %
    kAttack, kDecay, kSustain, kRelease,   // amp envelope of the chord sound
    kFile,         // 0 = none, n = the n-th .progression file of the Style (overrides Progression)
    kNow,          // read-only display: the chord you just played (big on the PLAY page)
    kNext,         // read-only display: the chord to play next (the PLAY page's centerpiece)
    kRestart,      // one-shot button: back to step 1 of the progression (the plugin sets it back to Off)
    kStyle,        // All / Pop / Neo Soul & R&B ...: which progressions and files Progression / Prog File offer
    kForm,         // Song Form: Off, or the progression played as a song (repeats, key changes, a bridge)
    kRepeats,      // how many times Main plays before the form moves on
    kPart,         // read-only display: the Song Form part you're in
    kProgChords,   // read-only display: the built-in progression's chords as numerals ("I V vi IV")
    kFileChords,   // read-only display: the progression file's chords by name
    kSection,      // Free mode: which section of the song the keys play
    kFreeKey,      // read-only display: the key you just played, 1..12 = C..B (lights it on the FREE page)
    kNextKey,      // read-only display: the root key of the section's next chord, 1..12 (marked green)
    kSongBpm,      // read-only display: the song's tempo, from its file
    kCell1,        // read-only displays: the chord each of the 12 keys plays
    kNumParams = kCell1 + kFreeCells
};

static float strumBeats(int idx)                         // Off, 1/128, 1/64, 1/32T, 1/32, 1/16T, 1/16
{
    static const float b[] = {0.0f, 0.03125f, 0.0625f, 0.08333f, 0.125f, 0.16667f, 0.25f};
    return b[mpc::clamp(idx, 0, 6)];
}
static float arpBeats(int idx)                           // 1/4, 1/8, 1/8T, 1/16, 1/16T, 1/32
{
    static const float b[] = {1.0f, 0.5f, 0.33333f, 0.25f, 0.16667f, 0.125f};
    return b[mpc::clamp(idx, 0, 5)];
}

constexpr int kSplitBase = 35;      // Split choice i (i >= 1) = MIDI note 35 + i  (C2 = 36 .. C6 = 84)
constexpr int kMaxPending = 64;
constexpr int kMaxArp = 24;

static std::string noteLabel(int n) { return std::string(kSharp[mod12(n)]) + std::to_string(n / 12 - 1); }

class ChordStage : public mpc::Plugin
{
public:
    ChordStage() : mpc::Plugin(makeInfo())
    {
        using namespace mpc;
        std::vector<std::string> keys(kKeyNames, kKeyNames + 12);
        std::vector<std::string> scales; for (int i = 0; i < kNumScales; ++i) scales.push_back(kScales[i].name);
        std::vector<std::string> split{"Off"}; for (int n = 36; n <= 84; ++n) split.push_back(noteLabel(n));
        std::vector<std::string> bsplit{"Off"}; for (int n = 36; n <= 72; ++n) bsplit.push_back(noteLabel(n));

        addParam(floatParam("volume", "Volume", -40.0f, 6.0f, -6.0f, "dB", 1));
        addParam(choiceParam("key", "Key", keys, 0));
        addParam(choiceParam("scale", "Scale", scales, 0));
        addParam(choiceParam("mode", "Mode", {"Chords", "Sloppy", "Lock", "Free"}, 0));
        // A plain 0..100 slider like Prog File, not a choice or a short int range: the names depend on the
        // Style, and the build tools bake a list of names into the skin for anything with few steps (1.7.0
        // showed "Doo-Wop" for the Blues & Gospel style's "Gospel"). Projects save the plain number.
        addParam(floatParam("prog", "Progression", 0.0f, 100.0f, 0.0f, "", 0));
        addParam(intParam("step", "Step", 1, kMaxSteps, 1));
        Param nn = intParam("nownext", "Now / Next", 0, 1000, 0); nn.automatable = false; addParam(nn);
        addParam(boolParam("sevenths", "7ths", false));
        addParam(boolParam("smooth", "Smooth", true));
        addParam(boolParam("rootbass", "Root Bass", true));
        addParam(intParam("chordoct", "Chord Oct", -2, 2, 0));
        addParam(choiceParam("split", "Split", split, 0));
        addParam(choiceParam("upper", "Upper", {"Melody", "Chords"}, 0));
        addParam(choiceParam("basssplit", "Bass Split", bsplit, 0));
        addParam(choiceParam("bassstyle", "Bass Style", {"Single", "Octave", "Fifth"}, 0));
        addParam(choiceParam("basssound", "Bass Sound", {"Bass", "Main"}, 0));
        addParam(floatParam("basslevel", "Bass Level", 0.0f, 100.0f, 80.0f, "%", 0));
        addParam(choiceParam("strum", "Strum", {"Off", "1/128", "1/64", "1/32T", "1/32", "1/16T", "1/16"}, 0));
        addParam(choiceParam("strumdir", "Strum Dir", {"Up", "Down", "Alt"}, 0));
        addParam(choiceParam("arp", "Arp", {"Off", "Up", "Down", "UpDown", "Random"}, 0));
        addParam(choiceParam("arprate", "Arp Rate", {"1/4", "1/8", "1/8T", "1/16", "1/16T", "1/32"}, 3));
        addParam(intParam("arpoct", "Arp Oct", 1, 3, 1));
        addParam(floatParam("arpgate", "Arp Gate", 10.0f, 100.0f, 80.0f, "%", 0));
        addParam(floatParam("velsens", "Vel Sens", 0.0f, 100.0f, 70.0f, "%", 0));
        addParam(boolParam("arplatch", "Arp Latch", false));
        // New sounds go at the end of the list so saved projects keep theirs
        addParam(choiceParam("sound", "Sound", {"E.Piano", "Pad", "Strings", "Organ", "Piano", "Syn Keys", "Wurli", "Bell EP", "Syn Pad"}, 0));
        addParam(floatParam("tone", "Tone", 0.0f, 100.0f, 50.0f, "%", 0));
        addParam(floatParam("chorus", "Chorus", 0.0f, 100.0f, 30.0f, "%", 0));
        addParam(logParam("attack", "Attack", 1.0f, 3000.0f, 2.0f, "ms", 0));
        addParam(logParam("decay", "Decay", 20.0f, 10000.0f, 2500.0f, "ms", 0));
        addParam(floatParam("sustain", "Sustain", 0.0f, 100.0f, 30.0f, "%", 0));
        addParam(logParam("release", "Release", 10.0f, 5000.0f, 350.0f, "ms", 0));
        // A plain 0..64 slider (not a choice): the files are only known on the MPC, so the
        // skin must not bake in a list of names. The value text shows the file name.
        addParam(floatParam("progfile", "Prog File", 0.0f, (float)kMaxFiles, 0.0f, "", 0));
        // Display only: their value is a counter bumped whenever the text changes (see publishDisplay)
        Param pn = intParam("now", "Now", 0, 1000, 0); pn.automatable = false; addParam(pn);
        Param px = intParam("next", "Next", 0, 1000, 0); px.automatable = false; addParam(px);
        // A button: tapping it sets On, the plugin restarts the progression and sets it back to Off
        addParam(boolParam("restart", "Restart", false));
        // Set by the presets: "Keys - Neo Soul Lock" offers only Neo Soul & R&B progressions and files
        addParam(choiceParam("style", "Style", std::vector<std::string>(kStyleNames, kStyleNames + kNumStyles), 0));

        std::vector<std::string> forms; for (int i = 0; i < kNumForms; ++i) forms.push_back(kForms[i].name);
        addParam(choiceParam("form", "Song Form", forms, 0));
        addParam(intParam("repeats", "Repeats", 1, kMaxRepeats, 3));
        Param pp = intParam("part", "Part", 0, 1000, 0); pp.automatable = false; addParam(pp);
        Param pc = intParam("progchords", "Prog Chords", 0, 1000, 0); pc.automatable = false; addParam(pc);
        Param fc = intParam("filechords", "File Chords", 0, 1000, 0); fc.automatable = false; addParam(fc);

        // Section names depend on the file, so this is a plain slider like Progression and Prog File
        addParam(floatParam("section", "Section", 0.0f, 100.0f, 0.0f, "", 0));
        Param fk = intParam("freekey", "Free Key", 0, kFreeCells, 0); fk.automatable = false; addParam(fk);
        Param nk = intParam("nextkey", "Next Key", 0, kFreeCells, 0); nk.automatable = false; addParam(nk);
        Param sb = intParam("songbpm", "Song BPM", 0, 1000, 0); sb.automatable = false; addParam(sb);
        for (int i = 1; i <= kFreeCells; ++i)
        {
            const std::string n = std::to_string(i);
            Param c = intParam(("cell" + n).c_str(), ("Key " + n).c_str(), 0, 1000, 0); c.automatable = false; addParam(c);
        }

        files_ = loadProgFiles();
        for (int st = 0; st < kNumStyles; ++st)
        {
            progsByStyle_[st].push_back(0);   // None first
            for (int i = 1; i < kNumProgPresets; ++i)
                if (st == stAll || (kProgPresets[i].styles & S(st))) progsByStyle_[st].push_back(i);
            for (int i = 0; i < (int)files_.size(); ++i)
                if (st == stAll || (stylesOf(files_[(size_t)i]) & S(st))) filesByStyle_[st].push_back(i);
        }

        for (int i = 0; i < kNumProgPresets; ++i)
        {
            progs_[i] = parseProgression(kProgPresets[i].text);
            for (int s = 0; s < progs_[i].n; ++s) progFree_[i].push_back(s);   // for Free mode
        }
        mpc::dsp::WavetableSine warm; (void)warm;   // builds the shared sine table off the audio thread

        // Presets are MPC preset files (presets/presets.json -> Presets/*.xpl), not built-in programs
    }

    static mpc::PluginInfo makeInfo()
    {
        mpc::PluginInfo i;
        i.name = "Chord Stage";
        i.vendor = "Germanikkus";
        i.uniqueId = MPC_FOURCC('G','w','z','6');
        i.version = 2100;
        i.isInstrument = true;
        i.numInputs = 0;
        i.numOutputs = 2;
        return i;
    }

    void prepare(double sr, int) override { engine_.prepare(sr); }

    void reset() override
    {
        engine_.reset();
        for (auto& h : keyDown_) h = false;
        npending_ = 0; arp_.on = false; pedal_ = false;
        prevUpper_.count = 0; toStart();
        lastStepSeen_ = getInt(kStep);
        cacheKey_ = -1; cacheProg_ = -1; cacheFile_ = -2; justReset_ = true;
        freeKey_ = 0;
        displayDirty_ = true;
        quietPublish_ = true;   // after a load/resume the host re-reads every value text itself
    }

    bool formatValue(int index, float plain, std::string& out) override
    {
        if (index == kNowNext)
        {
            Key k; k.root = keyA_.load(std::memory_order_relaxed); k.scale = scaleA_.load(std::memory_order_relaxed);
            const Chord now = Chord::unpack(nowA_.load(std::memory_order_relaxed));
            const Chord next = Chord::unpack(nextA_.load(std::memory_order_relaxed));
            out = chordName(k, now) + " > " + chordName(k, next);
            return true;
        }
        if (index >= kCell1 && index < kCell1 + kFreeCells)
        {
            const std::vector<int>* list = getInt(kMode) == 3 ? freeList() : nullptr;
            Key k; k.root = keyA_.load(std::memory_order_relaxed); k.scale = scaleA_.load(std::memory_order_relaxed);
            const int i = list ? freeAt(*list, k, index - kCell1, freeStepA_.load(std::memory_order_relaxed)) : -1;
            if (i < 0) { out = "-"; return true; }
            const int f = fileFor(styleNow(), (int)std::lround(get(kFile))), at = (*list)[(size_t)i];
            out = f >= 0 ? files_[(size_t)f].chords[(size_t)at].name : k.name(stepChord(progs_[progNow()].steps[at], k, getBool(kSevenths)));
            if (out.size() > 9) out = out.substr(0, 8) + "..";   // a key is narrow; NOW shows the whole name
            return true;
        }
        if (index == kSection) { out = sectionName(); return true; }
        if (index == kSongBpm)
        {
            const int f = fileFor(styleNow(), (int)std::lround(get(kFile)));
            out = f >= 0 && files_[(size_t)f].bpm > 0 ? std::to_string(files_[(size_t)f].bpm) : std::string("-");
            return true;
        }
        if (index == kNow || index == kNext)
        {
            Key k; k.root = keyA_.load(std::memory_order_relaxed); k.scale = scaleA_.load(std::memory_order_relaxed);
            out = chordName(k, Chord::unpack((index == kNow ? nowA_ : nextA_).load(std::memory_order_relaxed)));
            return true;
        }
        if (index == kProgChords)
        {
            const int p = progNow();
            out = p > 0 ? chordLine(splitWords(kProgPresets[p].text)) : std::string("-");
            return true;
        }
        if (index == kFileChords)
        {
            const int f = fileFor(styleNow(), (int)std::lround(get(kFile)));
            std::vector<std::string> names;
            if (f >= 0) for (const FileChord& c : files_[(size_t)f].chords) names.push_back(c.name);
            out = f >= 0 ? chordLine(names) : std::string("-");
            return true;
        }
        if (index == kPart && getInt(kMode) == 3 && freeList()) { out = sectionName(); return true; }
        if (index == kPart)
        {
            const uint32_t v = partA_.load(std::memory_order_relaxed);   // see publishDisplay
            const int pass = (int)(v & 15), passes = (int)((v >> 4) & 15), shift = (int)((v >> 8) & 31) - 16;
            if (!(v & (1u << 31))) out = "-";
            else if (v & (1u << 30)) out = "Bridge";
            else if (shift != 0)
            {
                Key k; k.root = mod12(keyA_.load(std::memory_order_relaxed) + shift); k.scale = scaleA_.load(std::memory_order_relaxed);
                out = std::string("Main in ") + (k.usesFlats() ? kFlat : kSharp)[k.root];   // spelled like its chords
            }
            else out = passes > 1 ? "Main " + std::to_string(pass + 1) + "/" + std::to_string(passes) : std::string("Main");
            return true;
        }
        if (index == kFile)
        {
            const int i = (int)std::lround(plain);
            const int f = fileFor(styleNow(), i);
            if (i <= 0) out = "None";
            else if (f >= 0) { out = files_[(size_t)f].title; if (out.size() > 20) out = out.substr(0, 20); }
            else out = "Empty " + std::to_string(i);   // distinct text: keeps the build tools from treating it as a list
            return true;
        }
        if (index == kProg)
        {
            const int i = (int)std::lround(plain);
            const auto& list = progsByStyle_[styleNow()];
            if (i < (int)list.size()) out = kProgPresets[list[(size_t)i]].name;
            else out = "- " + std::to_string(i);       // past the Style's last one: plays nothing (None)
            return true;
        }
        if (index == kStep)
        {
            const int len = lenA_.load(std::memory_order_relaxed);
            if (len <= 0) { out = "-"; return true; }
            out = std::to_string(posA_.load(std::memory_order_relaxed) + 1) + "/" + std::to_string(len);
            return true;
        }
        return false;
    }

    // The selected file is saved by name, so adding files later does not change which one a project uses
    void saveExtraState(std::vector<uint8_t>& out) override
    {
        const int f = fileFor(styleNow(), (int)std::lround(get(kFile)));
        if (f >= 0) out.assign(files_[(size_t)f].title.begin(), files_[(size_t)f].title.end());
    }
    void loadExtraState(const uint8_t* data, size_t size) override
    {
        const std::string title(reinterpret_cast<const char*>(data), size);
        if (title.empty()) return;
        int found = 0;   // the parameters (Style included) are already loaded
        const auto& list = filesByStyle_[styleNow()];
        for (size_t i = 0; i < list.size(); ++i) if (files_[(size_t)list[i]].title == title) found = (int)i + 1;
        if (found != (int)std::lround(get(kFile))) set(kFile, (float)found);   // a file that is gone falls back to None
    }

    void process(mpc::ProcessContext& ctx) override
    {
        readSettings(ctx);
        float* L = ctx.outputs[0];
        float* R = ctx.numOutputs > 1 ? ctx.outputs[1] : ctx.outputs[0];
        const float gain = 0.2f * std::pow(10.0f, get(kVolume) / 20.0f);

        // Transport: from-the-top restart sends the progression back to step 1
        const mpc::Transport& t = ctx.transport;
        const bool playing = t.valid && t.playing;
        if (playing && !wasPlaying_ && t.ppqValid && t.ppqPos < 0.25) { progPos_ = 0; nowShift_ = 0; displayDirty_ = true; }
        wasPlaying_ = playing;
        bpm_ = mpc::dsp::safeBpm(t.tempoValid ? t.bpm : 120.0);
        synced_ = playing && t.ppqValid;
        ppq0_ = t.ppqPos;
        beatsPerSample_ = bpm_ / 60.0 / ctx.sampleRate;

        // Split the block at MIDI events, strum notes and arp steps
        int ev = 0, pos = 0;
        const int n = ctx.numFrames;
        while (pos < n)
        {
            curPos_ = pos;
            while (ev < ctx.numMidiEvents && ctx.midi[ev].sampleOffset <= pos) handleMidi(ctx.midi[ev++]);
            runTimers(pos);
            int end = n;
            if (ev < ctx.numMidiEvents && ctx.midi[ev].sampleOffset < end) end = ctx.midi[ev].sampleOffset;
            const int nextT = nextTimer(pos);
            if (nextT < end) end = nextT;
            if (end <= pos) end = pos + 1;
            engine_.render(L + pos, R + pos, end - pos, gain);
            pos = end;
        }
        clock_ += n;
        publishDisplay();
    }

private:
    // ------------------------------------------------------------------ settings
    void readSettings(mpc::ProcessContext& ctx)
    {
        (void)ctx;
        key_.root = getInt(kKey); key_.scale = mpc::clamp(getInt(kScale), 0, kNumScales - 1);
        const int style = styleNow();
        const auto& plist = progsByStyle_[style];
        const int pi = getInt(kProg);
        int prog = pi < (int)plist.size() ? plist[(size_t)pi] : 0;
        // A progression file overrides the progression. Picking one sets Key and Scale to the file's
        // (not after a project load: the saved Key / Scale win then).
        const int file = fileFor(style, (int)std::lround(get(kFile)));
        if (file != cacheFile_)
        {
            if (file >= 0 && !justReset_)
            {
                const ProgFile& f = files_[(size_t)file];
                values_[kKey]->store(param(kKey).toNormalised((float)f.keyRoot), std::memory_order_relaxed);
                values_[kScale]->store(param(kScale).toNormalised((float)f.scale), std::memory_order_relaxed);
                notifyHostParameterChanged(kKey); notifyHostParameterChanged(kScale);
                key_.root = f.keyRoot; key_.scale = f.scale;
            }
            if (!justReset_ && std::lround(get(kSection)) != 0)   // another song starts on its first section
            {
                values_[kSection]->store(0.0f, std::memory_order_relaxed);
                notifyHostParameterChanged(kSection);
            }
            cacheFile_ = file; cacheProg_ = -1;   // forces the reset below
        }
        justReset_ = false;
        file_ = file >= 0 ? &files_[(size_t)file] : nullptr;
        if (file_) prog = 1000 + file;
        if (key_.root != cacheKey_ || key_.scale != cacheScale_ || prog != cacheProg_)
        {
            if (prog != cacheProg_ || key_.root != cacheKey_) toStart();
            cacheKey_ = key_.root; cacheScale_ = key_.scale; cacheProg_ = prog;
            prevUpper_.count = 0; displayDirty_ = true;
        }
        prog_ = &progs_[file_ ? 0 : prog];
        const int form = mpc::clamp(getInt(kForm), 0, kNumForms - 1), reps = mpc::clamp(getInt(kRepeats), 1, kMaxRepeats);
        if (form != form_ || reps != repeats_)
        {
            // Changed while playing: stay on the same chord when it is one of Main's, in the first pass
            const FormSpot s = spot(progPos_);
            form_ = form; repeats_ = reps;
            progPos_ = (s.bridge || s.idx >= mainLen()) ? 0 : s.idx;
            nowShift_ = 0; displayDirty_ = true;
        }
        if (progPos_ >= progLen()) progPos_ = 0;
        // Restart button: back to step 1, NOW cleared, and the button pops back up
        if (getBool(kRestart))
        {
            values_[kRestart]->store(0.0f, std::memory_order_relaxed);
            notifyHostParameterChanged(kRestart);
            toStart(); prevUpper_.count = 0;
            stepMoved_ = true; displayDirty_ = true;
        }
        // Step turned by the user: jump there
        const int st = getInt(kStep);
        if (st != lastStepSeen_)
        {
            lastStepSeen_ = st;
            if (free_) { freeStep_ = (st - 1) % (int)free_->size(); freeStepped_ = displayDirty_ = true; }
            else if (progLen() > 0)   // within the Song Form part you're in
            {
                const FormSpot s = spot(progPos_);
                progPos_ += (st - 1) % s.len - s.idx; displayDirty_ = true;
            }
        }
        if (progNow() != shownProg_) displayDirty_ = true;   // the dial can turn while a file is what plays
        // Free mode. The Section dial stops at the song's last section
        const int last = numSections() - 1;
        if (std::lround(get(kSection)) > (last > 0 ? last : 0))
        {
            values_[kSection]->store(param(kSection).toNormalised((float)(last > 0 ? last : 0)), std::memory_order_relaxed);
            notifyHostParameterChanged(kSection);
        }
        free_ = getInt(kMode) == 3 ? freeList() : nullptr;
        if (free_ != cacheFree_ || file != cacheFreeFile_ || key_.root != cacheFreeKey_ || key_.scale != cacheFreeScale_ || getBool(kSevenths) != cacheFreeSev_)
        {
            if (free_ != cacheFree_ || file != cacheFreeFile_ || key_.root != cacheFreeKey_) { freeKey_ = 0; freeStep_ = 0; stepMoved_ = true; }
            if (free_) nowShift_ = 0;
            cacheFree_ = free_; cacheFreeFile_ = file; cacheFreeKey_ = key_.root; cacheFreeScale_ = key_.scale; cacheFreeSev_ = getBool(kSevenths);
            freeMoved_ = true; displayDirty_ = true;
        }
        const bool sev = getBool(kSevenths);
        if (sev != cacheSev_) { cacheSev_ = sev; displayDirty_ = true; }

        engine_.tone = get(kTone) * 0.01f;
        engine_.chorus = get(kChorus) * 0.01f;
        static const int kSoundMap[] = {kEPiano, kPad, kStrings, kOrgan, kPiano, kSynKeys, kWurli, kBellEP, kSynPad};
        mainSound_ = kSoundMap[mpc::clamp(getInt(kSound), 0, 8)];
        EnvSettings e; e.a = get(kAttack); e.d = get(kDecay); e.s = get(kSustain) * 0.01f; e.r = get(kRelease);
        if (e.a != engine_.envSet.a || e.d != engine_.envSet.d || e.s != engine_.envSet.s || e.r != engine_.envSet.r)
        { engine_.envSet = e; engine_.envChanged(); }
    }

    // The built-in progression (index into kProgPresets) the Progression dial is on, 0 = None
    int progNow() const
    {
        const auto& list = progsByStyle_[styleNow()];
        const int i = getInt(kProg);
        return i >= 0 && i < (int)list.size() ? list[(size_t)i] : 0;
    }
    // One line of chords for the PLAY page: each change once (a repeated chord isn't listed again),
    // cut at a whole chord with ".." when it's too long
    static std::string chordLine(const std::vector<std::string>& names)
    {
        const size_t maxLen = 26;
        std::string out, last;
        for (const std::string& n : names)
        {
            if (n == last) continue;
            if (out.size() + 1 + n.size() > maxLen) return out + " ..";
            if (!out.empty()) out += " ";
            out += n; last = n;
        }
        return out;
    }
    static std::vector<std::string> splitWords(const char* text)
    {
        std::vector<std::string> w; std::string cur;
        for (const char* s = text; ; ++s)
        {
            if (*s && *s != ' ') { cur += *s; continue; }
            if (!cur.empty()) w.push_back(cur);
            cur.clear();
            if (!*s) return w;
        }
    }
    static unsigned stylesOf(const ProgFile& f)
    {
        const unsigned m = fileStyles(f.title);
        return f.song ? (m & ~S(stOther)) | S(stSongs) : m;   // a song fits the Free Play preset, so it isn't Other
    }
    // Free mode's song: the file, or else the built-in progression (one section, "All")
    int numSections() const
    {
        const int f = fileFor(styleNow(), (int)std::lround(get(kFile)));
        return f >= 0 ? (int)files_[(size_t)f].sections.size() : progNow() > 0 ? 1 : 0;
    }
    int sectionNow() const { const int n = numSections(); return mpc::clamp((int)std::lround(get(kSection)), 0, n > 0 ? n - 1 : 0); }
    std::string sectionName() const
    {
        const int f = fileFor(styleNow(), (int)std::lround(get(kFile)));
        if (f >= 0) return files_[(size_t)f].sections[(size_t)sectionNow()].name;
        return progNow() > 0 ? "All" : "-";
    }
    // The section's chords in song order, as steps of the file / progression; null when there is neither
    const std::vector<int>* freeList() const
    {
        const int f = fileFor(styleNow(), (int)std::lround(get(kFile)));
        if (f >= 0) return &files_[(size_t)f].sections[(size_t)sectionNow()].steps;
        return progNow() > 0 ? &progFree_[progNow()] : nullptr;
    }
    // Free mode: the place in the list of the chord that key pc plays when `step` is up next, or -1
    int freeAt(const std::vector<int>& list, const Key& k, int pc, int step) const
    {
        const int f = fileFor(styleNow(), (int)std::lround(get(kFile))), p = progNow();
        const bool sev = getBool(kSevenths);
        auto root = [&](int i) { return f >= 0 ? (int)files_[(size_t)f].chords[(size_t)list[(size_t)i]].chord.rootPc
                                               : (int)stepChord(progs_[p].steps[list[(size_t)i]], k, sev).rootPc; };
        auto letter = [&](int i) { return letterKey(f >= 0 ? files_[(size_t)f].chords[(size_t)list[(size_t)i]].name.c_str()[0]
                                                          : k.name(stepChord(progs_[p].steps[list[(size_t)i]], k, sev)).c_str()[0]); };
        const int n = (int)list.size();
        return n > 0 ? freeFind(pc, step % n, n, root, letter) : -1;
    }
    int styleNow() const { return mpc::clamp(getInt(kStyle), 0, kNumStyles - 1); }
    // The file (index into files_) at Prog File position i of a style, or -1 for None / past the end
    int fileFor(int style, int i) const
    {
        const auto& list = filesByStyle_[style];
        return (i >= 1 && i <= (int)list.size()) ? list[(size_t)i - 1] : -1;
    }

    // ------------------------------------------------------------------ MIDI
    void handleMidi(const mpc::MidiEvent& e)
    {
        if (e.isNoteOn()) keyDown(e.note(), e.velocity());
        else if (e.isNoteOff()) keyUp(e.note());
        else if (e.isAllNotesOff()) panic();
        else if (e.isController() && e.controller() == 64)
        {
            const bool down = e.controllerValue() >= 64;
            if (!down && pedal_) engine_.pedalUp();
            pedal_ = down;
        }
        else if (e.isPitchBend()) engine_.bend = std::pow(2.0f, (float)e.pitchBend() / 8192.0f * 2.0f / 12.0f);
    }

    float velAmp(int vel) const
    {
        const float s = get(kVelSens) * 0.01f;
        return (1.0f - s) + s * (float)vel / 127.0f;
    }

    void keyDown(int note, int vel)
    {
        keyUp(note);   // a re-press replaces what the key was playing
        keyDown_[note] = true;
        currentKey_ = note;
        const float amp = velAmp(vel);
        const int bassSplit = getInt(kBassSplit), split = getInt(kSplit);

        const Key home = shifted(nowShift_);   // the key of the Song Form part being played

        // Bass zone
        if (bassSplit > 0 && note < kSplitBase + bassSplit)
        {
            const int top = kSplitBase + bassSplit - 1;
            int shift = 0; while (top - shift > 52) shift += 12;   // keep the zone in bass range (top key <= E3)
            const int b = home.snapNearest(note) - shift;
            const int style = getInt(kBassStyle);
            const bool own = getInt(kBassSound) == 0;
            const float a = amp * get(kBassLevel) * 0.0125f;
            const int snd = own ? kBass : mainSound_;
            if (style == 1) engine_.start(b - 12, a * 0.8f, snd, note);
            engine_.start(b, a, snd, note);
            if (style == 2) engine_.start(home.snapNearest(b + 7), a * 0.8f, snd, note);
            return;
        }
        // Upper zone, melody
        if (split > 0 && note >= kSplitBase + split && getInt(kUpper) == 0)
        {
            engine_.start(home.snapNearest(note), amp, mainSound_, note);
            return;
        }

        // Chord zone
        const int mode = getInt(kMode);
        const bool sev = getBool(kSevenths);
        const int len = progLen();
        Notes exact;
        // Wrong notes snap in the key of the chord's own part
        auto matches = [this, note](const Chord& c) { return c.rootPc == mod12(note) || c.rootPc == mod12(shifted(c.shift).snapNearest(note)); };
        // A near miss: the key is a half step from the root. Roots outside the key (Abmin7 in
        // F major) can't be reached by snapping, because the keys around them are in the key.
        auto near = [note](const Chord& c) { const int d = mod12(note - c.rootPc); return d == 1 || d == 11; };

        if (mode == 3 && free_)   // Free: any chord of the section, each from its root key; other keys are silent
        {
            const int i = freeAt(*free_, key_, mod12(note), freeStep_);
            if (i < 0) return;
            const Chord c = mainChord((*free_)[(size_t)i], sev, &exact);
            freeKey_ = mod12(note) + 1;
            freeStep_ = (i + 1) % (int)free_->size();
            freeStepped_ = stepMoved_ = true;
            playChord(c, note, amp, &exact);
            return;
        }
        if (mode == 2 && len > 0)   // Lock
        {
            const Chord c = progChord(progPos_, sev, &exact);
            const int64_t now = clock_ + curPos_;
            const bool sameHand = now - lockAt_ < (int64_t)(0.15 * sampleRate());   // keys landing right after it are the same hand
            // In a part that has moved key, the key you'd press in the home key works too, so a recorded
            // part can simply repeat and the chords move by themselves
            Chord un = c; un.rootPc = (int8_t)mod12(c.rootPc - c.shift); un.shift = 0;
            const bool hit = matches(c) || near(c) || (c.shift != 0 && (matches(un) || near(un)));
            if (!hit || sameHand) return;   // silent
            nowShift_ = c.shift;
            lockAt_ = now;
            advance(1);
            playChord(c, note, amp, &exact);
            return;
        }
        if (mode == 1 && len > 0)   // Sloppy
        {
            // Exact hits first (this chord or the one after), then near misses
            for (int pass = 0; pass < 2; ++pass)
                for (int k = 0; k < (len < 2 ? len : 2); ++k)
                {
                    const Chord c = progChord((progPos_ + k) % len, sev, &exact);
                    if (pass == 0 ? !matches(c) : !near(c)) continue;
                    nowShift_ = c.shift;
                    advance(k + 1);
                    playChord(c, note, amp, &exact);
                    return;
                }
        }
        // One key = one chord
        Chord c = diatonicIn(nowShift_, note, sev);
        int near0 = home.snapNearest(note);
        if (len > 0)   // playing the expected chord (or the one after it) moves the progression on
            for (int k = 0; k < (len < 2 ? len : 2); ++k)
            {
                const Chord want = progChord((progPos_ + k) % len, sev, nullptr);
                if (want.shift != nowShift_ && want.rootPc == mod12(note))   // the first chord of a part in another key
                {
                    const Chord moved = diatonicIn(want.shift, note, sev);
                    if (want.sameAs(moved)) { c = moved; near0 = note; nowShift_ = want.shift; advance(k + 1); break; }
                }
                if (want.sameAs(c)) { nowShift_ = want.shift; advance(k + 1); break; }
            }
        playChord(c, near0, amp);
    }

    void advance(int k)
    {
        if (progLen() <= 0) return;
        progPos_ = (progPos_ + k) % progLen();
        stepMoved_ = true;
        displayDirty_ = true;
    }

    void toStart() { progPos_ = 0; freeStep_ = 0; freeKey_ = 0; freeStepped_ = true; nowShift_ = 0; nowChord_ = Chord(); lastDegree_ = -1; }
    int mainLen() const { return file_ ? (int)file_->chords.size() : prog_->n; }
    int progLen() const { return formLen(form_, repeats_, mainLen()); }   // the whole Song Form
    FormSpot spot(int pos) const { return formSpot(form_, repeats_, mainLen(), pos); }
    Key shifted(int n) const { Key k = key_; k.root = mod12(k.root + n); return k; }
    // A chord moved to another key is spelled the way that key spells
    static void spellIn(Chord& c, const Key& k) { if (c.spell == kSpellKey) c.spell = k.usesFlats() ? kSpellFlat : kSpellSharp; }
    Chord diatonicIn(int shift, int note, bool sev) const
    {
        const Key k = shifted(shift);
        Chord c = k.diatonic(k.degreeOf(note), sev);
        if (shift != 0) spellIn(c, k);
        return c;
    }

    // Chord i of the song (the progression, when Song Form is Off); for a file, `exact` gets the file's notes
    Chord progChord(int i, bool sev, Notes* exact) const
    {
        if (exact) exact->count = 0;
        const FormSpot s = spot(i);
        if (s.bridge) return key_.diatonic(bridgeDegree(key_, s.idx), sev);
        return mainChord(s.idx, sev, exact, s.shift);
    }
    // Chord idx of the progression or file itself, moved by shift half steps
    Chord mainChord(int idx, bool sev, Notes* exact, int shift = 0) const
    {
        if (file_)
        {
            const FileChord& fc = file_->chords[(size_t)idx];
            Chord c = fc.chord;
            c.rootPc = (int8_t)mod12(c.rootPc + shift); c.shift = (int8_t)shift;
            c.fileRef = (int16_t)((cacheFile_ << 8) | idx);
            if (exact) for (int k = 0; k < fc.count; ++k) exact->push(fc.notes[k] + shift);
            return c;
        }
        const Key k = shifted(shift);
        Chord c = stepChord(prog_->steps[idx], k, sev);
        if (shift != 0) { c.shift = (int8_t)shift; spellIn(c, k); }
        return c;
    }

    std::string chordName(const Key& k, const Chord& c) const
    {
        if (c.valid() && c.fileRef >= 0)
        {
            const size_t f = (size_t)(c.fileRef >> 8), st = (size_t)(c.fileRef & 255);
            if (f >= files_.size() || st >= files_[f].chords.size()) return "?";
            const std::string& n = files_[f].chords[st].name;
            if (c.shift == 0) return n;
            Key moved = k; moved.root = mod12(k.root + c.shift);
            return moveName(n, c.shift, moved.usesFlats());
        }
        return k.name(c);
    }

    void playChord(const Chord& c, int near, float amp, const Notes* exact = nullptr)
    {
        Notes v;
        if (exact && exact->count > 0)
        {
            // The file's own voicing, as written. Smooth voicing carries on from its upper notes.
            v = *exact;
            prevUpper_.count = 0;
            const int first = (v.count > 2 && v.n[1] - v.n[0] >= 7) ? 1 : 0;
            for (int i = first; i < v.count && prevUpper_.count < 5; ++i) prevUpper_.push(v.n[i]);
        }
        else v = getBool(kSmooth) ? leadVoice(c, prevUpper_, getBool(kRootBass)) : plainVoice(c, near, getBool(kRootBass));
        const int oct = 12 * getInt(kChordOct);
        for (int i = 0; i < v.count; ++i) v.n[i] = mpc::clamp(v.n[i] + oct, 12, 120);
        nowChord_ = c; if (c.degree >= 0) lastDegree_ = c.degree;
        displayDirty_ = true;

        const int key = currentKey_;
        // Arp
        if (getInt(kArp) != 0 && v.count > 1) { arpStart(v, amp, key); return; }
        // Strum
        const float sb = strumBeats(getInt(kStrum));
        if (sb > 0.0f && v.count > 1)
        {
            const int dirSet = getInt(kStrumDir);
            bool down = dirSet == 1;
            if (dirSet == 2) { down = strumAlt_; strumAlt_ = !strumAlt_; }
            const double gap = sb * 60.0 / bpm_ * sampleRate();
            for (int i = 0; i < v.count; ++i)
            {
                const int idx = down ? v.count - 1 - i : i;
                const float a = amp * (1.0f - 0.03f * (float)i);
                if (i == 0) engine_.start(v.n[idx], a, mainSound_, key);
                else schedule(clock_ + curPos_ + (int64_t)(gap * i), v.n[idx], a, key);
            }
            return;
        }
        for (int i = 0; i < v.count; ++i) engine_.start(v.n[i], amp, mainSound_, key);
    }

    void keyUp(int note)
    {
        if (!keyDown_[note]) return;
        keyDown_[note] = false;
        for (int i = 0; i < npending_; ++i) if (pending_[i].owner == note) pending_[i].owner = -1;   // cancel strum notes
        engine_.releaseOwner(note, pedal_);
        if (arp_.on && arp_.owner == note && !getBool(kArpLatch)) arpStop();
    }

    void panic()
    {
        engine_.allOff();
        for (auto& h : keyDown_) h = false;
        npending_ = 0; arpStop(); pedal_ = false;
    }

    // ------------------------------------------------------------------ strum queue
    struct Pending { int64_t at; int note; float amp; int owner; };
    void schedule(int64_t at, int note, float amp, int owner)
    {
        if (npending_ < kMaxPending) pending_[npending_++] = {at, note, amp, owner};
    }

    // ------------------------------------------------------------------ arpeggiator
    struct Arp
    {
        bool on = false;
        int seq[kMaxArp]; int len = 0; int idx = 0;
        int bass = -1; int cur = -1; int owner = -1;
        float amp = 1.0f;
        int64_t nextAt = 0, gateAt = 0;
        long long lastGrid = 0;
    } arp_;

    void arpStart(const Notes& v, float amp, int owner)
    {
        arpStop();
        int sorted[kMaxChordNotes]; int n = v.count;
        for (int i = 0; i < n; ++i) sorted[i] = v.n[i];
        for (int i = 1; i < n; ++i) { int x = sorted[i], j = i - 1; while (j >= 0 && sorted[j] > x) { sorted[j + 1] = sorted[j]; --j; } sorted[j + 1] = x; }
        int first = 0;
        arp_.bass = -1;
        if (n > 2 && sorted[1] - sorted[0] >= 7) { arp_.bass = sorted[0]; first = 1; }   // low root holds underneath
        int up[kMaxArp]; int m = 0;
        const int octs = getInt(kArpOct);
        for (int o = 0; o < octs; ++o) for (int i = first; i < n && m < kMaxArp; ++i) up[m++] = sorted[i] + 12 * o;
        const int mode = getInt(kArp);
        arp_.len = 0;
        if (mode == 2) for (int i = m - 1; i >= 0; --i) arp_.seq[arp_.len++] = up[i];
        else
        {
            for (int i = 0; i < m; ++i) arp_.seq[arp_.len++] = up[i];
            if (mode == 3 && m > 2) for (int i = m - 2; i >= 1 && arp_.len < kMaxArp; --i) arp_.seq[arp_.len++] = up[i];
        }
        arp_.on = true; arp_.idx = 0; arp_.owner = owner; arp_.amp = amp; arp_.cur = -1;
        if (arp_.bass >= 0) engine_.start(arp_.bass, amp, mainSound_, kOwnerArp);
        const int64_t now = clock_ + curPos_;
        arp_.lastGrid = gridAt(curPos_);
        arpStep(now);
    }
    void arpStop()
    {
        if (!arp_.on) return;
        arp_.on = false;
        engine_.releaseOwner(kOwnerArp, false);
    }
    double stepSamples() const { return arpBeats(getInt(kArpRate)) * 60.0 / bpm_ * sampleRate(); }
    long long gridAt(int pos) const
    {
        const double ppq = ppq0_ + pos * beatsPerSample_;
        return (long long)std::floor(ppq / arpBeats(getInt(kArpRate)) + 1e-9);
    }
    void arpStep(int64_t now)
    {
        if (arp_.cur >= 0) engine_.releaseOwnerNote(kOwnerArp, arp_.cur);
        if (arp_.len <= 0) return;
        const int n = getInt(kArp) == 4 ? arp_.seq[(int)(rng() % (uint32_t)arp_.len)] : arp_.seq[arp_.idx++ % arp_.len];
        arp_.cur = n;
        engine_.start(n, arp_.amp, mainSound_, kOwnerArp);
        const double ss = stepSamples();
        arp_.nextAt = now + (int64_t)ss;
        arp_.gateAt = now + (int64_t)(ss * get(kArpGate) * 0.01);
    }

    // Fires strum notes, arp steps and gates that are due at `pos`
    void runTimers(int pos)
    {
        curPos_ = pos;
        const int64_t now = clock_ + pos;
        for (int i = 0; i < npending_;)
        {
            if (pending_[i].at <= now)
            {
                if (pending_[i].owner >= 0 && keyDown_[pending_[i].owner])
                    engine_.start(pending_[i].note, pending_[i].amp, mainSound_, pending_[i].owner);
                pending_[i] = pending_[--npending_];
            }
            else ++i;
        }
        if (!arp_.on) return;
        if (arp_.cur >= 0 && now >= arp_.gateAt) { engine_.releaseOwnerNote(kOwnerArp, arp_.cur); arp_.cur = -1; }
        if (synced_)
        {
            const long long g = gridAt(pos);
            if (g != arp_.lastGrid) { arp_.lastGrid = g; arpStep(now); }
        }
        else if (now >= arp_.nextAt) arpStep(now);
    }
    // The next sample position (in this block) where a timer is due
    int nextTimer(int pos) const
    {
        int64_t best = INT64_MAX;
        const int64_t now = clock_ + pos;
        for (int i = 0; i < npending_; ++i) if (pending_[i].at < best) best = pending_[i].at;
        if (arp_.on)
        {
            if (arp_.cur >= 0 && arp_.gateAt < best) best = arp_.gateAt;
            if (synced_)
            {
                const double div = arpBeats(getInt(kArpRate));
                const double ppq = ppq0_ + pos * beatsPerSample_;
                const double nextLine = (std::floor(ppq / div + 1e-9) + 1.0) * div;
                const int64_t at = now + (int64_t)std::ceil((nextLine - ppq) / beatsPerSample_);
                if (at < best) best = at;
            }
            else if (arp_.nextAt < best) best = arp_.nextAt;
        }
        if (best == INT64_MAX) return INT32_MAX;
        const int64_t rel = best - clock_;
        return rel <= pos ? pos + 1 : (rel > INT32_MAX ? INT32_MAX : (int)rel);
    }

    uint32_t rng() { rng_ = rng_ * 1664525u + 1013904223u; return rng_ >> 8; }

    // ------------------------------------------------------------------ display
    // Publishes the chord names for the UI thread and tells the MPC to re-read them.
    void publishDisplay()
    {
        if (!displayDirty_) return;
        const int64_t minGap = (int64_t)(0.03 * sampleRate());
        if (!quietPublish_ && clock_ - lastNotify_ < minGap) return;
        displayDirty_ = false; lastNotify_ = clock_;

        const bool sev = getBool(kSevenths);
        Chord next;
        if (progLen() > 0) next = progChord(progPos_, sev, nullptr);
        else if (lastDegree_ >= 0) next = key_.diatonic(kNextDegree[lastDegree_], sev);
        FormSpot sp = spot(progPos_);   // STEP counts inside the part; PART says which one
        int nextKey = 0;
        if (free_)                      // Free mode: STEP and NEXT follow the section
        {
            sp.idx = freeStep_; sp.len = (int)free_->size();
            next = mainChord((*free_)[(size_t)freeStep_], sev, nullptr);
            nextKey = next.rootPc + 1;
        }
        freeStepA_.store(freeStep_);
        const uint32_t part = (form_ == 0 || progLen() <= 0) ? 0u
            : (1u << 31) | (sp.bridge ? 1u << 30 : 0u) | (uint32_t)sp.pass | ((uint32_t)sp.passes << 4) | ((uint32_t)(sp.shift + 16) << 8);
        const bool changed = keyA_.load() != key_.root || scaleA_.load() != key_.scale || nowA_.load() != nowChord_.pack()
                          || nextA_.load() != next.pack() || lenA_.load() != sp.len || posA_.load() != sp.idx || partA_.load() != part || shownProg_ != progNow() || shownFile_ != cacheFile_ || freeMoved_
                          || shownKey_ != freeKey_ || shownNextKey_ != nextKey;
        const bool cells = freeMoved_, lit = shownKey_ != freeKey_, stepped = freeStepped_, nextLit = shownNextKey_ != nextKey;
        freeMoved_ = false; freeStepped_ = false; shownKey_ = freeKey_; shownNextKey_ = nextKey;
        if (lit)
        {
            values_[kFreeKey]->store(param(kFreeKey).toNormalised((float)freeKey_), std::memory_order_relaxed);
            if (!quietPublish_) notifyHostParameterChanged(kFreeKey);
        }
        if (nextLit)
        {
            values_[kNextKey]->store(param(kNextKey).toNormalised((float)nextKey), std::memory_order_relaxed);
            if (!quietPublish_) notifyHostParameterChanged(kNextKey);
        }
        bool moved[kFreeCells];         // the keys that now play another chord
        for (int pc = 0; pc < kFreeCells && (cells || stepped); ++pc)
        {
            const int i = free_ ? freeAt(*free_, key_, pc, freeStep_) : -1;
            moved[pc] = cells || i != shownCell_[pc];
            shownCell_[pc] = i;
        }
        shownProg_ = progNow(); shownFile_ = cacheFile_;
        keyA_.store(key_.root); scaleA_.store(key_.scale);
        nowA_.store(nowChord_.pack()); nextA_.store(next.pack());
        lenA_.store(sp.len); posA_.store(sp.idx); partA_.store(part);
        if (quietPublish_) { quietPublish_ = false; stepMoved_ = false; shownLen_ = sp.len; return; }
        if (!changed && !stepMoved_) return;

        // Bump the display parameter so the host re-reads its text
        nowNextCounter_ = (nowNextCounter_ + 1) % 1000;
        for (int d : {(int)kNowNext, (int)kNow, (int)kNext, (int)kPart, (int)kProgChords, (int)kFileChords})
        {
            values_[d]->store(param(d).toNormalised((float)nowNextCounter_), std::memory_order_relaxed);
            notifyHostParameterChanged(d);
        }
        if (cells)   // the keys show other chords
        {
            values_[kSongBpm]->store(param(kSongBpm).toNormalised((float)nowNextCounter_), std::memory_order_relaxed);
            notifyHostParameterChanged(kSongBpm);
            // The first section of another song is the same value: go a fifth off, like STEP below
            sectionNudge_ = !sectionNudge_;
            values_[kSection]->store(param(kSection).toNormalised((float)sectionNow() + (sectionNudge_ ? 0.2f : 0.0f)), std::memory_order_relaxed);
            notifyHostParameterChanged(kSection);
        }
        for (int pc = 0; pc < kFreeCells && (cells || stepped); ++pc)
            if (moved[pc])
            {
                values_[kCell1 + pc]->store(param(kCell1 + pc).toNormalised((float)nowNextCounter_), std::memory_order_relaxed);
                notifyHostParameterChanged(kCell1 + pc);
            }
        if ((stepMoved_ && progLen() > 0) || sp.len != shownLen_)   // a new length redraws "1/4" as "1/3" too
        {
            stepMoved_ = false; shownLen_ = sp.len;
            const int shown = sp.idx + 1 > kMaxSteps ? kMaxSteps : sp.idx + 1;   // long files: the knob tops out at 32
            // The MPC re-reads the text only when the value moves, and step 1 of 4 and step 1 of 3 are the
            // same value: every other time it goes a fifth of a step off (it still rounds to `shown`)
            stepNudge_ = !stepNudge_;
            const float off = !stepNudge_ ? 0.0f : 0.2f / (float)(kMaxSteps - 1);
            const float norm = param(kStep).toNormalised((float)shown);
            values_[kStep]->store(shown == kMaxSteps ? norm - off : norm + off, std::memory_order_relaxed);
            lastStepSeen_ = shown;
            notifyHostParameterChanged(kStep);
        }
    }

    // ------------------------------------------------------------------ state
    Engine engine_;
    Progression progs_[kNumProgPresets];
    const Progression* prog_ = &progs_[0];
    std::vector<ProgFile> files_;            // loaded once in the constructor, read-only afterwards
    std::vector<int> progsByStyle_[kNumStyles];   // per Style: kProgPresets indexes, None first (constructor only)
    std::vector<int> filesByStyle_[kNumStyles];   // per Style: files_ indexes
    std::vector<int> progFree_[kNumProgPresets];  // per built-in progression: all its steps, for Free mode (constructor only)
    const std::vector<int>* free_ = nullptr;      // Free mode's chords right now, null in the other modes
    const std::vector<int>* cacheFree_ = nullptr;
    int cacheFreeFile_ = -2, cacheFreeKey_ = -1, cacheFreeScale_ = -1; bool cacheFreeSev_ = false;
    int freeKey_ = 0, shownKey_ = 0; bool freeMoved_ = false, sectionNudge_ = false;
    int freeStep_ = 0, shownNextKey_ = 0; bool freeStepped_ = false;   // freeStep_: the section's next chord
    int shownCell_[kFreeCells] = {};
    std::atomic<int> freeStepA_{0};
    const ProgFile* file_ = nullptr;
    int cacheFile_ = -2; bool justReset_ = true;
    Key key_;
    int cacheKey_ = -1, cacheScale_ = -1, cacheProg_ = -1; bool cacheSev_ = false;
    int form_ = 0, repeats_ = 3, nowShift_ = 0;   // nowShift_: how far the part you last played in has moved key
    int progPos_ = 0, lastStepSeen_ = 1, lastDegree_ = -1, mainSound_ = 0;
    bool quietPublish_ = false;
    bool stepMoved_ = false, displayDirty_ = true, pedal_ = false, wasPlaying_ = false, strumAlt_ = false, synced_ = false;
    Chord nowChord_;
    Notes prevUpper_;
    bool keyDown_[128] = {};
    Pending pending_[kMaxPending]; int npending_ = 0;
    int64_t clock_ = 0, lockAt_ = -1000000000, lastNotify_ = -1000000000;
    int curPos_ = 0;
    int currentKey_ = 0;   // the physical key a chord belongs to (its note-off releases it)
    double bpm_ = 120.0, ppq0_ = 0.0, beatsPerSample_ = 0.0;
    int nowNextCounter_ = 0;
    int shownLen_ = 0; bool stepNudge_ = false;   // STEP's text: see publishDisplay
    int shownProg_ = -1, shownFile_ = -2;   // what the two chord lines last showed
    uint32_t rng_ = 12345u;

    // Read by the UI thread in formatValue()
    std::atomic<int> keyA_{0}, scaleA_{0}, lenA_{0}, posA_{0};
    std::atomic<uint32_t> nowA_{0}, nextA_{0}, partA_{0};
};

} // namespace

MPC_PLUGIN_ENTRY(ChordStage)
