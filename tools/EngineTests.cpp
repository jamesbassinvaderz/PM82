// PM82 engine tests: tuning, presets, STAB chords, samples, mono/glide, FX
#include "../Source/SynthEngine.h"
#include "../Source/FxChain.h"
#include "../Source/Presets.h"
#include <iostream>
#include <cmath>

using namespace pm;
static int failures = 0;
static void check (bool ok, const std::string& what) { std::cout << (ok ? "  PASS  " : "  FAIL  ") << what << "\n"; if (! ok) ++failures; }
static double cents (double a, double b) { return 1200.0 * std::log2 (a / b); }
static double mag (const float* x, int n, double sr, double f)
{
    double re = 0, im = 0;
    for (int i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * M_PI * i / (n - 1)); re += w * x[i] * std::cos (2 * M_PI * f * i / sr); im += w * x[i] * std::sin (2 * M_PI * f * i / sr); }
    return std::sqrt (re * re + im * im);
}
static double peakHz (const float* x, int n, double sr, double lo, double hi)
{
    double best = lo, bm = -1; const double step = std::max (0.25, (hi - lo) / 300.0);
    for (double f = lo; f <= hi; f += step) { const double v = mag (x, n, sr, f); if (v > bm) { bm = v; best = f; } }
    double a = best - step, c = best + step;
    for (int it = 0; it < 30; ++it) { const double m1 = a + (c - a) / 3, m2 = c - (c - a) / 3; if (mag (x, n, sr, m1) < mag (x, n, sr, m2)) a = m1; else c = m2; }
    return 0.5 * (a + c);
}

static juce::AudioBuffer<float> play (const OscSettings& o, SynthSettings s, std::vector<int> notes, double secs, double sr = 48000, double releaseAt = -1, float vel = 1.0f,
                                      const FxSettings* fx = nullptr, std::shared_ptr<const SampleData> smp = nullptr)
{
    SynthEngine e; e.prepare (sr, 512); e.setSettings (s); e.setOsc (o); if (smp) e.setSample (smp);
    FxChain chain; chain.prepare (sr, 512);
    const int total = (int) (secs * sr);
    juce::AudioBuffer<float> out (2, total); out.clear();
    for (int n : notes) e.noteOn (n, vel, n);
    bool released = false;
    for (int i = 0; i < total; i += 512)
    {
        const int m = std::min (512, total - i);
        if (! released && releaseAt >= 0 && i >= releaseAt * sr) { for (int n : notes) e.noteOff (n); released = true; }
        e.render (out.getWritePointer (0) + i, out.getWritePointer (1) + i, m);
        if (fx) chain.process (out.getWritePointer (0) + i, out.getWritePointer (1) + i, m, *fx);
    }
    return out;
}

int main()
{
    const double sr = 48000;
    if (std::getenv ("PM82_CALIBRATE") != nullptr)
    {   // prints the level each preset needs so a 3-note chord peaks at -6 dBFS
        for (const auto& p : factoryPresets())
        {
            auto fx = p.fx; fx.bpm = 126; auto s = p.synth;
            const auto b = play (p.osc, s, { 48, 52, 55 }, 2.5, sr, 1.2, 0.9f, &fx);
            const float pk = b.getMagnitude (0, b.getNumSamples());
            std::cout << p.name << "|" << juce::jlimit (-24.0f, 12.0f, s.level + (-6.0f - juce::Decibels::gainToDecibels (pk))) << "\n";
        }
        return 0;
    }
    std::cout << "PM82 engine tests\n";

    // 1. Every wave plays in tune
    {
        double worst = 0;
        for (int w : { wSaw, wSquare, wPulse, wTri, wSine, wOrgan, wHouseOrgan, wPiano, wEPiano })
        {
            OscSettings o; o.w1 = w; SynthSettings s; s.cutoff = 20000; s.keyFollow = 0; s.sustain = 1; s.decay = 10; s.res = 0; s.velBright = 0;
            const auto b = play (o, s, { 57 }, 1.0);
            const double f = peakHz (b.getReadPointer (0) + (int) (0.6 * sr), (int) (0.35 * sr), sr, 210, 230);
            worst = std::max (worst, std::abs (cents (f, 220.0)));
            if (std::abs (cents (f, 220.0)) > 2) std::cout << "    wave " << w << ": " << f << " Hz\n";
        }
        std::cout << "    9 waves at A3: worst " << worst << " cents\n";
        check (worst < 2.0, "every oscillator wave plays in tune (A3 = 220 Hz)");
    }
    // 2. Every factory preset: plays, stays finite, never above -1 dBFS after the FX
    {
        const auto& ps = factoryPresets();
        int ok = 0, quiet = 0; std::string bad; float maxPk = 0, minPk = 1;
        std::array<int, numCategories> perCat {}; std::array<int, numGenres> perGenre {};
        for (const auto& p : ps)
        {
            ++perCat[(size_t) p.category]; ++perGenre[(size_t) p.genre];
            auto fx = p.fx; fx.bpm = 126;
            const auto b = play (p.osc, p.synth, { 48, 52, 55 }, 3.0, sr, 1.2, 0.9f, &fx);
            bool finite = true; for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) finite &= std::isfinite (b.getSample (c, i));
            const float pk = b.getMagnitude (0, b.getNumSamples()), rms = b.getRMSLevel (0, 0, (int) (1.2 * sr));
            if (finite && pk <= 0.892f && rms > 0.002f) ++ok; else bad += " " + p.name.toStdString();
            if (rms < 0.02f) ++quiet;
            maxPk = std::max (maxPk, pk); minPk = std::min (minPk, pk);
        }
        std::cout << "    " << ps.size() << " presets; per category:";
        for (int c = 0; c < numCategories; ++c) std::cout << " " << categoryName (c) << " " << perCat[(size_t) c];
        std::cout << "\n    per genre:"; for (int g = 0; g < numGenres; ++g) std::cout << " [" << genreName (g) << "] " << perGenre[(size_t) g];
        std::cout << "\n    chord peaks from " << juce::Decibels::gainToDecibels (minPk) << " to " << juce::Decibels::gainToDecibels (maxPk) << " dBFS; short plucks: " << quiet << (bad.empty() ? "" : "\n    problems:" + bad) << "\n";
        check (ok == (int) ps.size() && ps.size() >= 90, "every factory preset plays, stays clean and never goes over -1 dBFS");
        bool all = true; for (int c : perCat) all &= c >= 8; for (int g : perGenre) all &= g >= 15;
        check (all, "every category and every genre group has plenty of presets");
    }
    // 3. STAB chords
    {
        auto names = [] (int key, bool major, bool sev) { std::string s; for (int d = 0; d < 7; ++d) s += chordName (d, key, major, sev).toStdString() + (d < 6 ? " " : ""); return s; };
        std::cout << "    F minor:  " << names (5, false, false) << "\n    C major:  " << names (0, true, false) << "\n    C major 7: " << names (0, true, true) << "\n";
        check (names (5, false, false) == "Fm Gdim Ab Bbm Cm Db Eb", "STAB, F minor: white keys play Fm Gdim Ab Bbm Cm Db Eb");
        check (names (0, true, false) == "C Dm Em F G Am Bdim", "STAB, C major: C Dm Em F G Am Bdim");
        check (names (0, true, true) == "Cmaj7 Dm7 Em7 Fmaj7 G7 Am7 Bm7b5", "7TH: Cmaj7 Dm7 Em7 Fmaj7 G7 Am7 Bm7b5");
        auto c1 = stabChord (60, 5, false, false), c7 = stabChord (62, 5, false, true);
        check (c1 == std::vector<int> ({ 65, 68, 72 }) && c7.size() == 4 && stabChord (61, 5, false, false).empty(), "C3 in F minor = F Ab C; 7TH adds a 4th note; black keys play nothing");
        check (romanNumeral (0, false, false) == "i" && romanNumeral (2, false, false) == "III" && romanNumeral (1, false, true).startsWith ("ii"), "chord numerals: i, ii(dim), III ...");
        // play the Fm chord: peaks at F3, Ab3, C4
        OscSettings o; o.w1 = wSine; SynthSettings s; s.cutoff = 20000; s.sustain = 1; s.decay = 10;
        const auto b = play (o, s, c1, 0.5);
        bool found = true;
        for (int n : c1) { const double f = 440.0 * std::pow (2.0, (n - 69) / 12.0); found &= std::abs (cents (peakHz (b.getReadPointer (0) + 2400, 19200, sr, f * 0.98, f * 1.02), f)) < 3; }
        check (found, "the chord sounds: F3, Ab3 and C4 all in tune");
    }
    // 4. Samples: auto root and playback pitch
    {
        auto makeTone = [&] (double f, int harmonics) { auto d = std::make_shared<SampleData>(); d->rate = 44100; d->buf.setSize (2, 44100);
            for (int i = 0; i < 44100; ++i) { float x = 0; for (int h = 1; h <= harmonics; ++h) x += (float) (std::sin (2 * M_PI * f * h * i / 44100.0) / h); d->buf.setSample (0, i, 0.5f * x); d->buf.setSample (1, i, 0.5f * x); } return d; };
        const auto s1 = makeTone (110.0, 1), s2 = makeTone (261.63, 8), s3 = makeTone (440.0, 4);
        const int r1 = estimateRootNote (s1->buf, 44100), r2 = estimateRootNote (s2->buf, 44100), r3 = estimateRootNote (s3->buf, 44100);
        std::cout << "    auto root: 110 Hz -> " << r1 << ", 261.6 Hz (8 harmonics) -> " << r2 << ", 440 Hz -> " << r3 << "\n";
        check (r1 == 45 && r2 == 60 && r3 == 69, "LOAD SAMPLE finds the sample's root note");
        OscSettings o; SynthSettings s; s.source = srcSample; s.sampleRoot = 45; s.cutoff = 20000; s.sustain = 1; s.decay = 10; s.keyFollow = 0;
        const auto b = play (o, s, { 57 }, 0.5, sr, -1, 1, nullptr, s1);    // a 12 semitone jump up from 110 Hz
        const double f = peakHz (b.getReadPointer (0) + 2400, 14400, sr, 210, 230);
        std::cout << "    sample at 110 Hz played on A3: " << f << " Hz\n";
        check (std::abs (cents (f, 220.0)) < 3, "your sample plays in tune on every note (resampled from 44.1 kHz)");
        s.source = srcLayer; s.layerMix = 0.5f;
        const auto lay = play (o, s, { 57 }, 0.5, sr, -1, 1, nullptr, s1);
        check (lay.getRMSLevel (0, 0, lay.getNumSamples()) > 0.01f, "LAYER plays the synth and your sample together");
    }
    // 5. Mono + glide, velocity
    {
        SynthEngine e; e.prepare (sr, 512); SynthSettings s; s.mono = true; s.glide = 200; s.cutoff = 20000; s.sustain = 1; s.decay = 10; OscSettings o; o.w1 = wSine;
        e.setSettings (s); e.setOsc (o);
        juce::AudioBuffer<float> b (2, (int) (0.6 * sr)); b.clear();
        e.noteOn (57, 1, 57); e.render (b.getWritePointer (0), b.getWritePointer (1), (int) (0.2 * sr));
        e.noteOn (69, 1, 69); e.render (b.getWritePointer (0) + (int) (0.2 * sr), b.getWritePointer (1) + (int) (0.2 * sr), (int) (0.4 * sr));
        const double mid = peakHz (b.getReadPointer (0) + (int) (0.22 * sr), 2400, sr, 200, 460), end = peakHz (b.getReadPointer (0) + (int) (0.5 * sr), 4800, sr, 400, 480);
        std::cout << "    glide A3 -> A4: " << mid << " Hz after 20 ms, " << end << " Hz after 300 ms; voices " << e.activeVoices() << "\n";
        check (mid > 230 && mid < 420 && std::abs (cents (end, 440)) < 10 && e.activeVoices() == 1, "MONO + GLIDE slides between notes with one voice");
        SynthSettings sv; sv.cutoff = 1000; sv.velBright = 1.0f; sv.sustain = 1; OscSettings os; os.w1 = wSaw;
        const auto soft = play (os, sv, { 57 }, 0.3, sr, -1, 0.3f), hard = play (os, sv, { 57 }, 0.3, sr, -1, 1.0f);
        const double brightS = mag (soft.getReadPointer (0) + 2400, 9600, sr, 1760) / mag (soft.getReadPointer (0) + 2400, 9600, sr, 220);
        const double brightH = mag (hard.getReadPointer (0) + 2400, 9600, sr, 1760) / mag (hard.getReadPointer (0) + 2400, 9600, sr, 220);
        check (hard.getRMSLevel (0, 0, hard.getNumSamples()) > 1.5f * soft.getRMSLevel (0, 0, soft.getNumSamples()) && brightH > 1.5 * brightS, "VELOCITY: harder = louder and brighter");
    }
    // 6. FX
    {
        OscSettings o; o.w1 = wSaw; SynthSettings s; s.attack = 1; s.decay = 40; s.sustain = 0; s.release = 20; s.cutoff = 20000;
        FxSettings dry; dry.bpm = 120;
        const auto base = play (o, s, { 57 }, 1.0, sr, 0.05, 1, &dry);
        FxSettings d = dry; d.delay = 0.8f; d.delayTime = 2; d.feedback = 0;
        const auto e = play (o, s, { 57 }, 1.0, sr, 0.05, 1, &d);
        int echo = -1; for (int i = (int) (0.2 * sr); i < e.getNumSamples(); ++i) if (std::abs (e.getSample (0, i)) > 0.01f) { echo = i; break; }
        std::cout << "    1/8 delay at 120 BPM: echo at " << echo / sr << " s\n";
        check (std::abs (echo / sr - 0.25) < 0.004, "DELAY is in time (1/8 at 120 BPM = 0.25 s)");
        FxSettings w = dry; w.width = 0;
        OscSettings ou = o; SynthSettings su = s; su.unison = 7; su.detune = 30; su.sustain = 1;
        const auto mono = play (ou, su, { 57 }, 0.3, sr, -1, 1, &w);
        float diff = 0; for (int i = 0; i < mono.getNumSamples(); ++i) diff = std::max (diff, std::abs (mono.getSample (0, i) - mono.getSample (1, i)));
        const auto wide = play (ou, su, { 57 }, 0.3, sr, -1, 1, &dry);
        float diff2 = 0; for (int i = 0; i < wide.getNumSamples(); ++i) diff2 = std::max (diff2, std::abs (wide.getSample (0, i) - wide.getSample (1, i)));
        check (diff < 1e-5f && diff2 > 0.05f, "UNISON spreads the sound wide; WIDTH 0 makes it mono");
        FxSettings lp = dry; lp.lp = 500;
        const auto f1 = play (o, su, { 57 }, 0.3, sr, -1, 1, &dry), f2 = play (o, su, { 57 }, 0.3, sr, -1, 1, &lp);
        check (mag (f2.getReadPointer (0) + 4800, 9600, sr, 3520) < 0.1 * mag (f1.getReadPointer (0) + 4800, 9600, sr, 3520), "FILTER (LP 500 Hz) takes the top off");
        bool fin = true;
        for (int k = 0; k < 7; ++k)
        {
            FxSettings x = dry;
            if (k == 0) x.dist = 0.8f; if (k == 1) x.comp = 1; if (k == 2) x.chorus = 1; if (k == 3) x.phaser = 1; if (k == 4) x.flanger = 1; if (k == 5) x.space = 1; if (k == 6) { x.eqLow = 12; x.eqHigh = 12; }
            const auto b = play (ou, su, { 45, 57, 64 }, 0.6, sr, -1, 1, &x);
            for (int i = 0; i < b.getNumSamples(); ++i) fin &= std::isfinite (b.getSample (0, i)) && std::abs (b.getSample (0, i)) <= 0.892f;
            const auto ref = play (ou, su, { 45, 57, 64 }, 0.6, sr, -1, 1, &dry);
            float dd = 0; for (int i = 0; i < b.getNumSamples(); ++i) dd = std::max (dd, std::abs (b.getSample (0, i) - ref.getSample (0, i)));
            fin &= dd > 0.01f;
        }
        check (fin, "DISTORTION, COMPRESSOR, CHORUS, PHASER, FLANGER, SPACE and EQ all change the sound and stay under -1 dBFS");
    }
    // 7. Polyphony and CPU
    {
        Preset p; for (const auto& q : factoryPresets()) if (q.name == "Trance Supersaw Stab") p = q;   // a 7-voice unison stab
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        auto fx = p.fx;
        play (p.osc, p.synth, { 48, 52, 55, 60, 64, 67, 72, 76 }, 5.0, sr, 4.0, 1, &fx);
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::cout << "    " << p.name << ", 8 notes x " << p.synth.unison << " unison, 5 s of audio in " << ms << " ms (" << ms / 50.0 << " % of one CPU core)\n";
        check (ms < 2500, "8-note chords with 7-voice unison run comfortably in real time");
    }

    std::cout << (failures == 0 ? "\nALL TESTS PASSED\n" : "\nFAILURES: " + std::to_string (failures) + "\n");
    return failures ? 1 : 0;
}
