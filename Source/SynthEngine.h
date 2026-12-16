#pragma once
// PM82 – Auto Synth. A polyphonic synth with built-from-scratch presets, STAB chords in key,
// and your own samples. Written from scratch for Pianoman Productions.

#include <juce_audio_basics/juce_audio_basics.h>
#include <array>
#include <atomic>
#include <memory>
#include <vector>

namespace pm
{
enum Wave { wSaw, wSquare, wPulse, wTri, wSine, wOrgan, wHouseOrgan, wPiano, wEPiano, wBell, wNoise, numWaves };
enum Category { cBass, cStab, cLead, cPad, cPluck, cOrgan, cPiano, cFX, numCategories };
enum Genre { gUKG, gHouse, gTrance, gDnb, numGenres };
const char* categoryName (int c);
const char* genreName (int g);
enum Source { srcSynth = 0, srcSample, srcLayer };
enum LfoDest { lfoPitch = 0, lfoFilter, lfoVolume, lfoPan };

// The sound itself (fixed per preset)
struct OscSettings
{
    int w1 = wSaw, w2 = -1;          // -1 = no second oscillator
    float semi2 = 0, fine2 = 0;      // osc 2 offset (semitones, cents)
    float mix = 0.5f;                // 0 = osc 1 .. 1 = osc 2
    float noise = 0;                 // 0..1
    float pw = 0.3f;                 // pulse width
    float pitchEnv = 0, pitchMs = 0; // pitch starts this many semitones away and glides to the note
};

// Everything the knobs control
struct SynthSettings
{
    float attack = 2, decay = 300, sustain = 0.8f, release = 200;            // ms, ms, 0..1, ms
    int   filterType = 0;                                                    // 0 LP, 1 BP, 2 HP
    float cutoff = 8000, res = 0.15f, fenv = 0, keyFollow = 0.3f;            // Hz, 0..1, -1..1, 0..1
    float fA = 2, fD = 300, fS = 0.5f, fR = 200;
    float lfoRate = 4, lfoDepth = 0; int lfoDest = lfoFilter;
    float sub = 0, drive = 0;                                                // 0..1
    bool  mono = false; float glide = 0;                                     // ms
    float velBright = 0.4f;                                                  // 0..1
    int   unison = 1; float detune = 10;                                     // voices, cents
    float level = -6;                                                        // dB
    int   source = srcSynth; float layerMix = 0.5f; int sampleRoot = 60;
    float bend = 0;                                                          // pitch wheel, semitones
    float modWheel = 0;                                                      // 0..1, turns the LFO up
};

struct SampleData { juce::AudioBuffer<float> buf; double rate = 44100.0; juce::String name; };

class SynthEngine
{
public:
    static constexpr int kMaxVoices = 16, kMaxUnison = 7;
    void prepare (double sampleRate, int maxBlock);
    void setOsc (const OscSettings& o) { std::atomic_store (&osc, std::make_shared<const OscSettings> (o)); }
    void setSample (std::shared_ptr<const SampleData> s) { std::atomic_store (&sample, std::move (s)); }
    std::shared_ptr<const SampleData> getSample() const { return std::atomic_load (&sample); }
    void setSettings (const SynthSettings& s) { set = s; }

    void noteOn (int note, float velocity, int tag);     // tag = the key that started it (STAB chords share one tag)
    void noteOff (int tag);
    void allNotesOff();
    void render (float* left, float* right, int n);       // adds into the buffers
    int  activeVoices() const;

private:
    struct Voice
    {
        bool on = false, released = false; int note = 60, tag = -1; float vel = 1; uint64_t age = 0;
        double freq = 440, target = 440, t = 0;
        std::array<double, kMaxUnison> ph1 {}, ph2 {};
        double subPh = 0, samplePos = 0;
        float ampEnv = 0, filEnv = 0; int ampStage = 0, filStage = 0;     // 0 attack 1 decay 2 sustain 3 release
        float ic1L = 0, ic2L = 0, ic1R = 0, ic2R = 0, g = 0.5f, k = 1.4f; int coefCount = 0;
        // per-voice helpers for the piano / e-piano / bell waves (updated once per sample)
        bool pianoInit = false; std::array<float, 10> pA {}, pD {}; std::array<double, 10> pR {};
        float epIdx = 0, tine = 0, bellIdx = 0, click = 0;
    };
    float oscValue (int wave, double& ph, double inc, const Voice& v, float pw, float noise);
    void stepEnv (float& env, int& stage, float a, float d, float s, float r, bool released);

    double sr = 48000.0;
    SynthSettings set;
    std::shared_ptr<const OscSettings> osc = std::make_shared<OscSettings>();
    std::shared_ptr<const SampleData> sample;
    std::array<Voice, kMaxVoices> voices;
    uint64_t counter = 0;
    double lfoPh = 0; float bendSm = 0;
    std::vector<int> monoStack;
    uint32_t rng = 22222;
};

// STAB mode: white key -> chord (I..VII) in the key. Returns the notes (empty for black keys).
std::vector<int> stabChord (int note, int keyRoot, bool major, bool seventh);
juce::String chordName (int degree, int keyRoot, bool major, bool seventh);   // e.g. "Fm", "Gdim", "Abmaj7"
juce::String romanNumeral (int degree, bool major, bool seventh);
int estimateRootNote (const juce::AudioBuffer<float>& buf, double rate);      // for loaded samples
} // namespace pm
