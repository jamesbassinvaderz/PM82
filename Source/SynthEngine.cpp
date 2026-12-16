#include "SynthEngine.h"
#include <cmath>
#include <algorithm>

namespace pm
{
const char* categoryName (int c) { static const char* n[] = { "BASS", "STAB", "LEAD", "PAD", "PLUCK", "ORGAN", "PIANO", "FX" }; return n[juce::jlimit (0, numCategories - 1, c)]; }
const char* genreName (int g) { static const char* n[] = { "UKG / Speed Garage / Bassline", "Piano House / Tech House", "Trance / Hard House", "DnB / Breaks" }; return n[juce::jlimit (0, numGenres - 1, g)]; }

namespace
{
    constexpr double kTwoPi = 6.283185307179586;
    struct SineTable
    {
        static constexpr int N = 4096;
        float t[N + 1];
        SineTable() { for (int i = 0; i <= N; ++i) t[i] = (float) std::sin (kTwoPi * i / N); }
        inline float operator() (double cycles) const
        {
            double f = cycles - std::floor (cycles);
            const double x = f * N; const int i = (int) x; const float fr = (float) (x - i);
            return t[i] + fr * (t[i + 1] - t[i]);
        }
    };
    const SineTable sine;
    inline double fract (double x) { return x - std::floor (x); }
    inline float blep (double t, double dt)
    {
        if (dt <= 0) return 0.0f;
        if (t < dt) { t /= dt; return (float) (t + t - t * t - 1.0); }
        if (t > 1.0 - dt) { t = (t - 1.0) / dt; return (float) (t * t + t + t + 1.0); }
        return 0.0f;
    }
    const int scaleMaj[7] = { 0, 2, 4, 5, 7, 9, 11 }, scaleMin[7] = { 0, 2, 3, 5, 7, 8, 10 };
    inline int scaleSemis (bool major, int degree) { return (major ? scaleMaj : scaleMin)[((degree % 7) + 7) % 7] + 12 * (degree >= 0 ? degree / 7 : (degree - 6) / 7); }
    const char* noteNames[12] = { "C", "Db", "D", "Eb", "E", "F", "Gb", "G", "Ab", "A", "Bb", "B" };
}

void SynthEngine::prepare (double sampleRate, int)
{
    sr = sampleRate;
    for (auto& v : voices) v = Voice();
    monoStack.clear();
}

void SynthEngine::allNotesOff() { for (auto& v : voices) if (v.on) { v.released = true; v.ampStage = 3; v.filStage = 3; } monoStack.clear(); }

int SynthEngine::activeVoices() const { int n = 0; for (auto& v : voices) n += v.on ? 1 : 0; return n; }

void SynthEngine::noteOn (int note, float vel, int tag)
{
    const double f = 440.0 * std::pow (2.0, (note - 69) / 12.0);
    if (set.mono)
    {
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), note), monoStack.end());
        monoStack.push_back (note);
        for (auto& v : voices)
            if (v.on && ! v.released)
            {   // legato: glide to the new note, no retrigger
                v.note = note; v.tag = tag; v.target = f; if (set.glide <= 0.5f) v.freq = f; v.vel = vel;
                return;
            }
        for (auto& v : voices) if (v.on) { v.on = false; }
    }
    Voice* use = nullptr;
    for (auto& v : voices) if (! v.on) { use = &v; break; }
    if (use == nullptr) { use = &voices[0]; for (auto& v : voices) if (v.age < use->age) use = &v; }   // steal the oldest
    Voice& v = *use;
    const double keep = v.on ? v.freq : f;
    v = Voice();
    v.on = true; v.note = note; v.tag = tag; v.vel = vel; v.age = ++counter;
    v.target = f; v.freq = (set.mono && set.glide > 0.5f) ? keep : f;
    for (int u = 0; u < kMaxUnison; ++u)
    {
        rng = rng * 1664525u + 1013904223u; v.ph1[(size_t) u] = (rng >> 8) / 16777216.0;
        rng = rng * 1664525u + 1013904223u; v.ph2[(size_t) u] = (rng >> 8) / 16777216.0;
    }
    if (set.unison == 1) { v.ph1[0] = 0; v.ph2[0] = 0; }
}

void SynthEngine::noteOff (int tag)
{
    if (set.mono)
    {
        monoStack.erase (std::remove (monoStack.begin(), monoStack.end(), tag), monoStack.end());
        for (auto& v : voices)
            if (v.on && ! v.released && v.tag == tag)
            {
                if (! monoStack.empty()) { const int n = monoStack.back(); v.note = n; v.tag = n; v.target = 440.0 * std::pow (2.0, (n - 69) / 12.0); if (set.glide <= 0.5f) v.freq = v.target; }
                else { v.released = true; v.ampStage = 3; v.filStage = 3; }
            }
        return;
    }
    for (auto& v : voices) if (v.on && ! v.released && v.tag == tag) { v.released = true; v.ampStage = 3; v.filStage = 3; }
}

float SynthEngine::oscValue (int wave, double& ph, double inc, const Voice& v, float pw, float)
{
    const double p = fract (ph);
    float y = 0.0f;
    switch (wave)
    {
        case wSaw:    y = (float) (2.0 * p - 1.0) - blep (p, inc); break;
        case wSquare: y = (p < 0.5 ? 1.0f : -1.0f) + blep (p, inc) - blep (fract (p + 0.5), inc); break;
        case wPulse:  y = (p < pw ? 1.0f : -1.0f) + blep (p, inc) - blep (fract (p + 1.0 - pw), inc); break;
        case wTri:    y = (float) (2.0 * std::abs (2.0 * p - 1.0) - 1.0); break;
        case wSine:   y = sine (p); break;
        case wOrgan:  // drawbars: 16', 8', 5 1/3', 4', 2 2/3', 2' (octaves and 5ths)
            y = 0.55f * sine (ph * 0.5) + sine (ph) + 0.45f * sine (ph * 1.5) + 0.6f * sine (ph * 2.0) + 0.35f * sine (ph * 3.0) + 0.3f * sine (ph * 4.0);
            y *= 0.38f; break;
        case wHouseOrgan:   // the classic bright house organ: strong 4' and 2' plus a click
            y = sine (ph) + 0.85f * sine (ph * 2.0) + 0.45f * sine (ph * 3.0) + 0.6f * sine (ph * 4.0) + 0.25f * sine (ph * 6.0) + 0.2f * sine (ph * 8.0);
            y = y * 0.33f + (v.click > 0.001f ? 0.25f * v.click * sine (ph * 12.0) : 0.0f); break;
        case wPiano:
            for (int n = 0; n < 10; ++n) { if (v.pA[(size_t) n] < 1e-5f) continue; y += v.pA[(size_t) n] * sine (ph * v.pR[(size_t) n]); }
            y *= 0.55f;
            break;
        case wEPiano:
            y = sine (ph + v.epIdx / kTwoPi * sine (ph)) * 0.8f + 0.12f * v.tine * sine (ph * 14.0);
            break;
        case wBell:
            y = sine (ph + v.bellIdx / kTwoPi * sine (ph * 3.5)) * 0.8f; break;
        case wNoise: { rng = rng * 1664525u + 1013904223u; y = (float) ((rng >> 8) / 8388608.0 - 1.0); break; }
        default: break;
    }
    return y;
}

void SynthEngine::stepEnv (float& env, int& stage, float a, float d, float s, float r, bool)
{
    switch (stage)
    {
        case 0: env += 1.0f / std::max (1.0f, a * 0.001f * (float) sr); if (env >= 1.0f) { env = 1.0f; stage = 1; } break;
        case 1: { const float c = std::exp (-4.6f / std::max (1.0f, d * 0.001f * (float) sr)); env = s + (env - s) * c; if (std::abs (env - s) < 1e-4f) { env = s; stage = 2; } break; }
        case 2: env = s; break;
        default: { const float c = std::exp (-4.6f / std::max (1.0f, r * 0.001f * (float) sr)); env *= c; break; }
    }
}

void SynthEngine::render (float* outL, float* outR, int n)
{
    const auto o = std::atomic_load (&osc);
    const auto smp = std::atomic_load (&sample);
    const SynthSettings s = set;
    const int U = juce::jlimit (1, kMaxUnison, s.unison);
    std::array<float, kMaxUnison> det {}, panL {}, panR {};
    for (int u = 0; u < U; ++u)
    {
        const float x = U == 1 ? 0.0f : 2.0f * u / (U - 1) - 1.0f;
        det[(size_t) u] = s.detune * x;
        const float pan = 0.8f * x * (u % 2 == 0 ? 1.0f : -1.0f);
        panL[(size_t) u] = std::sqrt (0.5f * (1.0f - pan)); panR[(size_t) u] = std::sqrt (0.5f * (1.0f + pan));
    }
    const float uniNorm = 1.0f / std::sqrt ((float) U);
    std::array<double, kMaxUnison> detR {};
    for (int u = 0; u < U; ++u) detR[(size_t) u] = std::pow (2.0, det[(size_t) u] / 1200.0);
    const double osc2R = std::pow (2.0, (o->semi2 + o->fine2 / 100.0) / 12.0);
    const double rootHz = 440.0 * std::pow (2.0, (s.sampleRoot - 69) / 12.0);
    const bool piano = o->w1 == wPiano || o->w2 == wPiano, ep = o->w1 == wEPiano || o->w2 == wEPiano, bell = o->w1 == wBell || o->w2 == wBell, horg = o->w1 == wHouseOrgan || o->w2 == wHouseOrgan;
    const double invSr = 1.0 / sr;
    const bool useSynth = s.source != srcSample, useSample = s.source != srcSynth && smp != nullptr && smp->buf.getNumSamples() > 1;
    const float synthGain = s.source == srcLayer ? 1.0f - s.layerMix : 1.0f, sampleGain = s.source == srcLayer ? s.layerMix : 1.0f;
    const float glideC = s.glide > 0.5f ? (float) (1.0 - std::exp (-1.0 / (s.glide * 0.001 * sr / 3.0))) : 1.0f;
    const float driveG = 1.0f + s.drive * 7.0f, driveComp = 1.0f / std::pow (driveG, 0.55f);
    const float k = 2.0f - 1.9f * juce::jlimit (0.0f, 1.0f, s.res);
    const float levelG = juce::Decibels::decibelsToGain (s.level) * 0.35f;
    const double lfoInc = s.lfoRate / sr;
    const float lfoDepth = juce::jlimit (0.0f, 1.0f, s.lfoDepth + s.modWheel * (1.0f - s.lfoDepth));   // MOD wheel turns the LFO up
    const float bendC = (float) (1.0 - std::exp (-1.0 / (0.005 * sr)));                                 // 5 ms smoothing: no zipper noise

    for (int i = 0; i < n; ++i)
    {
        lfoPh = fract (lfoPh + lfoInc);
        const float lfo = sine (lfoPh) * lfoDepth;
        bendSm += (s.bend - bendSm) * bendC;
        float sumL = 0, sumR = 0;
        for (auto& v : voices)
        {
            if (! v.on) continue;
            v.freq += (v.target - v.freq) * glideC;
            double semis = bendSm;
            if (o->pitchMs > 0.1f) semis += o->pitchEnv * std::exp (-v.t / (o->pitchMs * 0.001 / 3.0));
            if (s.lfoDest == lfoPitch) semis += 12.0 * lfo;
            const double f = semis != 0.0 ? v.freq * std::pow (2.0, semis / 12.0) : v.freq;
            if (piano)
            {
                if (! v.pianoInit)
                {
                    v.pianoInit = true;
                    const double base = 0.45 * std::pow (v.target / 261.6, 0.5), bright = 0.6 + 0.4 * v.vel;
                    for (int n = 1; n <= 10; ++n)
                    {
                        v.pR[(size_t) n - 1] = n * std::sqrt (1.0 + 0.00025 * n * n);            // slight string stretch
                        v.pA[(size_t) n - 1] = (float) (std::pow ((double) n, -0.9) * std::pow (bright, (n - 1) * 0.35));
                        v.pD[(size_t) n - 1] = (float) std::exp (-base * (1.0 + 0.55 * (n - 1)) * invSr);   // higher partials die away faster
                        if (v.target * v.pR[(size_t) n - 1] > 0.45 * sr) v.pA[(size_t) n - 1] = 0.0f;
                    }
                }
                for (int n = 0; n < 10; ++n) v.pA[(size_t) n] *= v.pD[(size_t) n];
            }
            if (ep) { v.epIdx = (float) ((2.4 * v.vel + 0.3) * std::exp (-v.t / 0.4) + 0.35); v.tine = (float) std::exp (-v.t / 0.12); }
            if (bell) v.bellIdx = (float) (3.2 * std::exp (-v.t / 0.7) + 0.2);
            if (horg) v.click = v.t < 0.008 ? (float) std::exp (-v.t / 0.0015) : 0.0f;
            float l = 0, r = 0;
            if (useSynth)
            {
                for (int u = 0; u < U; ++u)
                {
                    const double inc1 = f * detR[(size_t) u] * invSr;
                    float x = oscValue (o->w1, v.ph1[(size_t) u], inc1, v, o->pw, o->noise);
                    v.ph1[(size_t) u] += inc1;
                    if (o->w2 >= 0)
                    {
                        const double inc2 = inc1 * osc2R;
                        x = (1.0f - o->mix) * x + o->mix * oscValue (o->w2, v.ph2[(size_t) u], inc2, v, o->pw, o->noise);
                        v.ph2[(size_t) u] += inc2;
                    }
                    l += x * panL[(size_t) u]; r += x * panR[(size_t) u];
                }
                l *= uniNorm * 1.41f; r *= uniNorm * 1.41f;
                if (s.sub > 0.001f) { const float sb = s.sub * sine (v.subPh); v.subPh += f * 0.5 / sr; l += sb; r += sb; }
                if (o->noise > 0.001f) { rng = rng * 1664525u + 1013904223u; const float nz = o->noise * (float) ((rng >> 8) / 8388608.0 - 1.0); l += nz; r += nz; }
                l *= synthGain; r *= synthGain;
            }
            if (useSample)
            {
                const auto& b = smp->buf;
                const int len = b.getNumSamples();
                const int i0 = (int) v.samplePos;
                if (i0 + 1 < len)
                {
                    const float fr = (float) (v.samplePos - i0);
                    const float* a0 = b.getReadPointer (0); const float* a1 = b.getReadPointer (b.getNumChannels() > 1 ? 1 : 0);
                    l += sampleGain * (a0[i0] + fr * (a0[i0 + 1] - a0[i0]));
                    r += sampleGain * (a1[i0] + fr * (a1[i0 + 1] - a1[i0]));
                    v.samplePos += smp->rate * invSr * f / rootHz;
                }
            }
            if (s.drive > 0.001f) { l = std::tanh (l * driveG) * driveComp * 1.6f; r = std::tanh (r * driveG) * driveComp * 1.6f; }

            stepEnv (v.ampEnv, v.ampStage, s.attack, s.decay, s.sustain, s.release, v.released);
            stepEnv (v.filEnv, v.filStage, s.fA, s.fD, s.fS, s.fR, v.released);
            if (--v.coefCount <= 0)
            {
                v.coefCount = 8;
                double oct = s.fenv * 6.0 * v.filEnv + s.keyFollow * (v.note - 60) / 12.0 + s.velBright * (v.vel - 1.0) * 3.0;
                if (s.lfoDest == lfoFilter) oct += 3.0 * lfo;
                const double fc = juce::jlimit (20.0, 0.45 * sr, s.cutoff * std::pow (2.0, oct));
                v.g = (float) std::tan (juce::MathConstants<double>::pi * fc / sr); v.k = k;
            }
            auto svf = [&] (float x, float& ic1, float& ic2)
            {
                const float a1 = 1.0f / (1.0f + v.g * (v.g + v.k)), a2 = v.g * a1, a3 = v.g * a2;
                const float v3 = x - ic2, v1 = a1 * ic1 + a2 * v3, v2 = ic2 + a2 * ic1 + a3 * v3;
                ic1 = 2 * v1 - ic1; ic2 = 2 * v2 - ic2;
                return s.filterType == 0 ? v2 : (s.filterType == 1 ? v1 * v.k : x - v.k * v1 - v2);
            };
            l = svf (l, v.ic1L, v.ic2L); r = svf (r, v.ic1R, v.ic2R);

            float amp = v.ampEnv * (0.3f + 0.7f * v.vel);
            if (s.lfoDest == lfoVolume) amp *= 1.0f - 0.5f * (lfo + lfoDepth);
            if (s.lfoDest == lfoPan) { const float p = juce::jlimit (-1.0f, 1.0f, lfo); l *= 1.0f - std::max (0.0f, p); r *= 1.0f + std::min (0.0f, p); }
            sumL += l * amp; sumR += r * amp;
            v.t += invSr;
            if (v.released && v.ampEnv < 1e-4f) v.on = false;
            if (! std::isfinite (v.ic1L) || ! std::isfinite (v.ic1R)) { v.ic1L = v.ic2L = v.ic1R = v.ic2R = 0; }
        }
        outL[i] += sumL * levelG; outR[i] += sumR * levelG;
    }
}

std::vector<int> stabChord (int note, int keyRoot, bool major, bool seventh)
{
    static const int degreeOf[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };   // white keys C..B = I..VII
    const int d = degreeOf[((note % 12) + 12) % 12];
    if (d < 0) return {};
    const int base = 12 * (note / 12) + ((keyRoot % 12) + 12) % 12;
    std::vector<int> out;
    for (int i : { 0, 2, 4, 6 })
    {
        if (i == 6 && ! seventh) break;
        out.push_back (base + scaleSemis (major, d + i));
    }
    return out;
}

juce::String chordName (int d, int keyRoot, bool major, bool seventh)
{
    const int root = scaleSemis (major, d), third = scaleSemis (major, d + 2) - root, fifth = scaleSemis (major, d + 4) - root, sev = scaleSemis (major, d + 6) - root;
    juce::String q = (third == 4 && fifth == 7) ? "" : (third == 3 && fifth == 7) ? "m" : "dim";
    if (seventh)
    {
        if (q == "" ) q = sev == 11 ? "maj7" : "7";
        else if (q == "m") q = "m7";
        else q = "m7b5";
    }
    return juce::String (noteNames[(keyRoot + root) % 12]) + q;
}

juce::String romanNumeral (int d, bool major, bool seventh)
{
    static const char* up[7] = { "I", "II", "III", "IV", "V", "VI", "VII" }, * lo[7] = { "i", "ii", "iii", "iv", "v", "vi", "vii" };
    const int root = scaleSemis (major, d), third = scaleSemis (major, d + 2) - root, fifth = scaleSemis (major, d + 4) - root;
    juce::String r = third == 4 ? up[d] : lo[d];
    if (fifth == 6) r << juce::String (juce::CharPointer_UTF8 ("\xc2\xb0"));
    if (seventh) r << "7";
    return r;
}

int estimateRootNote (const juce::AudioBuffer<float>& buf, double rate)
{
    const int n = buf.getNumSamples();
    if (n < 2048) return 60;
    int start = 0; const float pk = buf.getMagnitude (0, 0, n);
    while (start < n && std::abs (buf.getSample (0, start)) < 0.1f * pk) ++start;
    start += (int) (0.02 * rate);
    const int len = std::min ((int) (0.25 * rate), n - start);
    if (len < 1024) return 60;
    std::vector<float> x ((size_t) len);
    for (int i = 0; i < len; ++i) { float s = 0; for (int c = 0; c < buf.getNumChannels(); ++c) s += buf.getSample (c, start + i); x[(size_t) i] = s; }
    const int minLag = (int) (rate / 1500.0), maxLag = std::min (len / 2, (int) (rate / 40.0));
    std::vector<double> nsdf ((size_t) maxLag + 2, 0.0);
    for (int lag = minLag; lag <= maxLag; ++lag)
    {
        double ac = 0, m = 0;
        for (int i = 0; i + lag < len; ++i) { ac += x[(size_t) i] * x[(size_t) i + (size_t) lag]; m += x[(size_t) i] * x[(size_t) i] + x[(size_t) i + (size_t) lag] * x[(size_t) i + (size_t) lag]; }
        nsdf[(size_t) lag] = m > 0 ? 2.0 * ac / m : 0.0;
    }
    double best = 0; for (int lag = minLag; lag <= maxLag; ++lag) best = std::max (best, nsdf[(size_t) lag]);
    for (int lag = minLag + 1; lag < maxLag; ++lag)       // first peak that's nearly as good as the best (avoids octave errors)
        if (nsdf[(size_t) lag] > 0.9 * best && nsdf[(size_t) lag] >= nsdf[(size_t) lag - 1] && nsdf[(size_t) lag] >= nsdf[(size_t) lag + 1])
        {
            const double a = nsdf[(size_t) lag - 1], b = nsdf[(size_t) lag], c = nsdf[(size_t) lag + 1];
            const double shift = (a - c) / (2.0 * (a - 2 * b + c));
            const double f = rate / (lag + (std::isfinite (shift) ? shift : 0.0));
            return juce::jlimit (0, 127, (int) std::round (69.0 + 12.0 * std::log2 (f / 440.0)));
        }
    return 60;
}
} // namespace pm
