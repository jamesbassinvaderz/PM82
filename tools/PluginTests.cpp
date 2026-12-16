// PM82 plugin-level tests + screenshot
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"
#include <iostream>

static int failures = 0;
static void check (bool ok, const juce::String& what) { std::cout << (ok ? "  PASS  " : "  FAIL  ") << what << "\n"; if (! ok) ++failures; }
static void setP (PM82AudioProcessor& p, const juce::String& id, float v) { auto* prm = p.apvts.getParameter (id); prm->setValueNotifyingHost (prm->convertTo0to1 (v)); }
static float getP (PM82AudioProcessor& p, const juce::String& id) { return p.apvts.getRawParameterValue (id)->load(); }
static void pump (int ms = 80) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
static double mag (const float* x, int n, double sr, double f)
{
    double re = 0, im = 0;
    for (int i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * M_PI * i / (n - 1)); re += w * x[i] * std::cos (2 * M_PI * f * i / sr); im += w * x[i] * std::sin (2 * M_PI * f * i / sr); }
    return std::sqrt (re * re + im * im);
}
static double peakHz (const float* x, int n, double sr, double lo, double hi)
{
    double best = lo, bm = -1;
    for (double f = lo; f <= hi; f += 0.5) { const double m = mag (x, n, sr, f); if (m > bm) { bm = m; best = f; } }
    double a = best - 0.5, c = best + 0.5;
    for (int it = 0; it < 30; ++it) { const double m1 = a + (c - a) / 3, m2 = c - (c - a) / 3; if (mag (x, n, sr, m1) < mag (x, n, sr, m2)) a = m1; else c = m2; }
    return 0.5 * (a + c);
}

int main()
{
    juce::ScopedJuceInitialiser_GUI gui;
    const double sr = 48000; const int bs = 512;
    PM82AudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, bs); proc.prepareToPlay (sr, bs);

    struct Ev { int at; int note; bool on; };
    auto run = [&] (std::vector<Ev> evs, double seconds, int ch = 0)
    {
        std::vector<float> out; juce::AudioBuffer<float> b (2, bs);
        for (int k = 0; k < (int) (seconds * sr / bs); ++k)
        {
            juce::MidiBuffer m;
            for (auto& e : evs) if (e.at >= k * bs && e.at < (k + 1) * bs) m.addEvent (e.on ? juce::MidiMessage::noteOn (1, e.note, (juce::uint8) 110) : juce::MidiMessage::noteOff (1, e.note), e.at - k * bs);
            proc.processBlock (b, m);
            for (int i = 0; i < bs; ++i) out.push_back (b.getSample (ch, i));
        }
        return out;
    };
    auto onset = [] (const std::vector<float>& x) { for (size_t i = 0; i < x.size(); ++i) if (std::abs (x[i]) > 0.001f) return (int) i; return -1; };
    auto level = [&] (const std::vector<float>& x, double t0, double t1) { double s = 0; int n = 0; for (int i = (int) (t0 * sr); i < (int) (t1 * sr) && i < (int) x.size(); ++i) { s += x[(size_t) i] * x[(size_t) i]; ++n; } return std::sqrt (s / std::max (1, n)); };
    auto findPreset = [] (const juce::String& n) { const auto& a = pm::factoryPresets(); for (int i = 0; i < (int) a.size(); ++i) if (a[(size_t) i].name == n) return i; return -1; };

    // 1. Plays from MIDI, on time, and stops on note-off
    {
        proc.loadPreset (findPreset ("Classic House Stab")); pump();
        auto o = run ({ { 300, 60, true }, { (int) (0.3 * sr), 60, false } }, 1.2);
        std::cout << "    first sound at sample " << onset (o) << " (note at 300); voices after release: " << proc.activeVoices() << "\n";
        check (onset (o) >= 300 && onset (o) <= 304 && proc.activeVoices() == 0, "a MIDI note plays on time and stops when you let go");
    }
    // 2. STAB mode: note 60 in F minor plays Fm (65 68 72); a black key plays nothing
    {
        proc.loadPreset (findPreset ("Sub Sine Bass")); pump();
        setP (proc, "mono", 0); setP (proc, "sub", 0); setP (proc, "stab", 1); setP (proc, "key", 5); setP (proc, "scale", 0); pump();
        run ({}, 0.05);
        auto o = run ({ { 0, 60, true } }, 0.6);
        bool ok = true;
        for (double f : { 349.23, 415.30, 523.25 }) { const double hz = peakHz (o.data() + 4800, 19200, sr, f * 0.98, f * 1.02); std::cout << "    " << f << " -> " << hz << "\n"; ok &= std::abs (1200 * std::log2 (peakHz (o.data() + 4800, 19200, sr, f * 0.98, f * 1.02) / f)) < 3; }
                        std::cout << "    voices playing: " << proc.activeVoices() << "\n";
        check (ok && proc.activeVoices() == 3, "STAB: middle C (60) in F minor plays Fm - notes 65, 68, 72, all in tune");
        run ({ { 0, 60, false } }, 1.0);
        auto blk = run ({ { 0, 61, true }, { 4800, 61, false } }, 0.3);
        check (level (blk, 0, 0.3) < 1e-6, "STAB: black keys are silent");
        setP (proc, "seventh", 1); pump(); run ({}, 0.05);
        run ({ { 0, 67, true } }, 0.2);
        check (proc.activeVoices() == 4, "7TH: G plays Cm7 (4 notes)");
        run ({ { 0, 67, false } }, 1.0);
        setP (proc, "stab", 0); setP (proc, "seventh", 0); pump(); run ({}, 0.5);
    }
    // 3. Presets
    {
        const int i = findPreset ("Reese Bass");
        proc.setCurrentProgram (i); pump();
        check (proc.getCurrentProgram() == i && (int) getP (proc, "unison") == 5 && getP (proc, "mono") > 0.5f, "presets load their settings (Reese Bass: 5 voices, mono)");
        check (proc.getNumPrograms() >= 90 && proc.getProgramName (i) == "Reese Bass", "the host sees all the presets by name");
    }
    // 4. Your own sample
    {
        juce::File wav = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("pm82_test_110Hz.wav");
        {
            juce::AudioBuffer<float> b (1, 44100);
            for (int i = 0; i < 44100; ++i) b.setSample (0, i, 0.4f * (float) (std::sin (2 * M_PI * 110 * i / 44100.0) + 0.3 * std::sin (2 * M_PI * 220 * i / 44100.0)));
            wav.deleteFile(); juce::WavAudioFormat fmt; std::unique_ptr<juce::OutputStream> os (new juce::FileOutputStream (wav));
            if (auto w = fmt.createWriterFor (os, juce::AudioFormatWriterOptions().withSampleRate (44100).withNumChannels (1).withBitsPerSample (24))) w->writeFromAudioSampleBuffer (b, 0, b.getNumSamples());
        }
        proc.loadPreset (findPreset ("Sub Sine Bass")); pump();
        setP (proc, "cutoff", 20000); setP (proc, "keyfollow", 0); setP (proc, "mono", 0); pump();
        const bool ok = proc.loadSample (wav); pump();
        std::cout << "    loaded: " << proc.sampleName() << ", root " << juce::MidiMessage::getMidiNoteName ((int) getP (proc, "sampleroot"), true, true, 3) << ", source " << getP (proc, "source") << "\n";
        check (ok && (int) getP (proc, "sampleroot") == 45 && (int) getP (proc, "source") == 1, "LOAD SAMPLE: finds the root (A1 = 110 Hz) and switches to SAMPLE");
        auto o = run ({ { 0, 57, true } }, 0.5);
        const double f = peakHz (o.data() + 4800, 14400, sr, 210, 230);
        std::cout << "    your sample on A3: " << f << " Hz\n";
        check (std::abs (1200 * std::log2 (f / 220.0)) < 3, "your sample plays in tune on any note");
        run ({ { 0, 57, false } }, 1.0);
        juce::MemoryBlock mb; proc.getStateInformation (mb);
        PM82AudioProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize());
        check (p2.sampleName() == proc.sampleName() && p2.currentPreset() == proc.currentPreset() && (int) p2.apvts.getRawParameterValue ("sampleroot")->load() == 45,
               "your sample, its root and the preset are saved with the project");
        proc.clearSample(); pump();
        check (proc.sampleName().isEmpty() && (int) getP (proc, "source") == 0, "CLEAR goes back to the synth");
    }
    // 5. Macros
    {
        setP (proc, "macro1dest", 2); pump();      // Filter LP
        setP (proc, "macro1", 0.3f); pump();
        const float lpNorm = proc.apvts.getParameter ("fxlp")->getValue();
        std::cout << "    MACRO 1 at 30 % -> Filter LP " << getP (proc, "fxlp") << " Hz\n";
        check (std::abs (lpNorm - 0.3f) < 0.01f, "MACRO 1 turns the FX dial it's assigned to");
        setP (proc, "macro1dest", 14); pump();     // Space
        check (std::abs (proc.apvts.getParameter ("macro1")->getValue() - proc.apvts.getParameter ("space")->getValue()) < 0.01f, "pick a new target: the macro jumps to where that dial is (no sudden change)");
        setP (proc, "macro1dest", 2); setP (proc, "macro1", 1.0f); pump();
    }
    // 6. Favourites + the browser
    {
        const auto name = pm::factoryPresets()[3].name;
        const bool was = proc.isFavourite (name);
        proc.toggleFavourite (name);
        PM82AudioProcessor p2;
        check (p2.isFavourite (name) != was, "a starred sound stays starred next time you open PM82");
        proc.toggleFavourite (name);
        std::unique_ptr<PM82AudioProcessorEditor> ed (dynamic_cast<PM82AudioProcessorEditor*> (proc.createEditor()));
        ed->setVisible (true); pump (100);
        const int all = ed->visibleCount();
        ed->setCategory (pm::cPiano);
        const int pianos = ed->visibleCount();
        ed->setCategory (-1); ed->search.setText ("organ", true); pump();
        const int organs = ed->visibleCount();
        ed->search.setText ("", true); ed->genreBox.setSelectedId (2, juce::sendNotificationSync); pump();
        const int ukg = ed->visibleCount();
        ed->genreBox.setSelectedId (1, juce::sendNotificationSync);
        std::cout << "    browser: all " << all << ", PIANO " << pianos << ", search 'organ' " << organs << ", UKG genre " << ukg << "\n";
        check (all >= 90 && pianos == 12 && organs >= 8 && ukg >= 15, "the browser filters by type, genre and search");
        const int before = proc.currentPreset();
        ed->pickRandom(); pump();
        check (proc.currentPreset() != before, "RANDOM loads a different sound");
    }
    // 7. CPU check: 8-note supersaw chords
    {
        proc.loadPreset (findPreset ("Trance Supersaw Stab")); pump();
        const auto t0 = juce::Time::getMillisecondCounterHiRes();
        run ({ { 0, 48, true }, { 0, 52, true }, { 0, 55, true }, { 0, 60, true }, { 0, 64, true }, { 0, 67, true }, { 0, 72, true }, { 0, 76, true } }, 5.0);
        const double ms = juce::Time::getMillisecondCounterHiRes() - t0;
        std::cout << "    8 notes x 7 unison + FX: 5 s rendered in " << ms << " ms (" << ms / 50.0 << " % of a core)\n";
        check (ms < 1500, "big chords run easily in real time");
        run ({ { 0, 48, false }, { 0, 52, false }, { 0, 55, false }, { 0, 60, false }, { 0, 64, false }, { 0, 67, false }, { 0, 72, false }, { 0, 76, false } }, 1.0);
    }
    // 8. Your own presets: SAVE, they appear under USER, they load back
    {
        auto dir = PM82AudioProcessor::userPresetFolder();
        auto f = dir.getChildFile ("PM82 Test Preset.pm82"); f.deleteFile();
        proc.loadPreset (findPreset ("Reese Bass")); pump();
        setP (proc, "cutoff", 1234.0f); setP (proc, "space", 0.42f); pump();
        const bool saved = proc.saveUserPreset (f);
        check (saved && f.existsAsFile() && proc.currentUserPreset() == "PM82 Test Preset", "SAVE PRESET writes your preset into Documents/PM82 Presets");
        std::unique_ptr<PM82AudioProcessorEditor> ed (dynamic_cast<PM82AudioProcessorEditor*> (proc.createEditor()));
        ed->setVisible (true); pump (100);
        ed->setCategory (8); pump();
        std::cout << "    USER tab shows " << ed->visibleCount() << " preset(s); top shows \"" << ed->shownName() << "\"\n";
        check (ed->userCount() >= 1 && ed->userCount() == ed->visibleCount() && ed->shownName() == "PM82 Test Preset", "it appears under USER and the name shows at the top");
        proc.loadPreset (findPreset ("House Organ")); pump();
        check (std::abs (getP (proc, "cutoff") - 1234.0f) > 1.0f, "(a different sound loaded)");
        int row = -1;
        const auto files = PM82AudioProcessor::userPresetFiles();
        for (int u = 0; u < files.size(); ++u) if (files[u] == f) row = u;
        ed->selectRowForTest (row); pump (100);
        std::cout << "    after clicking it: cutoff " << getP (proc, "cutoff") << " Hz, space " << getP (proc, "space") << ", unison " << getP (proc, "unison") << "\n";
        check (std::abs (getP (proc, "cutoff") - 1234.0f) < 1.0f && std::abs (getP (proc, "space") - 0.42f) < 0.01f && (int) getP (proc, "unison") == 5
               && proc.currentUserPreset() == "PM82 Test Preset", "clicking it in USER loads every setting back");
        // star + search
        proc.toggleFavourite (PM82AudioProcessor::favKey ("PM82 Test Preset"));
        check (proc.isFavourite (PM82AudioProcessor::favKey ("PM82 Test Preset")) && ! proc.isFavourite ("PM82 Test Preset"), "your presets can be starred (separately from factory sounds)");
        proc.toggleFavourite (PM82AudioProcessor::favKey ("PM82 Test Preset"));
        ed->setCategory (-1); ed->search.setText ("test preset", true); pump();
        check (ed->userCount() == 1, "search finds your presets in ALL too");
        ed->search.setText ("", true);
        // saved with the project, and reload
        juce::MemoryBlock mb; proc.getStateInformation (mb);
        PM82AudioProcessor p2; p2.setStateInformation (mb.getData(), (int) mb.getSize());
        check (p2.currentUserPreset() == "PM82 Test Preset", "the project remembers which of your presets was loaded");
        // loading a factory sound clears it
        proc.loadPreset (findPreset ("House Organ")); pump();
        check (proc.currentUserPreset().isEmpty(), "picking a factory sound switches back to it");
        // a broken file is refused safely
        auto bad = dir.getChildFile ("PM82 Broken.pm82"); bad.replaceWithText ("not a preset");
        check (! proc.loadUserPreset (bad), "a file that isn't a preset is refused (nothing breaks)");
        bad.deleteFile(); f.deleteFile();
    }
    // 9. The keyboard, pitch and mod wheels
    {
        proc.loadPreset (findPreset ("Sub Sine Bass")); setP (proc, "mono", 0); setP (proc, "sub", 0); setP (proc, "stab", 0); pump();
        run ({}, 0.05);
        proc.keyboardState.noteOn (1, 69, 0.85f);      // what clicking A3 on the screen does
        auto o = run ({}, 0.5);
        const double f0 = peakHz (o.data() + 4800, 14400, sr, 430, 450);
        std::cout << "    on-screen A3: " << f0 << " Hz\n";
        check (std::abs (1200 * std::log2 (f0 / 440.0)) < 3, "clicking a key on the screen keyboard plays it, in tune");
        proc.wheelBend = 1.0f;
        o = run ({}, 0.5);
        const double fb = peakHz (o.data() + 9600, 9600, sr, 480, 510);
        std::cout << "    PITCH wheel up: " << fb << " Hz (B3 = 493.9)\n";
        check (std::abs (1200 * std::log2 (fb / 493.88)) < 5, "PITCH wheel bends up 2 semitones");
        proc.wheelBend = 0.0f;
        // MIDI pitch bend from a controller
        o = run ({}, 0.2);
        juce::MidiBuffer mbuf; mbuf.addEvent (juce::MidiMessage::pitchWheel (1, 0), 0);
        { juce::AudioBuffer<float> b (2, bs); proc.processBlock (b, mbuf); }
        o = run ({}, 0.5);
        const double fd = peakHz (o.data() + 9600, 9600, sr, 380, 400);
        std::cout << "    MIDI pitch bend down: " << fd << " Hz (G3 = 392.0)\n";
        check (std::abs (1200 * std::log2 (fd / 392.0)) < 5, "a MIDI pitch-bend wheel works too");
        mbuf.clear(); mbuf.addEvent (juce::MidiMessage::pitchWheel (1, 8192), 0);
        { juce::AudioBuffer<float> b (2, bs); proc.processBlock (b, mbuf); }
        // MOD wheel = more LFO. Use LFO on volume so it's easy to measure.
        setP (proc, "lfodest", 2); setP (proc, "lfodepth", 0); setP (proc, "lforate", 5); pump();
        auto wobble = [&] { auto x = run ({}, 1.0); double mn = 1e9, mx = 0; for (int k = 0; k < 20; ++k) { const double l = level (x, 0.05 * k, 0.05 * k + 0.02); mn = std::min (mn, l); mx = std::max (mx, l); } return mx / std::max (1e-9, mn); };
        const double w0 = wobble();
        proc.wheelMod = 1.0f;
        const double w1 = wobble();
        proc.wheelMod = 0.0f;
        std::cout << "    level swing: MOD 0 = " << w0 << "x, MOD up = " << w1 << "x\n";
        check (w0 < 1.1 && w1 > 3.0, "MOD wheel turns the LFO up");
        proc.keyboardState.noteOff (1, 69, 0.0f);
        run ({}, 1.0);
        check (proc.activeVoices() == 0, "letting go of the screen key stops the note");
    }
    // Screenshot
    proc.loadPreset (findPreset ("Classic 90s Piano")); setP (proc, "stab", 1); setP (proc, "key", 5); setP (proc, "scale", 0); pump();
    std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
    ed->setSize (PM82AudioProcessorEditor::W, PM82AudioProcessorEditor::H);
    ed->setVisible (true);
    proc.keyboardState.noteOn (1, 60, 0.8f); proc.wheelMod = 0.35f;
    pump (300);
    for (int t = 0; t < 2; ++t)
    {
        if (t == 1) if (auto* e = dynamic_cast<PM82AudioProcessorEditor*> (ed.get())) { juce::ignoreUnused (e); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f);
        juce::File out (t == 0 ? "/home/claude/PM82_screenshot.png" : "/home/claude/PM82_screenshot_fx.png"); out.deleteFile();
        juce::FileOutputStream os (out); juce::PNGImageFormat().writeImageToStream (img, os);
        // flip to the FX tab for the second picture
        for (auto* c : ed->getChildComponent (0)->getChildren()) if (auto* b = dynamic_cast<juce::TextButton*> (c)) if (b->getButtonText() == "FX" && b->getY() > 300) b->triggerClick();
        pump (100);
    }

    std::cout << (failures == 0 ? "\nALL TESTS PASSED\n" : "\nFAILURES: " + std::to_string (failures) + "\n");
    return failures ? 1 : 0;
}
