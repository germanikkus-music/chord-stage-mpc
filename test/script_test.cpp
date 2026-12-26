// script_test.cpp - plays a scripted MIDI performance into the native Chord Stage build,
// writes the whole render to a WAV, and checks that the audio holds the right chords.
//
// It loads the plugin like a host (VSTPluginMain, the SDK's own VST2 ABI header), sets
// parameters by name, sends note on/off at exact sample positions with a transport that
// can be playing, and reads the "Now / Next" display text after each chord.
// Pitch check: Tone 0 makes the E.Piano a pure sine, so a Hann-windowed Goertzel scan of
// every MIDI note finds exactly the notes that sound.
//
// Build + run: test/run.sh   (exit code 0 = every check passed)

#include "mpc_vst2_abi.h"
#include "../src/progfile.h"

#include <dlfcn.h>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <set>
#include <algorithm>
#include <string>
#include <vector>

static const double kSR = 44100.0;
static const int kBlock = 128;
static VstTimeInfo gTime;
static bool gPlaying = false;
static double gBpm = 120.0;
static int64_t gSample = 0;

// What the plugin told the host, per parameter: the MPC re-reads a value's text only when the value moves
static float gTold[256]; static int gMoves[256];
static VstIntPtr host(AEffect*, VstInt32 op, VstInt32 idx, VstIntPtr, void*, float opt)
{
    switch (op)
    {
        case audioMasterAutomate:
            if (idx >= 0 && idx < 256) { if (gTold[idx] != opt) ++gMoves[idx]; gTold[idx] = opt; }
            return 1;
        case audioMasterVersion: return 2400;
        case audioMasterGetTime:
            std::memset(&gTime, 0, sizeof(gTime));
            gTime.sampleRate = kSR; gTime.samplePos = (double)gSample; gTime.tempo = gBpm;
            gTime.ppqPos = (double)gSample / kSR * gBpm / 60.0;
            gTime.barStartPos = std::floor(gTime.ppqPos / 4.0) * 4.0;
            gTime.timeSigNumerator = 4; gTime.timeSigDenominator = 4;
            gTime.flags = kVstTempoValid | kVstPpqPosValid | kVstBarsValid | kVstTimeSigValid | (gPlaying ? kVstTransportPlaying : 0);
            return (VstIntPtr)&gTime;
        default: return 0;
    }
}

struct Plug
{
    AEffect* e = nullptr;
    std::vector<std::string> names;
    VstIntPtr d(VstInt32 op, VstInt32 i = 0, VstIntPtr v = 0, void* p = nullptr, float o = 0) { return e->dispatcher(e, op, i, v, p, o); }
    int idx(const char* name)
    {
        for (size_t i = 0; i < names.size(); ++i) if (names[i] == name) return (int)i;
        std::fprintf(stderr, "no parameter %s\n", name); std::exit(1);
    }
    std::string display(const char* name) { char b[256] = {0}; d(effGetParamDisplay, idx(name), 0, b); return b; }
    // Sets a parameter to the first normalised value whose display text equals `text`
    void setText(const char* name, const char* text)
    {
        const int i = idx(name);
        for (int k = 0; k <= 2000; ++k)
        {
            e->setParameter(e, i, (float)k / 2000.0f);
            char b[256] = {0}; d(effGetParamDisplay, i, 0, b);
            if (std::string(b) == text) return;
        }
        // Numbers on a fine (log) scale may never show exactly: take the closest one
        char* end = nullptr; const double want = std::strtod(text, &end);
        if (end != text)
        {
            int best = -1; double bestErr = 1e30;
            for (int k = 0; k <= 20000; ++k)
            {
                e->setParameter(e, i, (float)k / 20000.0f);
                char b[256] = {0}; d(effGetParamDisplay, i, 0, b);
                const double v = std::strtod(b, nullptr), err = std::fabs(v - want);
                if (err < bestErr) { bestErr = err; best = k; }
            }
            if (bestErr <= 0.02 * std::fabs(want) + 0.5) { e->setParameter(e, i, (float)best / 20000.0f); return; }
        }
        std::fprintf(stderr, "could not set %s to %s\n", name, text); std::exit(1);
    }
};

static std::vector<float> L, R;
struct Ev { int64_t at; uint8_t s, d1, d2; };
static std::vector<Ev> queue;

static void renderN(Plug& p, int64_t frames)
{
    const int64_t end = gSample + frames;
    float bl[kBlock], br[kBlock];
    while (gSample < end)
    {
        const int n = (int)std::min<int64_t>(kBlock, end - gSample);
        std::vector<VstMidiEvent> mev; std::vector<Ev> keep;
        for (const Ev& q : queue)
        {
            if (q.at < gSample + n)
            {
                VstMidiEvent m; std::memset(&m, 0, sizeof(m));
                m.type = kVstMidiType; m.byteSize = sizeof(m); m.deltaFrames = (VstInt32)std::max<int64_t>(0, q.at - gSample);
                m.midiData[0] = (char)q.s; m.midiData[1] = (char)q.d1; m.midiData[2] = (char)q.d2;
                mev.push_back(m);
            }
            else keep.push_back(q);
        }
        queue = keep;
        std::vector<char> buf(sizeof(VstEvents) + sizeof(VstEvent*) * (mev.size() + 2));
        VstEvents* evs = (VstEvents*)buf.data(); evs->numEvents = (VstInt32)mev.size();
        for (size_t i = 0; i < mev.size(); ++i) evs->events[i] = (VstEvent*)&mev[i];
        p.d(effProcessEvents, 0, 0, evs);
        std::memset(bl, 0, sizeof(bl)); std::memset(br, 0, sizeof(br));
        float* outs[2] = {bl, br};
        p.e->processReplacing(p.e, nullptr, outs, n);
        for (int i = 0; i < n; ++i) { L.push_back(bl[i]); R.push_back(br[i]); }
        gSample += n;
    }
}
static void render(Plug& p, double seconds) { renderN(p, (int64_t)std::llround(seconds * kSR)); }
static void noteOn(int note, double inSec = 0) { queue.push_back({gSample + (int64_t)(inSec * kSR), 0x90, (uint8_t)note, 100}); }
static void noteOff(int note, double inSec = 0) { queue.push_back({gSample + (int64_t)(inSec * kSR), 0x80, (uint8_t)note, 0}); }

// Notes sounding in [start, start + N) samples
static std::set<int> detect(int64_t start, int N, float rel = 0.3f)
{
    std::vector<double> amp(128, 0.0);
    double mx = 0;
    for (int note = 28; note <= 100; ++note)
    {
        const double f = 440.0 * std::pow(2.0, (note - 69) / 12.0);
        const double w = 2.0 * std::cos(2.0 * M_PI * f / kSR);
        double s1 = 0, s2 = 0;
        for (int i = 0; i < N; ++i)
        {
            const double hann = 0.5 - 0.5 * std::cos(2.0 * M_PI * i / (N - 1));
            const int64_t k = start + i;
            const double x = k < (int64_t)L.size() ? 0.5 * (L[(size_t)k] + R[(size_t)k]) : 0.0;
            const double s = x * hann + w * s1 - s2; s2 = s1; s1 = s;
        }
        amp[(size_t)note] = std::sqrt(s1 * s1 + s2 * s2 - w * s1 * s2);
        if (amp[(size_t)note] > mx) mx = amp[(size_t)note];
    }
    std::set<int> out;
    if (mx < 1e-3 * N * 0.01) return out;   // silence
    // a note counts when it is a local peak (short windows smear a tone into its neighbours)
    for (int note = 28; note <= 100; ++note)
        if (amp[(size_t)note] > rel * mx && (N >= 32768 || (amp[(size_t)note] >= amp[(size_t)note - 1] && amp[(size_t)note] >= amp[(size_t)note + 1]))) out.insert(note);
    return out;
}
static std::string fmt(const std::set<int>& s)
{
    static const char* nm[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    std::string o; for (int n : s) { if (!o.empty()) o += " "; o += nm[n % 12] + std::to_string(n / 12 - 1); }
    return o.empty() ? "(silence)" : o;
}

static void writeWav(const char* path, size_t from, size_t to)
{
    FILE* f = std::fopen(path, "wb");
    if (!f) return;
    const uint32_t frames = (uint32_t)(to - from), dataBytes = frames * 4, riff = 36 + dataBytes, fmtLen = 16, sr = (uint32_t)kSR, br = sr * 4;
    const uint16_t pcm = 1, ch = 2, ba = 4, bits = 16;
    std::fwrite("RIFF", 1, 4, f); std::fwrite(&riff, 4, 1, f); std::fwrite("WAVEfmt ", 1, 8, f);
    std::fwrite(&fmtLen, 4, 1, f); std::fwrite(&pcm, 2, 1, f); std::fwrite(&ch, 2, 1, f); std::fwrite(&sr, 4, 1, f);
    std::fwrite(&br, 4, 1, f); std::fwrite(&ba, 2, 1, f); std::fwrite(&bits, 2, 1, f);
    std::fwrite("data", 1, 4, f); std::fwrite(&dataBytes, 4, 1, f);
    for (size_t i = from; i < to; ++i)
    {
        int16_t v[2] = {(int16_t)std::lround(std::fmax(-1.0, std::fmin(1.0, L[i])) * 32767.0),
                        (int16_t)std::lround(std::fmax(-1.0, std::fmin(1.0, R[i])) * 32767.0)};
        std::fwrite(v, 2, 2, f);
    }
    std::fclose(f);
    std::printf("wrote %s (%.1f s)\n", path, frames / kSR);
}

static int failures = 0, checks = 0;
static size_t soundsFrom = 0, soundsTo = 0;
static void expectNotes(const char* what, const std::set<int>& got, const std::set<int>& want)
{
    ++checks;
    const bool ok = got == want;
    if (!ok) ++failures;
    std::printf("  %-4s %-34s got %-26s want %s\n", ok ? "PASS" : "FAIL", what, fmt(got).c_str(), fmt(want).c_str());
}
static void expectText(const char* what, const std::string& got, const std::string& want)
{
    ++checks;
    const bool ok = got == want;
    if (!ok) ++failures;
    std::printf("  %-4s %-34s shows \"%s\"%s\n", ok ? "PASS" : "FAIL", what, got.c_str(), ok ? "" : (" want \"" + want + "\"").c_str());
}

// Hold `key` for 1 s, check the chord in the steady part, then release and wait
static void chord(Plug& p, int key, const std::set<int>& want, const char* label, const char* nowNext = nullptr)
{
    const int64_t t0 = gSample;
    noteOn(key);
    render(p, 1.0);
    if (nowNext) expectText((std::string(label) + " Now / Next").c_str(), p.display("Now / Next"), nowNext);
    noteOff(key);
    render(p, 0.15);
    expectNotes(label, detect(t0 + (int64_t)(0.2 * kSR), 32768), want);
}

int main(int argc, char** argv)
{
    if (argc < 3) { std::fprintf(stderr, "usage: script_test <plugin.dylib> <out.wav>\n"); return 1; }
    void* lib = dlopen(argv[1], RTLD_NOW);
    if (!lib) { std::fprintf(stderr, "dlopen: %s\n", dlerror()); return 1; }
    typedef AEffect* (*Entry)(audioMasterCallback);
    Entry entry = (Entry)dlsym(lib, "VSTPluginMain");
    Plug p; p.e = entry(host);
    p.d(effSetSampleRate, 0, 0, nullptr, (float)kSR); p.d(effSetBlockSize, 0, kBlock); p.d(effOpen);
    for (int i = 0; i < p.e->numParams; ++i) { char b[64] = {0}; p.d(effGetParamName, i, 0, b); p.names.push_back(b); }
    p.d(effSetProgram, 0, 0);
    p.d(effMainsChanged, 0, 1); p.d(effStartProcess);

    // Test sound: pure sine E.Piano, no chorus, flat envelope, quick release
    p.setText("Tone", "0"); p.setText("Chorus", "0"); p.setText("Vel Sens", "0");
    p.setText("Attack", "1"); p.setText("Decay", "10000"); p.setText("Sustain", "100"); p.setText("Release", "10");
    render(p, 0.1);

    std::printf("A. Chords mode, C major, root position (Smooth off)\n");
    p.setText("Smooth", "Off");
    chord(p, 60, {48, 60, 64, 67}, "C4 key -> C", "C > F");
    chord(p, 62, {50, 62, 65, 69}, "D4 key -> Dm", "Dm > G");
    chord(p, 61, {48, 60, 64, 67}, "C#4 (wrong key) -> C");
    chord(p, 67, {55, 67, 71, 74}, "G4 key -> G");
    chord(p, 71, {59, 71, 74, 77}, "B4 key -> Bdim");
    p.setText("7ths", "On");
    chord(p, 69, {57, 69, 72, 76, 79}, "7ths: A4 key -> Am7", "Am7 > Fmaj7");
    p.setText("7ths", "Off");

    std::printf("B. Sloppy mode, A minor, Andalusian (Am G F E)\n");
    p.setText("Key", "A"); p.setText("Scale", "Minor"); p.setText("Progression", "Andalusian"); p.setText("Mode", "Sloppy");
    render(p, 0.05);
    expectText("before playing", p.display("Now / Next"), "- > Am");
    chord(p, 57, {45, 57, 60, 64}, "A3 -> Am", "Am > G");
    chord(p, 55, {43, 55, 59, 62}, "G3 -> G", "G > F");
    chord(p, 54, {41, 53, 57, 60}, "F#3 (sloppy) -> F", "F > E");
    chord(p, 52, {40, 52, 56, 59}, "E3 -> E major (from the prog)", "E > Am");
    expectText("Step after 4 chords", p.display("Step"), "1/4");
    chord(p, 62, {50, 62, 65, 69}, "D4 (not next) -> Dm in key", "Dm > Am");

    std::printf("C. Chord lock, C major, Jazz ii-V (Dm7 G7 Cmaj7 Cmaj7)\n");
    p.setText("Key", "C"); p.setText("Scale", "Major"); p.setText("Progression", "Jazz ii-V"); p.setText("Mode", "Lock");
    render(p, 0.05);
    chord(p, 60, {}, "C4 while Dm7 is next -> silent");
    chord(p, 62, {50, 62, 65, 69, 72}, "D4 -> Dm7", "Dm7 > G7");
    chord(p, 67, {55, 67, 71, 74, 77}, "G4 -> G7", "G7 > Cmaj7");
    chord(p, 72, {60, 72, 76, 79, 83}, "C5 -> Cmaj7");
    chord(p, 61, {48, 60, 64, 67, 71}, "C#4 (snaps to C) -> Cmaj7", "Cmaj7 > Dm7");
    chord(p, 62, {50, 62, 65, 69, 72}, "D4 -> Dm7 again", "Dm7 > G7");
    p.e->setParameter(p.e, p.idx("Restart"), 1.0f);
    render(p, 0.1);
    expectText("Restart -> back to step 1", p.display("Now / Next"), "- > Dm7");
    expectText("Restart -> Step", p.display("Step"), "1/4");
    expectText("Restart button pops back up", p.display("Restart"), "Off");
    chord(p, 62, {50, 62, 65, 69, 72}, "after Restart: D4 -> Dm7", "Dm7 > G7");

    std::printf("D. Smooth voicing, Sloppy, Pop (C G Am F)\n");
    p.setText("Progression", "Pop"); p.setText("Mode", "Sloppy"); p.setText("Smooth", "On");
    render(p, 0.05);
    // leadVoice: C starts near G3; then each chord takes the closest inversion
    chord(p, 60, {36, 55, 60, 64}, "C -> C2 + G3 C4 E4");
    chord(p, 67, {43, 55, 59, 62}, "G -> G2 + G3 B3 D4");
    chord(p, 69, {45, 57, 60, 64}, "Am -> A2 + A3 C4 E4");
    chord(p, 65, {41, 57, 60, 65}, "F -> F2 + A3 C4 F4", "F > C");

    std::printf("E. Bass zone below C3, Fifth style, C major\n");
    p.setText("Progression", "None"); p.setText("Mode", "Chords"); p.setText("Smooth", "Off");
    p.setText("Bass Split", "C3"); p.setText("Bass Style", "Single");
    render(p, 0.05);
    chord(p, 40, {40}, "E2 -> E2 bass");
    chord(p, 42, {41}, "F#2 (wrong) -> F2 bass");
    p.setText("Bass Style", "Fifth");
    chord(p, 43, {43, 50}, "G2 fifth -> G2 + D3");
    chord(p, 60, {48, 60, 64, 67}, "C4 above the zone -> C chord");
    p.setText("Bass Split", "Off");

    std::printf("F. Strum 1/16 Up at 120 BPM (one note every 125 ms)\n");
    p.setText("Strum", "1/16");
    {
        const int64_t t0 = gSample;
        noteOn(60); render(p, 0.8); noteOff(60); render(p, 0.15);
        const std::set<int> w[4] = {{48}, {48, 60}, {48, 60, 64}, {48, 60, 64, 67}};
        for (int k = 0; k < 4; ++k)
        {
            char lbl[64]; std::snprintf(lbl, sizeof lbl, "strum %d-%d ms", 125 * k + 20, 125 * k + 113);
            expectNotes(lbl, detect(t0 + (int64_t)((0.125 * k + 0.02) * kSR), 4096), w[k]);
        }
    }
    p.setText("Strum", "Off");

    std::printf("G. Arp Up 1/8, transport playing at 120 BPM (steps on the MPC grid)\n");
    p.setText("Arp", "Up"); p.setText("Arp Rate", "1/8"); p.setText("Arp Gate", "100");
    {
        // Start the transport on a beat boundary, then press 0.1 s (= 0.2 beats) late
        const int64_t beat = (int64_t)(kSR / 2.0);
        renderN(p, (beat - gSample % beat) % beat);
        gPlaying = true;
        render(p, 0.1);
        const int64_t gridStart = gSample - (int64_t)(0.1 * kSR);   // ppq of a 1/8 line
        noteOn(60); render(p, 1.6); noteOff(60); render(p, 0.2);
        gPlaying = false;
        // First note plays at once; the next ones land on the 1/8 lines (every 0.25 s)
        expectNotes("arp first step (at the press)", detect(gridStart + (int64_t)(0.12 * kSR), 4096, 0.45f), {48, 60});
        const int seq[5] = {64, 67, 60, 64, 67};
        for (int k = 0; k < 5; ++k)
        {
            char lbl[64]; std::snprintf(lbl, sizeof lbl, "arp step on 1/8 line %d", k + 1);
            expectNotes(lbl, detect(gridStart + (int64_t)((0.25 * (k + 1) + 0.03) * kSR), 4096, 0.45f), {48, seq[k]});
        }
    }

    std::printf("H. Progression files from Content/Progressions (exact MPC voicings)\n");
    p.setText("Arp", "Off"); p.setText("Progression", "None"); p.setText("Mode", "Sloppy");
    p.setText("Key", "C"); p.setText("Scale", "Major");
    expectText("Prog File slot 1", (p.e->setParameter(p.e, p.idx("Prog File"), 1.0f / 100.0f), p.display("Prog File")), "Gymnopedie No 1");
    p.setText("Prog File", "Test Eb");
    render(p, 0.05);
    expectText("picking the file sets Key", p.display("Key"), "Eb");
    expectText("and Scale (Chromatic -> best fit)", p.display("Scale"), "Major");
    expectText("before playing", p.display("Now / Next"), "- > Ebmaj7");
    chord(p, 63, {39, 55, 58, 62}, "Eb4 -> D#maj7 as written", "Ebmaj7 > Cmin9");
    expectText("big Now display", p.display("Now"), "Ebmaj7");
    expectText("big Next display", p.display("Next"), "Cmin9");
    chord(p, 61, {36, 58, 62, 63, 67}, "C#4 (snaps to C) -> Cmin9", "Cmin9 > Ab/C");
    chord(p, 56, {36, 56, 60, 63}, "Ab3 -> G#/C as Ab/C", "Ab/C > Bb7");
    expectText("Step", p.display("Step"), "4/4");
    p.setText("Mode", "Lock");
    chord(p, 63, {}, "Lock: Eb while Bb7 is next -> silent");
    chord(p, 58, {46, 56, 58, 62, 65}, "Lock: Bb3 -> A#7 as Bb7", "Bb7 > Ebmaj7");
    // D is in Eb major so it does not snap; a half step from Eb still counts
    chord(p, 62, {39, 55, 58, 62}, "Lock: D4 (half step off) -> Ebmaj7", "Ebmaj7 > Cmin9");
    chord(p, 66, {}, "Lock: F#4 (3 steps off) -> silent");
    p.setText("Mode", "Sloppy");
    chord(p, 61, {36, 58, 62, 63, 67}, "Sloppy: C#4 -> Cmin9 (exact first)", "Cmin9 > Ab/C");
    chord(p, 57, {36, 56, 60, 63}, "Sloppy: A3 (half step off) -> Ab/C", "Ab/C > Bb7");
    p.setText("Mode", "Lock");
    {
        // A saved project remembers the file by name
        void* chunk = nullptr; const VstIntPtr n = p.d(effGetChunk, 0, 0, &chunk);
        std::vector<char> saved((char*)chunk, (char*)chunk + n);
        p.setText("Prog File", "None");
        p.d(effSetChunk, 0, (VstIntPtr)saved.size(), saved.data());
        expectText("project reload keeps the file", p.display("Prog File"), "Test Eb");
        render(p, 0.05);
    }
    p.setText("Prog File", "Gymnopedie No 1");
    render(p, 0.05);
    expectText("Gymnopedie sets Key", p.display("Key"), "D");
    chord(p, 67, {43, 59, 62, 66}, "Gymnopedie G3 -> Gmaj7 as written", "Gmaj7 > Dmaj7");

    std::printf("H2. Style: the preset's style decides what Progression and Prog File offer\n");
    {
        auto atSlot = [&p](const char* name, int i, float steps) {
            p.e->setParameter(p.e, p.idx(name), (float)i / steps); return p.display(name); };
        p.setText("Prog File", "None");
        expectText("Style starts at All", p.display("Style"), "All");
        expectText("All: Progression 7", atSlot("Progression", 7, 100.0f), "Neo Soul");
        expectText("All: file 2", atSlot("Prog File", 2, 100.0f), "R&B Test");
        p.setText("Style", "Neo Soul & R&B");
        expectText("Neo Soul: Progression 1", atSlot("Progression", 1, 100.0f), "Jazz ii-V");
        expectText("Neo Soul: Progression 3", atSlot("Progression", 3, 100.0f), "Neo Soul");
        expectText("Neo Soul: Progression 4 (last)", atSlot("Progression", 4, 100.0f), "R&B 9ths");
        expectText("Neo Soul: past the last", atSlot("Progression", 5, 100.0f), "- 5");
        expectText("Neo Soul: file 1 is the R&B file", atSlot("Prog File", 1, 100.0f), "R&B Test");
        expectText("Neo Soul: no file 2", atSlot("Prog File", 2, 100.0f), "Empty 2");
        p.setText("Style", "Blues & Gospel");
        expectText("Blues: Progression 3", atSlot("Progression", 3, 100.0f), "Blues 12");
        expectText("Blues: no files", atSlot("Prog File", 1, 100.0f), "Empty 1");
        p.setText("Style", "Other");
        expectText("Other: file 1", atSlot("Prog File", 1, 100.0f), "Test Eb");
        expectText("Other: songs aren't in it", atSlot("Prog File", 2, 100.0f), "Empty 2");
        expectText("Other: only None", atSlot("Progression", 1, 100.0f), "- 1");
        // Neo Soul Lock preset: Style Neo Soul & R&B, Progression 3, Lock
        p.setText("Prog File", "None");
        p.setText("Style", "Neo Soul & R&B"); p.setText("Progression", "Neo Soul"); p.setText("Mode", "Lock");
        p.setText("Key", "C"); p.setText("Scale", "Major"); p.setText("7ths", "On");
        render(p, 0.05);
        expectText("Neo Soul plays its own chords", p.display("Now / Next"), "- > Fmaj7");
        p.setText("Prog File", "R&B Test");
        render(p, 0.05);
        expectText("the style's file plays", p.display("Now / Next"), "- > Ebmaj7");
        {
            void* chunk = nullptr; const VstIntPtr n = p.d(effGetChunk, 0, 0, &chunk);
            std::vector<char> saved((char*)chunk, (char*)chunk + n);
            p.setText("Style", "All"); p.setText("Prog File", "None");
            p.d(effSetChunk, 0, (VstIntPtr)saved.size(), saved.data());
            expectText("project reload keeps the style", p.display("Style"), "Neo Soul & R&B");
            expectText("and the style's file", p.display("Prog File"), "R&B Test");
            render(p, 0.05);
        }
        // Every preset with a progression: its Style and position (presets.json) give the right name
        struct PresetProg { const char *preset, *style; int prog; const char* name; };
        static const PresetProg presetProgs[] = {
            {"Sloppy Pop", "Pop", 1, "Pop"},
            {"Neo Soul Lock", "Neo Soul & R&B", 3, "Neo Soul"},
            {"Blues Lock", "Blues & Gospel", 3, "Blues 12"},
            {"Wurli Soul", "Neo Soul & R&B", 3, "Neo Soul"},
            {"Bell Ballad", "Pop", 5, "Royal Road"},
            {"Gospel Organ", "Blues & Gospel", 2, "Gospel"},
            {"Minor Pad", "Trap & Minor", 1, "Minor Pop"},
            {"Syn Pad Lock", "Neo Soul & R&B", 4, "R&B 9ths"},
            {"Strings Strum", "Pop", 4, "Canon"},
            {"Lo-fi Keys", "Lo-fi & Hip Hop", 2, "Turnaround"},
            {"Trap Bells", "Trap & Minor", 3, "Dark Minor"},
            {"House Stabs", "House & EDM", 3, "Minor Pop"},
            {"Reggaeton Keys", "Reggaeton & Latin", 2, "Minor Pop"},
        };
        p.setText("Prog File", "None");
        for (const PresetProg& x : presetProgs)
        {
            p.setText("Style", x.style);
            expectText((std::string("preset ") + x.preset).c_str(), atSlot("Progression", x.prog, 100.0f), x.name);
        }
        {
            // A 1.7.0 project: Progression was 0..15 then, so its saved 0..1 value means something else now
            p.setText("Style", "Blues & Gospel"); atSlot("Progression", 2, 100.0f);
            void* chunk = nullptr; const VstIntPtr n = p.d(effGetChunk, 0, 0, &chunk);
            std::vector<char> old((char*)chunk, (char*)chunk + n);
            const std::string id = std::string(1, (char)4) + "prog";
            const auto at = std::search(old.begin(), old.end(), id.begin(), id.end());
            const float norm = 2.0f / 15.0f;
            std::memcpy(&*at + 5 + 4, &norm, 4);
            atSlot("Progression", 0, 100.0f);
            p.d(effSetChunk, 0, (VstIntPtr)old.size(), old.data());
            expectText("1.7.0 project keeps its progression", p.display("Progression"), "Gospel");
            render(p, 0.05);
        }
        // Trap Bells and House Stabs: their first chords as the test script lists them
        p.setText("Prog File", "None"); p.setText("Mode", "Sloppy");
        p.setText("Style", "Trap & Minor"); p.setText("Key", "F"); p.setText("Scale", "Minor"); p.setText("7ths", "Off");
        p.setText("Progression", "Dark Minor"); render(p, 0.05);
        expectText("Trap Bells starts on Fm", p.display("Now / Next"), "- > Fm");
        p.setText("Style", "House & EDM"); p.setText("Key", "A"); p.setText("7ths", "On");
        p.setText("Progression", "Minor Pop"); render(p, 0.05);
        expectText("House Stabs starts on Am7", p.display("Now / Next"), "- > Am7");
        p.setText("Key", "C"); p.setText("Scale", "Major");
        p.setText("Prog File", "None"); p.setText("Style", "All"); p.setText("Progression", "None"); p.setText("7ths", "Off");
    }

    std::printf("H2b. Chord names keep their file when there are more than 64 files\n");
    {
        cs::Chord c; c.rootPc = 0; bool ok = true;
        for (int f = 0; f < cs::kMaxFiles; ++f) for (int st : {0, 7, 255}) for (int sh = -12; sh <= 12; ++sh)
        {
            c.fileRef = (int16_t)((f << 8) | st); c.shift = (int8_t)sh;
            const cs::Chord u = cs::Chord::unpack(c.pack());
            if (u.fileRef != c.fileRef || u.shift != c.shift) ok = false;
        }
        expectText("file, step and key change survive", ok ? "yes" : "no", "yes");
    }

    std::printf("H3. Song Form: repeats, key changes and a bridge\n");
    {
        auto play = [&p](int key) { noteOn(key); render(p, 0.3); noteOff(key); render(p, 0.1); return p.display("Now") + " | " + p.display("Part") + " " + p.display("Step") + " | " + p.display("Next"); };
        auto start = [&p](const char* form, const char* reps, const char* mode) {
            p.setText("Mode", mode); p.setText("Song Form", form); p.setText("Repeats", reps);
            p.e->setParameter(p.e, p.idx("Restart"), 1.0f); render(p, 0.1); };
        p.setText("Prog File", "None"); p.setText("Style", "All"); p.setText("Key", "C"); p.setText("Scale", "Major"); p.setText("7ths", "Off");
        p.setText("Progression", "Pop"); render(p, 0.05);   // C G Am F
        expectText("Song Form starts Off", p.display("Song Form"), "Off");
        expectText("Repeats starts at 3", p.display("Repeats"), "3");
        expectText("no part when Off", p.display("Part"), "-");

        start("Full Song", "2", "Lock");
        expectText("Full Song starts", p.display("Part") + " " + p.display("Step") + " " + p.display("Next"), "Main 1/2 1/4 C");
        play(60); play(67); play(69);
        expectText("end of pass 1", play(65), "F | Main 2/2 1/4 | C");
        play(60); play(67); play(69);
        expectText("then the bridge", play(65), "F | Bridge 1/4 | F");
        expectText("bridge IV", play(65), "F | Bridge 2/4 | G");
        expectText("bridge V", play(67), "G | Bridge 3/4 | Em");
        expectText("bridge iii", play(64), "Em | Bridge 4/4 | Am");
        expectText("bridge vi, then a step down", play(69), "Am | Main in Bb 1/4 | Bb");
        chord(p, 58, {46, 58, 62, 65}, "Bb plays Bb F and D");
        expectText("then F", p.display("Next"), "F");
        play(65);
        expectText("Gm", p.display("Next"), "Gm"); play(67);
        expectText("last chord, then home", play(63), "Eb | Main 1/4 | C");
        play(60); play(67); play(69);
        expectText("the form starts over", play(65), "F | Main 1/2 1/4 | C");

        // Lock: a recorded part keeps pressing the home key's keys and the chords move by themselves
        start("Step Down", "1", "Lock");
        play(60); play(67); play(69); play(65);
        expectText("home key C plays Bb", play(60), "Bb | Main in Bb 2/4 | F");
        expectText("home key G plays F", play(67), "F | Main in Bb 3/4 | Gm");
        expectText("home key A plays Gm", play(69), "Gm | Main in Bb 4/4 | Eb");
        expectText("home key F plays Eb, back to the top", play(65), "Eb | Main 1/4 | C");
        start("Step Down", "1", "Lock");
        play(60); play(67); play(69); play(65);
        expectText("Lock still blocks other keys", play(64), "F | Main in Bb 1/4 | Bb");

        start("Lift Twice", "1", "Sloppy");
        play(60); play(67); play(69);
        expectText("lift 1", play(65), "F | Main in Db 1/4 | Db");
        play(61); play(68); play(70);
        expectText("lift 2", play(66), "Gb | Main in D 1/4 | D");
        expectText("sharps in D", play(62), "D | Main in D 2/4 | A");
        start("Step Up", "1", "Chords");
        play(60); play(67); play(69); play(65);
        expectText("Chords mode moves on into the new key", play(62), "D | Main in D 2/4 | A");
        expectText("own chords use the new key", play(64), "Em | Main in D 2/4 | A");
        start("Up a 4th", "1", "Lock");
        play(60); play(67); play(69);
        expectText("up a 4th", play(65), "F | Main in F 1/4 | F");

        // Files: the exact notes move, and so do the names
        p.setText("Prog File", "Test Eb"); render(p, 0.05);
        start("Step Down", "1", "Lock");
        play(63); play(60); play(56);
        expectText("file, a step down", play(58), "Bb7 | Main in Db 1/4 | Dbmaj7");
        chord(p, 61, {37, 53, 56, 60}, "file voicing a step down", "Dbmaj7 > Bbmin9");
        play(58);
        expectText("slash chord name moves", p.display("Next"), "Gb/Bb");
        {
            void* chunk = nullptr; const VstIntPtr n = p.d(effGetChunk, 0, 0, &chunk);
            std::vector<char> saved((char*)chunk, (char*)chunk + n);
            p.setText("Song Form", "Off"); p.setText("Repeats", "3");
            p.d(effSetChunk, 0, (VstIntPtr)saved.size(), saved.data());
            expectText("project keeps Song Form", p.display("Song Form") + " " + p.display("Repeats"), "Step Down 1");
            render(p, 0.05);
        }
        // Step stays inside the part; turning the form off mid-song goes back to a plain loop
        p.setText("Prog File", "None"); p.setText("Key", "C"); render(p, 0.05);
        start("Step Down", "1", "Lock");
        play(60); play(67); play(69); play(65);
        p.e->setParameter(p.e, p.idx("Step"), 2.0f / 31.0f); render(p, 0.1);
        expectText("Step jumps inside the part", p.display("Part") + " " + p.display("Step") + " " + p.display("Next"), "Main in Bb 3/4 Gm");
        p.setText("Song Form", "Off"); render(p, 0.1);
        expectText("Off again", p.display("Part"), "-");
        p.setText("Scale", "Minor"); p.setText("Progression", "Minor Pop"); render(p, 0.05);
        start("Bridge", "1", "Lock");
        play(60); play(68); play(63);
        expectText("minor bridge starts on VI", play(70), "Bb | Bridge 1/4 | Ab");
        p.setText("Song Form", "Off"); p.setText("Repeats", "3"); p.setText("Progression", "None"); p.setText("Scale", "Major"); render(p, 0.05);
    }

    std::printf("H4. The actual chords under the Progression and Prog File names\n");
    {
        p.setText("Prog File", "None"); p.setText("Style", "All"); p.setText("Progression", "None"); render(p, 0.05);
        expectText("None", p.display("Prog Chords") + " " + p.display("File Chords"), "- -");
        static const char* const lines[][2] = {
            {"Pop", "I V vi IV"}, {"Doo-Wop", "I vi IV V"}, {"Sad Pop", "vi IV I V"}, {"Canon", "I V vi iii IV I IV V"},
            {"Jazz ii-V", "ii7 V7 Imaj7"}, {"Turnaround", "Imaj7 vi7 ii7 V7"}, {"Neo Soul", "IVmaj7 iii7 ii7 Imaj7"},
            {"R&B 9ths", "ii9 V9 Imaj9 vi9"}, {"Royal Road", "IVmaj7 V7 iii7 vi7"}, {"Gospel", "I I7 IV iv I vi ii7 V7"},
            {"Blues 12", "I7 IV7 I7 V7 IV7 I7 V7"}, {"Minor Pop", "i bVI bIII bVII"}, {"Andalusian", "i bVII bVI V"},
            {"Dark Minor", "i iv bVI V"}, {"Rock bVII", "I bVII IV I"}};
        for (auto& l : lines) { p.setText("Progression", l[0]); expectText(l[0], p.display("Prog Chords"), l[1]); }
        // The MPC only re-reads the text when the value moves
        const float before = p.e->getParameter(p.e, p.idx("Prog Chords")); 
        p.setText("Progression", "Pop"); render(p, 0.1);
        expectText("the screen is told to redraw", p.e->getParameter(p.e, p.idx("Prog Chords")) != before ? "yes" : "no", "yes");
        p.setText("Style", "Blues & Gospel"); p.e->setParameter(p.e, p.idx("Progression"), 0.02f);
        expectText("follows the style", p.display("Progression") + ": " + p.display("Prog Chords"), "Gospel: I I7 IV iv I vi ii7 V7");
        p.setText("Style", "All"); p.setText("Prog File", "Test Eb"); render(p, 0.1);
        expectText("a file's chords by name", p.display("File Chords"), "Ebmaj7 Cmin9 Ab/C Bb7");
        {
            const float was = p.e->getParameter(p.e, p.idx("Prog Chords"));
            p.setText("Progression", "Canon"); render(p, 0.1);
            expectText("redraws with a file picked too", p.e->getParameter(p.e, p.idx("Prog Chords")) != was ? "yes" : "no", "yes");
        }
        p.setText("Prog File", "Gymnopedie No 1"); render(p, 0.1);
        expectText("a long file is cut at a whole chord", p.display("File Chords"), "Gmaj7 Dmaj7 Gmaj7 Dmaj7 ..");
        std::printf("       Gymnopedie: %s\n", p.display("File Chords").c_str());
        p.setText("Prog File", "None"); p.setText("Progression", "None"); p.setText("Key", "C"); p.setText("Scale", "Major"); render(p, 0.1);
    }

    std::printf("H5. STEP's count is redrawn when the progression's length changes\n");
    {
        const int st = p.idx("Step");
        auto redrawn = [&p, st](const char* what, const char* param, const char* val, const char* step) {
            gTold[st] = p.e->getParameter(p.e, st);
            const int was = gMoves[st];
            p.setText(param, val); render(p, 0.1);
            expectText(what, std::string(gMoves[st] > was ? "redrawn " : "stale ") + p.display("Step"), std::string("redrawn ") + step); };
        p.setText("Progression", "Neo Soul"); render(p, 0.1);
        redrawn("Neo Soul to Canon", "Progression", "Canon", "1/8");
        redrawn("Canon to Blues 12", "Progression", "Blues 12", "1/12");
        redrawn("to a file", "Prog File", "Test Eb", "1/4");
        redrawn("back to the progression", "Prog File", "None", "1/12");
        redrawn("to None", "Progression", "None", "-");
        redrawn("and back", "Progression", "Pop", "1/4");
        p.setText("Key", "C"); p.setText("Scale", "Major"); p.setText("Mode", "Lock"); p.setText("7ths", "Off"); render(p, 0.1);
        noteOn(60); render(p, 0.3); noteOff(60); render(p, 0.1);
        expectText("still plays step 1 once", p.display("Now / Next"), "C > G");
        expectText("then step 2", p.display("Step"), "2/4");
        {
            void* chunk = nullptr; const VstIntPtr n = p.d(effGetChunk, 0, 0, &chunk);
            std::vector<char> saved((char*)chunk, (char*)chunk + n);
            p.setText("Progression", "None");
            p.d(effSetChunk, 0, (VstIntPtr)saved.size(), saved.data()); render(p, 0.1);
            expectText("project reload keeps the progression", p.display("Progression"), "Pop");
        }
        p.setText("Mode", "Chords"); p.setText("Progression", "None"); p.setText("Key", "C"); p.setText("Scale", "Major"); render(p, 0.1);
    }

    std::printf("H6. Free Play: a song's own chords from their root keys, by section\n");
    {
        auto keysLine = [&p]() { std::string s; for (int i = 1; i <= 12; ++i) s += (i > 1 ? " " : "") + p.display(("Key " + std::to_string(i)).c_str()); return s; };
        auto section = [&p](int i) { p.e->setParameter(p.e, p.idx("Section"), (float)i / 100.0f); render(p, 0.1); };
        p.setText("Style", "Free Play"); p.setText("Mode", "Free"); p.e->setParameter(p.e, p.idx("Prog File"), 0.01f); render(p, 0.1);
        expectText("only songs are offered", p.display("Prog File"), "Gymnopedie No 1");
        p.e->setParameter(p.e, p.idx("Prog File"), 0.03f); render(p, 0.1);
        expectText("and nothing else", p.display("Prog File"), "Empty 3");
        gTold[p.idx("Section")] = p.e->getParameter(p.e, p.idx("Section")); const int was = gMoves[p.idx("Section")];
        const int cellsWas = gMoves[p.idx("Key 1")];
        p.e->setParameter(p.e, p.idx("Prog File"), 0.02f); render(p, 0.1);
        expectText("the second song", p.display("Prog File"), "Song Test");
        expectText("Section and the keys are redrawn", gMoves[p.idx("Section")] > was && gMoves[p.idx("Key 1")] > cellsWas ? "yes" : "no", "yes");
        expectText("key from the song", p.display("Key") + " " + p.display("Scale"), "G Major");
        expectText("tempo from the song", p.display("Song BPM"), "96");
        auto lights = [&p]() { return p.display("Free Key") + " " + p.display("Next Key"); };
        expectText("first section", p.display("Section") + " " + p.display("Part") + " " + p.display("Step") + " " + p.display("Next") + " " + lights(), "Verse Verse 1/13 G 0 8");
        expectText("each chord on its root key (keys C to B)", keysLine(), "Cmaj7 - D/F# - Em7 - - G - Am7 - -");
        const int stepWas = gMoves[p.idx("Step")], cWas = gMoves[p.idx("Key 1")], gWas = gMoves[p.idx("Key 8")];
        chord(p, 55, {43, 59, 62, 67}, "G key: G", "G > D/F#");
        expectText("the G key moves on to its next chord", keysLine(), "Cmaj7 - D/F# - Em7 - - G/D - Am7 - -");
        expectText("G lit, D up next", lights() + " " + p.display("Step"), "8 3 2/13");
        expectText("only the key that changed is redrawn", gMoves[p.idx("Step")] > stepWas && gMoves[p.idx("Key 8")] > gWas && gMoves[p.idx("Key 1")] == cWas ? "yes" : "no", "yes");
        chord(p, 50, {42, 57, 62, 66}, "D key: D/F#, by its root, not its bass");
        chord(p, 76, {40, 59, 62, 64, 67}, "E in any octave: Em7");
        chord(p, 43, {50, 59, 62, 67}, "G: now G/D");
        chord(p, 72, {48, 59, 64, 67}, "C: Cmaj7");
        chord(p, 55, {47, 59, 62, 67}, "G: G/B");
        chord(p, 57, {45, 57, 60, 64, 67}, "A: Am7");
        chord(p, 62, {50, 57, 60, 62, 67}, "D: D7sus4");
        chord(p, 62, {50, 57, 60, 62, 66}, "D: D7");
        chord(p, 60, {48, 59, 64, 67}, "jump back to C: Cmaj7");
        chord(p, 67, {47, 59, 62, 67}, "the song carries on from there: G/B");
        chord(p, 54, {}, "F#, the bass of D/F#: silent");
        chord(p, 65, {}, "F: no chord there, silent");
        chord(p, 71, {}, "B: silent");
        expectText("a silent key moves nothing", p.display("Next") + " " + p.display("Step"), "Am7 7/13");
        p.setText("Restart", "On"); render(p, 0.1);
        expectText("Restart: back to the section's first chord", p.display("Step") + " " + p.display("Next") + " " + p.display("Restart") + " " + lights(), "1/13 G Off 0 8");
        chord(p, 64, {40, 59, 62, 64, 67}, "Em7 first");
        section(1);
        expectText("Chorus starts at its first chord", p.display("Section") + ": " + keysLine() + " " + p.display("Step"), "Chorus: C - D - Em - - G - - - Bm 1/7");
        chord(p, 48, {48, 60, 64, 67}, "C: C");
        chord(p, 48, {48, 64, 67, 72}, "C again: the song's second C");
        chord(p, 59, {47, 62, 66, 71}, "B: Bm");
        section(2);
        expectText("Long", p.display("Section") + ": " + keysLine(), "Long: C - Dm - Em F - G - Am - Bdim");
        section(1); section(2);
        for (int k : {60, 62, 64, 65, 67, 69, 71, 60, 62, 64, 65, 67, 69, 71}) { noteOn(k); render(p, 0.1); noteOff(k); render(p, 0.1); }
        expectText("14 chords in order", p.display("Now") + " " + p.display("Next") + " " + p.display("Step"), "B7 Cm 15/15");
        chord(p, 60, {48, 60, 63, 67}, "the 15th: Cm, then round to the top", "Cm > C");
        // Bbmaj7 from Bb, or from B because no chord of the progression has B as its root
        p.setText("Prog File", "None"); p.setText("Style", "All"); p.setText("Key", "F"); p.setText("Progression", "Pop"); render(p, 0.1);
        expectText("flat roots answer to their letter too", keysLine(), "C - Dm - - F - - - - Bb Bb");
        noteOn(59); render(p, 0.2); expectText("B plays Bb", p.display("Now"), "Bb"); noteOff(59); render(p, 0.1);
        noteOn(58); render(p, 0.2); expectText("Bb plays Bb", p.display("Now"), "Bb"); noteOff(58); render(p, 0.1);
        p.setText("Style", "Free Play"); p.e->setParameter(p.e, p.idx("Prog File"), 0.02f); render(p, 0.1);
        section(2);
        section(9);
        expectText("the dial stops at the last section", p.display("Section") + " " + std::to_string((int)std::lround(p.e->getParameter(p.e, p.idx("Section")) * 100)), "Long 2");
        {
            void* chunk = nullptr; const VstIntPtr n = p.d(effGetChunk, 0, 0, &chunk);
            std::vector<char> saved((char*)chunk, (char*)chunk + n);
            section(0); p.setText("Mode", "Chords");
            p.d(effSetChunk, 0, (VstIntPtr)saved.size(), saved.data()); p.d(effMainsChanged, 0, 0); p.d(effMainsChanged, 0, 1); render(p, 0.1);
            expectText("project keeps song and section", p.display("Prog File") + " " + p.display("Mode") + " " + p.display("Section"), "Song Test Free Long");
        }
        p.e->setParameter(p.e, p.idx("Prog File"), 0.01f); render(p, 0.1);
        expectText("another song starts on its first section", p.display("Section") + " " + p.display("Song BPM"), "Intro 70");
        p.setText("Mode", "Lock"); render(p, 0.1);
        expectText("the same song in Lock, in order", keysLine().substr(0, 5) + " " + p.display("Part") + " " + p.display("Next"), "- - - - Gmaj7");
        p.setText("Mode", "Free"); p.setText("Prog File", "None"); render(p, 0.1);
        p.setText("Key", "C"); render(p, 0.1);
        expectText("no song", p.display("Section") + " " + keysLine().substr(0, 5), "- - - -");
        chord(p, 62, {50, 62, 65, 69}, "no song: every key plays its own chord (Dm)");
        p.setText("Style", "All"); p.setText("Progression", "Blues 12"); render(p, 0.1);
        expectText("works on a built-in progression", p.display("Section") + ": " + keysLine().substr(0, 14), "All: C7 - - - - F7 ");
        noteOn(53); render(p, 0.3); noteOff(53); render(p, 0.1);
        expectText("F7 from F", p.display("Now"), "F7");
        p.setText("Mode", "Chords"); p.setText("Progression", "None"); p.setText("Key", "C"); p.setText("Scale", "Major"); render(p, 0.1);
    }

    std::printf("I. Every sound: C Am F G with the normal settings (also written to the sounds demo WAV)\n");
    p.setText("Prog File", "None"); p.setText("Mode", "Chords"); p.setText("Key", "C"); p.setText("Scale", "Major");
    p.setText("Tone", "50"); p.setText("Chorus", "30"); p.setText("Vel Sens", "70");
    p.setText("Attack", "2"); p.setText("Decay", "2500"); p.setText("Sustain", "30"); p.setText("Release", "350");   // the defaults
    render(p, 0.3);
    const size_t soundsFrom0 = L.size();
    double epRms = 0;
    const char* sounds[] = {"E.Piano", "Pad", "Strings", "Organ", "Piano", "Syn Keys", "Wurli", "Bell EP", "Syn Pad"};
    for (const char* snd : sounds)
    {
        p.setText("Sound", snd);
        const size_t from = L.size();
        for (int key : {60, 69, 65, 67}) { noteOn(key); render(p, 0.7); noteOff(key); render(p, 0.05); }
        render(p, 0.6);
        // Level of the first chord (C) once it has settled in
        double sum = 0, peak = 0; size_t n = 0;
        for (size_t i = from; i < L.size(); ++i) peak = std::fmax(peak, std::fabs(L[i]) + 0.0);
        for (size_t i = from + (size_t)(0.35 * kSR); i < from + (size_t)(0.7 * kSR); ++i) { sum += L[i] * L[i]; ++n; }
        const double rms = std::sqrt(sum / (double)n);
        if (std::string(snd) == "E.Piano") epRms = rms;
        const double rel = 20.0 * std::log10(rms / epRms), pk = 20.0 * std::log10(peak);
        ++checks;
        const bool ok = rms > 1e-3 && peak < 0.99 && std::fabs(rel) <= 9.0;
        if (!ok) ++failures;
        std::printf("  %-4s %-10s level %+5.1f dB vs E.Piano, peak %5.1f dBFS\n", ok ? "PASS" : "FAIL", snd, rel, pk);
    }
    soundsFrom = soundsFrom0; soundsTo = L.size();

    p.d(effStopProcess); p.d(effMainsChanged, 0, 0); p.d(effClose);

    writeWav(argv[2], 0, L.size());
    if (argc > 3) writeWav(argv[3], soundsFrom, soundsTo);
    std::printf("%s: %d checks, %d failed\n", failures ? "FAIL" : "PASS", checks, failures);
    return failures ? 1 : 0;
}
