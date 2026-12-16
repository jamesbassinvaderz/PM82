#pragma once
// PM82 – the 11 FX: distortion, filter, EQ, compressor, chorus, unison (in the synth), phaser, flanger, delay, width, space.

#include <juce_audio_basics/juce_audio_basics.h>
#include <vector>

namespace pm
{
constexpr int kNumDelayTimes = 7;
inline double delayBeats (int i) { static const double b[] = { 0.25, 1.0 / 3.0, 0.5, 0.75, 1.0, 1.5, 2.0 }; return b[juce::jlimit (0, 6, i)]; }
inline const char* delayName (int i) { static const char* n[] = { "1/16", "1/8 T", "1/8", "1/8 D", "1/4", "1/4 D", "1/2" }; return n[juce::jlimit (0, 6, i)]; }
enum DriveType { softDrive, hardDrive, tubeDrive, tapeDrive, foldDrive, crushDrive, numDriveTypes };
const char* driveName (int d);

struct FxSettings
{
    double bpm = 126;
    int distType = softDrive; float dist = 0;                  // 0..1
    float hp = 20, lp = 20000;                                 // Hz
    float eqLow = 0, eqMid = 0, eqHigh = 0;                    // dB
    float comp = 0, chorus = 0, phaser = 0, flanger = 0;       // 0..1
    float delay = 0; int delayTime = 3; float feedback = 0.35f;
    float width = 1.0f;                                        // 0..2
    float space = 0, spaceSize = 0.5f;                         // 0..1
};

struct Saturator { float held = 0; int hold = 0; float process (int type, float amount01, float x); };

class FxChain
{
public:
    void prepare (double sampleRate, int maxBlock);
    void process (float* left, float* right, int n, const FxSettings& s);
    void reset();
private:
    struct Biquad { double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
                    float run (float x) { const double y = b0 * x + z1; z1 = b1 * x - a1 * y + z2; z2 = b2 * x - a2 * y; return (float) y; } };
    struct SVF { float ic1 = 0, ic2 = 0; };
    void setEq (const FxSettings& s);
    double sr = 48000;
    Saturator satL, satR;
    SVF hpL, hpR, lpL, lpR; float hpSm = 20, lpSm = 20000;
    Biquad eq[2][3]; float lastEq[3] = { 99, 99, 99 };
    float compEnv = 0;
    std::vector<float> chL, chR; int chPos = 0; double chPh = 0;        // chorus
    float apL[4] {}, apR[4] {}; double phPh = 0; float phFbL = 0, phFbR = 0;   // phaser
    std::vector<float> flL, flR; int flPos = 0; double flPh = 0;        // flanger
    std::vector<float> dL, dR; int dPos = 0; float dLp1 = 0, dLp2 = 0;  // delay
    juce::Reverb rev; std::vector<float> wetL, wetR;
    float limEnv = 0;
};
} // namespace pm
