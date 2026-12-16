#include "FxChain.h"
#include <cmath>
#include <algorithm>

namespace pm
{
const char* driveName (int d) { static const char* n[] = { "Soft", "Hard Clip", "Tube", "Tape", "Fold", "Crush" }; return n[juce::jlimit (0, numDriveTypes - 1, d)]; }

namespace
{
    float shape (int type, float x, float amt)
    {
        switch (type)
        {
            case hardDrive: return juce::jlimit (-1.0f, 1.0f, x);
            case tubeDrive: { const float b = 0.2f * amt; return (std::tanh (x + b) - std::tanh (b)) / (1.0f - std::tanh (b) * std::tanh (b) * 0.5f); }
            case tapeDrive: return x / (1.0f + std::abs (x)) * 1.3f;
            case foldDrive: { float y = x; for (int i = 0; i < 4 && std::abs (y) > 1.0f; ++i) y = (y > 0 ? 2.0f : -2.0f) - y; return y; }
            default: return std::tanh (x);
        }
    }
    void svfRun (float x, float g, float k, float& ic1, float& ic2, float& lp, float& hp)
    {
        const float a1 = 1.0f / (1.0f + g * (g + k)), a2 = g * a1, a3 = g * a2;
        const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2; lp = v2; hp = x - k * v1 - v2;
    }
    inline float readFrac (const std::vector<float>& buf, int writePos, double delaySamples)
    {
        const int size = (int) buf.size();
        double rp = writePos - delaySamples; while (rp < 0) rp += size;
        const int i0 = (int) rp; const float fr = (float) (rp - i0);
        const int i1 = (i0 + 1) % size;
        return buf[(size_t) i0] + fr * (buf[(size_t) i1] - buf[(size_t) i0]);
    }
}

float Saturator::process (int type, float amt, float x)
{
    if (amt < 0.0001f) return x;
    const float g = std::pow (10.0f, (amt * 24.0f) / 20.0f);
    const float comp = juce::jmax (1.0f / std::pow (g, 0.6f), 0.35f);
    float v = x * g;
    if (type == crushDrive)
    {
        const int rateDiv = 1 + (int) (amt * 7.0f);
        const float q = std::pow (2.0f, 16.0f - amt * 11.0f - 1.0f);
        if (hold-- <= 0) { held = std::round (juce::jlimit (-1.0f, 1.0f, v) * q) / q; hold = rateDiv - 1; }
        v = held;
    }
    return shape (type, v, amt) * comp * (1.0f + amt * 0.6f);
}

void FxChain::prepare (double sampleRate, int maxBlock)
{
    sr = sampleRate;
    chL.assign ((size_t) (sr * 0.05), 0.0f); chR.assign ((size_t) (sr * 0.05), 0.0f);
    flL.assign ((size_t) (sr * 0.02), 0.0f); flR.assign ((size_t) (sr * 0.02), 0.0f);
    dL.assign ((size_t) (sr * 4.5), 0.0f); dR.assign ((size_t) (sr * 4.5), 0.0f);
    wetL.assign ((size_t) std::max (maxBlock, 16), 0.0f); wetR.assign ((size_t) std::max (maxBlock, 16), 0.0f);
    rev.setSampleRate (sr);
    reset();
}

void FxChain::reset()
{
    satL = satR = Saturator(); hpL = hpR = lpL = lpR = SVF(); compEnv = 0; limEnv = 0;
    std::fill (chL.begin(), chL.end(), 0.0f); std::fill (chR.begin(), chR.end(), 0.0f);
    std::fill (flL.begin(), flL.end(), 0.0f); std::fill (flR.begin(), flR.end(), 0.0f);
    std::fill (dL.begin(), dL.end(), 0.0f); std::fill (dR.begin(), dR.end(), 0.0f);
    for (auto& a : apL) a = 0; for (auto& a : apR) a = 0; phFbL = phFbR = 0;
    for (auto& ch : eq) for (auto& b : ch) b.z1 = b.z2 = 0;
    rev.reset();
}

void FxChain::setEq (const FxSettings& s)
{
    if (s.eqLow == lastEq[0] && s.eqMid == lastEq[1] && s.eqHigh == lastEq[2]) return;
    lastEq[0] = s.eqLow; lastEq[1] = s.eqMid; lastEq[2] = s.eqHigh;
    for (int ch = 0; ch < 2; ++ch)
    {
        auto norm = [] (Biquad& b, double c0, double c1, double c2, double d0, double d1, double d2) { b.b0 = c0 / d0; b.b1 = c1 / d0; b.b2 = c2 / d0; b.a1 = d1 / d0; b.a2 = d2 / d0; };
        { const double A = std::pow (10.0, s.eqLow / 40.0), w = 2 * juce::MathConstants<double>::pi * 150.0 / sr, c = std::cos (w), sn = std::sin (w) / 2 * std::sqrt (2.0), sA = 2 * std::sqrt (A) * sn;
          norm (eq[ch][0], A * ((A + 1) - (A - 1) * c + sA), 2 * A * ((A - 1) - (A + 1) * c), A * ((A + 1) - (A - 1) * c - sA), (A + 1) + (A - 1) * c + sA, -2 * ((A - 1) + (A + 1) * c), (A + 1) + (A - 1) * c - sA); }
        { const double A = std::pow (10.0, s.eqMid / 40.0), w = 2 * juce::MathConstants<double>::pi * 1000.0 / sr, al = std::sin (w) / (2 * 0.8), c = std::cos (w);
          norm (eq[ch][1], 1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A); }
        { const double A = std::pow (10.0, s.eqHigh / 40.0), w = 2 * juce::MathConstants<double>::pi * 8000.0 / sr, c = std::cos (w), sn = std::sin (w) / 2 * std::sqrt (2.0), sA = 2 * std::sqrt (A) * sn;
          norm (eq[ch][2], A * ((A + 1) + (A - 1) * c + sA), -2 * A * ((A - 1) + (A + 1) * c), A * ((A + 1) + (A - 1) * c - sA), (A + 1) - (A - 1) * c + sA, 2 * ((A - 1) - (A + 1) * c), (A + 1) - (A - 1) * c - sA); }
    }
}

void FxChain::process (float* L, float* R, int n, const FxSettings& s)
{
    if ((int) wetL.size() < n) { wetL.resize ((size_t) n); wetR.resize ((size_t) n); }
    setEq (s);
    const bool eqOn = std::abs (s.eqLow) > 0.01f || std::abs (s.eqMid) > 0.01f || std::abs (s.eqHigh) > 0.01f;
    const float fSm = 1.0f - std::exp (-1.0f / (0.010f * (float) sr));
    const float hpT = std::log (std::clamp (s.hp, 20.0f, 20000.0f)), lpT = std::log (std::clamp (s.lp, 20.0f, 20000.0f));
    const float thr = juce::Decibels::decibelsToGain (-6.0f - 24.0f * s.comp), makeup = juce::Decibels::decibelsToGain (10.0f * s.comp);
    const float att = std::exp (-1.0f / (0.005f * (float) sr)), relc = std::exp (-1.0f / (0.12f * (float) sr));
    const double spb = 60.0 / std::max (20.0, s.bpm) * sr;
    const int dly = std::clamp ((int) std::round (delayBeats (s.delayTime) * spb), 1, (int) dL.size() - 1);
    const float fb = std::clamp (s.feedback, 0.0f, 0.9f);
    const float kLp = 1.0f - std::exp (-2.0f * 3.14159265f * 7000.0f / (float) sr);

    for (int i = 0; i < n; ++i)
    {
        float l = L[i], r = R[i];
        // 1 Distortion
        if (s.dist > 0.001f) { l = satL.process (s.distType, s.dist, l); r = satR.process (s.distType, s.dist, r); }
        // 2 Filter (smooth, for automation)
        hpSm = std::exp (std::log (hpSm) + fSm * (hpT - std::log (hpSm)));
        lpSm = std::exp (std::log (lpSm) + fSm * (lpT - std::log (lpSm)));
        {
            const float hpMix = std::clamp ((hpSm - 20.5f) / 10.0f, 0.0f, 1.0f), lpMix = std::clamp ((19900.0f - lpSm) / 1900.0f, 0.0f, 1.0f);
            float a, b, lo, hi;
            if (hpMix > 0) { const float g = (float) std::tan (3.14159265 * std::min ((double) hpSm, 0.45 * sr) / sr);
                             svfRun (l, g, 1.4142f, hpL.ic1, hpL.ic2, lo, a); svfRun (r, g, 1.4142f, hpR.ic1, hpR.ic2, lo, b); l += hpMix * (a - l); r += hpMix * (b - r); }
            if (lpMix > 0) { const float g = (float) std::tan (3.14159265 * std::min ((double) lpSm, 0.45 * sr) / sr);
                             svfRun (l, g, 1.4142f, lpL.ic1, lpL.ic2, a, hi); svfRun (r, g, 1.4142f, lpR.ic1, lpR.ic2, b, hi); l += lpMix * (a - l); r += lpMix * (b - r); }
        }
        // 3 EQ
        if (eqOn) { l = eq[0][2].run (eq[0][1].run (eq[0][0].run (l))); r = eq[1][2].run (eq[1][1].run (eq[1][0].run (r))); }
        // 4 Compressor (4:1, stereo linked)
        if (s.comp > 0.001f)
        {
            const float pk = std::max (std::abs (l), std::abs (r));
            compEnv = pk > compEnv ? att * compEnv + (1 - att) * pk : relc * compEnv + (1 - relc) * pk;
            float g = 1.0f;
            if (compEnv > thr) g = std::pow (compEnv / thr, 1.0f / 4.0f - 1.0f);
            l *= g * makeup; r *= g * makeup;
        }
        // 5 Chorus
        if (s.chorus > 0.001f)
        {
            chL[(size_t) chPos] = l; chR[(size_t) chPos] = r;
            chPh += 0.6 / sr; if (chPh >= 1) chPh -= 1;
            const double mL = 0.012 * sr + 0.004 * sr * std::sin (6.2831853 * chPh), mR = 0.012 * sr + 0.004 * sr * std::cos (6.2831853 * chPh);
            const float wl = readFrac (chL, chPos, mL), wr = readFrac (chR, chPos, mR);
            if (++chPos >= (int) chL.size()) chPos = 0;
            l = l * (1.0f - 0.35f * s.chorus) + wl * 0.6f * s.chorus; r = r * (1.0f - 0.35f * s.chorus) + wr * 0.6f * s.chorus;
        }
        // 6 Phaser (4 all-pass stages)
        if (s.phaser > 0.001f)
        {
            phPh += 0.4 / sr; if (phPh >= 1) phPh -= 1;
            const double fc = 300.0 * std::pow (10.0, 1.0 + std::sin (6.2831853 * phPh)) / 10.0 * 1.0;     // ~30 Hz..3 kHz sweep
            const float t = (float) std::tan (3.14159265 * std::clamp (fc, 100.0, 0.45 * sr) / sr), c = (t - 1.0f) / (t + 1.0f);
            auto chain = [&] (float x, float* st, float& fbk) { float y = x + 0.5f * fbk; for (int k = 0; k < 4; ++k) { const float o = c * y + st[k]; st[k] = y - c * o; y = o; } fbk = y; return y; };
            const float pl = chain (l, apL, phFbL), pr = chain (r, apR, phFbR);
            l = l + 0.7f * s.phaser * pl; r = r + 0.7f * s.phaser * pr;
            l *= 1.0f / (1.0f + 0.35f * s.phaser); r *= 1.0f / (1.0f + 0.35f * s.phaser);
        }
        // 7 Flanger
        if (s.flanger > 0.001f)
        {
            flPh += 0.25 / sr; if (flPh >= 1) flPh -= 1;
            const double d = (0.001 + 0.0025 * (1.0 + std::sin (6.2831853 * flPh))) * sr;
            const float wl = readFrac (flL, flPos, d), wr = readFrac (flR, flPos, d + 0.0003 * sr);
            flL[(size_t) flPos] = l + 0.5f * wl; flR[(size_t) flPos] = r + 0.5f * wr;
            if (++flPos >= (int) flL.size()) flPos = 0;
            l = l * (1.0f - 0.3f * s.flanger) + wl * 0.6f * s.flanger; r = r * (1.0f - 0.3f * s.flanger) + wr * 0.6f * s.flanger;
        }
        // 8 Delay (ping-pong, in time)
        {
            int rd = dPos - dly; if (rd < 0) rd += (int) dL.size();
            const float yl = dL[(size_t) rd], yr = dR[(size_t) rd];
            const float send = s.delay > 0.001f ? 0.5f * (l + r) : 0.0f;
            dLp1 += kLp * (yr - dLp1); dLp2 += kLp * (yl - dLp2);
            dL[(size_t) dPos] = send + dLp1 * fb; dR[(size_t) dPos] = dLp2 * fb;
            if (++dPos >= (int) dL.size()) dPos = 0;
            l += yl * s.delay; r += yr * s.delay;
        }
        // 9 Width
        if (std::abs (s.width - 1.0f) > 0.001f) { const float m = 0.5f * (l + r), sd = 0.5f * (l - r) * s.width; l = m + sd; r = m - sd; }
        L[i] = l; R[i] = r;
    }
    // 10 Space
    if (s.space > 0.001f)
    {
        juce::Reverb::Parameters rp; rp.roomSize = 0.3f + 0.68f * s.spaceSize; rp.damping = 0.45f; rp.wetLevel = 0.33f; rp.dryLevel = 0.0f; rp.width = 1.0f;
        rev.setParameters (rp);
        std::copy (L, L + n, wetL.begin()); std::copy (R, R + n, wetR.begin());
        rev.processStereo (wetL.data(), wetR.data(), n);
        for (int i = 0; i < n; ++i) { L[i] += wetL[(size_t) i] * s.space * 1.4f; R[i] += wetR[(size_t) i] * s.space * 1.4f; }
    }
    // safety limiter: never above -1 dBFS
    for (int i = 0; i < n; ++i)
    {
        const float pk = std::max (std::abs (L[i]), std::abs (R[i]));
        limEnv = std::max (pk, limEnv * (float) std::exp (-1.0 / (0.08 * sr)));
        if (limEnv > 0.89f) { const float g = 0.89f / limEnv; L[i] *= g; R[i] *= g; }
        if (! std::isfinite (L[i]) || ! std::isfinite (R[i])) { L[i] = R[i] = 0; reset(); }
    }
}
} // namespace pm
