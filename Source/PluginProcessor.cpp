#include "PluginProcessor.h"
#include "PluginEditor.h"

namespace
{
    const char* macroIds[] = { "dist", "fxhp", "fxlp", "eqlow", "eqmid", "eqhigh", "comp", "chorus", "detune", "phaser", "flanger", "delay", "feedback", "width", "space", "spacesize" };
    juce::PropertiesFile::Options settingsOptions()
    {
        juce::PropertiesFile::Options o; o.applicationName = "PIANOMAN Plugins"; o.filenameSuffix = ".settings"; o.folderName = "Pianoman Productions";
        o.osxLibrarySubFolder = "Application Support"; return o;
    }
}

const juce::StringArray& PM82AudioProcessor::macroDestNames()
{
    static const juce::StringArray n { "Distortion", "Filter HP", "Filter LP", "EQ Low", "EQ Mid", "EQ High", "Compressor", "Chorus", "Unison Detune",
                                       "Phaser", "Flanger", "Delay", "Delay Feedback", "Width", "Space", "Space Size" };
    return n;
}
const char* PM82AudioProcessor::macroDestId (int i) { return macroIds[juce::jlimit (0, 15, i)]; }

PM82AudioProcessor::PM82AudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PM82", createLayout())
{
    for (int i = 1; i <= 4; ++i) { apvts.addParameterListener ("macro" + juce::String (i), this); apvts.addParameterListener ("macro" + juce::String (i) + "dest", this); }
    juce::PropertiesFile pf (settingsOptions());
    favourites.addTokens (pf.getValue ("PM82Favourites"), "|", "");
    favourites.removeEmptyStrings();
    engine.prepare (sr, 512); fx.prepare (sr, 512);
    loadPreset (0);
}

PM82AudioProcessor::~PM82AudioProcessor()
{
    cancelPendingUpdate();
    for (int i = 1; i <= 4; ++i) { apvts.removeParameterListener ("macro" + juce::String (i), this); apvts.removeParameterListener ("macro" + juce::String (i) + "dest", this); }
}

juce::AudioProcessorValueTreeState::ParameterLayout PM82AudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    auto ms  = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 2) + " s" : String ((int) std::round (v)) + " ms"; };
    auto pct = [] (float v, int) { return String ((int) std::round (v * 100.0f)) + " %"; };
    auto pctS = [] (float v, int) { return (v > 0.005f ? "+" : "") + String ((int) std::round (v * 100.0f)) + " %"; };
    auto dbs = [] (float v, int) { return (v > 0.05f ? "+" : "") + String (v, 1) + " dB"; };
    auto hz  = [] (float v, int) { return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String ((int) std::round (v)) + " Hz"; };
    auto range = [] (float lo, float hi, float centre) { NormalisableRange<float> r (lo, hi); r.setSkewForCentre (centre); return r; };
    auto F = [&] (const char* id, const char* name, NormalisableRange<float> r, float def, std::function<String (float, int)> fmt)
    { l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def, AudioParameterFloatAttributes().withStringFromValueFunction (fmt))); };
    auto C = [&] (const char* id, const char* name, StringArray items, int def) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { id, 1 }, name, items, def)); };
    auto B = [&] (const char* id, const char* name, bool def) { l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def)); };

    StringArray keys { "C", "C#/Db", "D", "D#/Eb", "E", "F", "F#/Gb", "G", "G#/Ab", "A", "A#/Bb", "B" };
    StringArray drives; for (int d = 0; d < pm::numDriveTypes; ++d) drives.add (pm::driveName (d));
    StringArray dts; for (int i = 0; i < pm::kNumDelayTimes; ++i) dts.add (pm::delayName (i));

    // STAB
    B ("stab", "Stab Mode", false);
    C ("key", "Key", keys, 5);
    C ("scale", "Scale", { "Minor", "Major" }, 0);
    B ("seventh", "7th Chords", false);
    // Source
    C ("source", "Source", { "Synth", "Sample", "Layer" }, 0);
    F ("layermix", "Layer Mix", NormalisableRange<float> (0, 1), 0.5f, [] (float v, int) { return String ((int) std::round ((1 - v) * 100)) + " / " + String ((int) std::round (v * 100)); });
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "sampleroot", 1 }, "Sample Root", 0, 127, 60,
           AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return MidiMessage::getMidiNoteName (v, true, true, 3); })));
    // Synth
    F ("attack", "Attack", range (0.5f, 5000, 100), 2, ms);
    F ("decay", "Decay", range (5, 5000, 400), 300, ms);
    F ("sustain", "Sustain", NormalisableRange<float> (0, 1), 0.8f, pct);
    F ("release", "Release", range (5, 5000, 400), 200, ms);
    C ("filtertype", "Filter Type", { "Low-pass", "Band-pass", "High-pass" }, 0);
    F ("cutoff", "Cutoff", range (20, 20000, 1000), 8000, hz);
    F ("res", "Resonance", NormalisableRange<float> (0, 1), 0.15f, pct);
    F ("fenv", "Filter Env", NormalisableRange<float> (-1, 1), 0, pctS);
    F ("keyfollow", "Key Follow", NormalisableRange<float> (0, 1), 0.3f, pct);
    F ("fattack", "Filter Attack", range (0.5f, 5000, 100), 2, ms);
    F ("fdecay", "Filter Decay", range (5, 5000, 400), 300, ms);
    F ("fsustain", "Filter Sustain", NormalisableRange<float> (0, 1), 0.5f, pct);
    F ("frelease", "Filter Release", range (5, 5000, 400), 200, ms);
    F ("lforate", "LFO Rate", range (0.05f, 20, 2), 4, [] (float v, int) { return String (v, v < 1 ? 2 : 1) + " Hz"; });
    F ("lfodepth", "LFO Depth", NormalisableRange<float> (0, 1), 0, pct);
    C ("lfodest", "LFO Target", { "Pitch", "Filter", "Volume", "Pan" }, 1);
    F ("sub", "Sub", NormalisableRange<float> (0, 1), 0, pct);
    F ("drive", "Drive", NormalisableRange<float> (0, 1), 0, pct);
    B ("mono", "Mono", false);
    F ("glide", "Glide", range (0, 2000, 200), 0, ms);
    F ("velbright", "Velocity Brightness", NormalisableRange<float> (0, 1), 0.4f, pct);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { "unison", 1 }, "Unison", 1, 7, 1));
    F ("detune", "Unison Detune", NormalisableRange<float> (0, 50), 10, [] (float v, int) { return String ((int) std::round (v)) + " c"; });
    F ("level", "Output", NormalisableRange<float> (-24, 12, 0.1f), -6, dbs);
    // FX
    C ("disttype", "Distortion Type", drives, 0);
    F ("dist", "Distortion", NormalisableRange<float> (0, 1), 0, pct);
    F ("fxhp", "Filter HP", range (20, 20000, 1000), 20, hz);
    F ("fxlp", "Filter LP", range (20, 20000, 1000), 20000, hz);
    F ("eqlow", "EQ Low", NormalisableRange<float> (-12, 12, 0.1f), 0, dbs);
    F ("eqmid", "EQ Mid", NormalisableRange<float> (-12, 12, 0.1f), 0, dbs);
    F ("eqhigh", "EQ High", NormalisableRange<float> (-12, 12, 0.1f), 0, dbs);
    F ("comp", "Compressor", NormalisableRange<float> (0, 1), 0, pct);
    F ("chorus", "Chorus", NormalisableRange<float> (0, 1), 0, pct);
    F ("phaser", "Phaser", NormalisableRange<float> (0, 1), 0, pct);
    F ("flanger", "Flanger", NormalisableRange<float> (0, 1), 0, pct);
    F ("delay", "Delay", NormalisableRange<float> (0, 1), 0, pct);
    C ("delaytime", "Delay Time", dts, 3);
    F ("feedback", "Delay Feedback", NormalisableRange<float> (0, 0.9f), 0.35f, pct);
    F ("width", "Width", NormalisableRange<float> (0, 2), 1, pct);
    F ("space", "Space", NormalisableRange<float> (0, 1), 0, pct);
    F ("spacesize", "Space Size", NormalisableRange<float> (0, 1), 0.5f, pct);
    // Macros
    const int defDest[4] = { 2, 14, 11, 0 };   // Filter LP, Space, Delay, Distortion
    for (int i = 1; i <= 4; ++i)
    {
        F (("macro" + String (i)).toRawUTF8(), ("Macro " + String (i)).toRawUTF8(), NormalisableRange<float> (0, 1), 0.5f, pct);
        C (("macro" + String (i) + "dest").toRawUTF8(), ("Macro " + String (i) + " Target").toRawUTF8(), macroDestNames(), defDest[i - 1]);
    }
    return l;
}

pm::SynthSettings PM82AudioProcessor::synthSettings() const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    pm::SynthSettings s;
    s.attack = v ("attack"); s.decay = v ("decay"); s.sustain = v ("sustain"); s.release = v ("release");
    s.filterType = (int) v ("filtertype"); s.cutoff = v ("cutoff"); s.res = v ("res"); s.fenv = v ("fenv"); s.keyFollow = v ("keyfollow");
    s.fA = v ("fattack"); s.fD = v ("fdecay"); s.fS = v ("fsustain"); s.fR = v ("frelease");
    s.lfoRate = v ("lforate"); s.lfoDepth = v ("lfodepth"); s.lfoDest = (int) v ("lfodest");
    s.sub = v ("sub"); s.drive = v ("drive"); s.mono = v ("mono") > 0.5f && v ("stab") < 0.5f; s.glide = v ("glide"); s.velBright = v ("velbright");
    s.unison = (int) v ("unison"); s.detune = v ("detune"); s.level = v ("level");
    s.source = (int) v ("source"); s.layerMix = v ("layermix"); s.sampleRoot = (int) v ("sampleroot");
    return s;
}

pm::FxSettings PM82AudioProcessor::fxSettings() const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    pm::FxSettings f;
    f.distType = (int) v ("disttype"); f.dist = v ("dist"); f.hp = v ("fxhp"); f.lp = v ("fxlp");
    f.eqLow = v ("eqlow"); f.eqMid = v ("eqmid"); f.eqHigh = v ("eqhigh"); f.comp = v ("comp");
    f.chorus = v ("chorus"); f.phaser = v ("phaser"); f.flanger = v ("flanger");
    f.delay = v ("delay"); f.delayTime = (int) v ("delaytime"); f.feedback = v ("feedback");
    f.width = v ("width"); f.space = v ("space"); f.spaceSize = v ("spacesize");
    return f;
}

void PM82AudioProcessor::setParam (const juce::String& id, float value)
{
    if (auto* prm = apvts.getParameter (id)) { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 (value)); prm->endChangeGesture(); }
}

void PM82AudioProcessor::loadPreset (int index)
{
    const auto& all = pm::factoryPresets();
    index = juce::jlimit (0, (int) all.size() - 1, index);
    const auto& p = all[(size_t) index];
    applying = true;
    const auto& s = p.synth; const auto& f = p.fx;
    setParam ("attack", s.attack); setParam ("decay", s.decay); setParam ("sustain", s.sustain); setParam ("release", s.release);
    setParam ("filtertype", (float) s.filterType); setParam ("cutoff", s.cutoff); setParam ("res", s.res); setParam ("fenv", s.fenv); setParam ("keyfollow", s.keyFollow);
    setParam ("fattack", s.fA); setParam ("fdecay", s.fD); setParam ("fsustain", s.fS); setParam ("frelease", s.fR);
    setParam ("lforate", s.lfoRate); setParam ("lfodepth", s.lfoDepth); setParam ("lfodest", (float) s.lfoDest);
    setParam ("sub", s.sub); setParam ("drive", s.drive); setParam ("mono", s.mono ? 1.0f : 0.0f); setParam ("glide", s.glide); setParam ("velbright", s.velBright);
    setParam ("unison", (float) s.unison); setParam ("detune", s.detune); setParam ("level", s.level);
    setParam ("disttype", (float) f.distType); setParam ("dist", f.dist); setParam ("fxhp", f.hp); setParam ("fxlp", f.lp);
    setParam ("eqlow", f.eqLow); setParam ("eqmid", f.eqMid); setParam ("eqhigh", f.eqHigh); setParam ("comp", f.comp);
    setParam ("chorus", f.chorus); setParam ("phaser", f.phaser); setParam ("flanger", f.flanger);
    setParam ("delay", f.delay); setParam ("delaytime", (float) f.delayTime); setParam ("feedback", f.feedback);
    setParam ("width", f.width); setParam ("space", f.space); setParam ("spacesize", f.spaceSize);
    engine.setOsc (p.osc);
    presetIndex = index;
    setUserPreset ({});
    syncMacros();
    applying = false;
    updateHostDisplay();
}

void PM82AudioProcessor::syncMacros()
{   // each macro knob shows where its FX dial is now
    const bool was = applying; applying = true;
    for (int i = 1; i <= 4; ++i)
    {
        const int d = (int) apvts.getRawParameterValue ("macro" + juce::String (i) + "dest")->load();
        if (auto* target = apvts.getParameter (macroDestId (d)))
            if (auto* m = apvts.getParameter ("macro" + juce::String (i))) m->setValueNotifyingHost (target->getValue());
    }
    applying = was;
}

void PM82AudioProcessor::parameterChanged (const juce::String& id, float)
{
    if (applying) return;
    if (id.endsWith ("dest")) destDirty = true;
    else for (int i = 0; i < 4; ++i) if (id == "macro" + juce::String (i + 1)) macroDirty[i] = true;
    if (juce::MessageManager::getInstanceWithoutCreating() != nullptr && juce::MessageManager::getInstance()->isThisTheMessageThread()) handleAsyncUpdate();
    else triggerAsyncUpdate();
}

void PM82AudioProcessor::handleAsyncUpdate()
{
    if (destDirty.exchange (false)) syncMacros();
    for (int i = 0; i < 4; ++i)
        if (macroDirty[i].exchange (false))
        {
            const int d = (int) apvts.getRawParameterValue ("macro" + juce::String (i + 1) + "dest")->load();
            const float v = apvts.getParameter ("macro" + juce::String (i + 1))->getValue();
            if (auto* target = apvts.getParameter (macroDestId (d)))
            { applying = true; target->beginChangeGesture(); target->setValueNotifyingHost (v); target->endChangeGesture(); applying = false; }
        }
}

void PM82AudioProcessor::toggleFavourite (const juce::String& name)
{
    if (favourites.contains (name)) favourites.removeString (name); else favourites.add (name);
    saveFavourites();
}

float PM82AudioProcessor::loadUiScale() { juce::PropertiesFile pf (settingsOptions()); return (float) pf.getDoubleValue ("PM82Scale", 0.0); }
void PM82AudioProcessor::saveUiScale (float scale) { juce::PropertiesFile pf (settingsOptions()); pf.setValue ("PM82Scale", (double) scale); pf.saveIfNeeded(); }

void PM82AudioProcessor::saveFavourites()
{
    juce::PropertiesFile pf (settingsOptions());
    pf.setValue ("PM82Favourites", favourites.joinIntoString ("|"));
    pf.saveIfNeeded();
}

bool PM82AudioProcessor::loadSample (const juce::File& f, juce::String* error)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr) { if (error) *error = "Can't read that file. Use WAV, AIFF or FLAC."; return false; }
    const int len = (int) std::min<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 30.0));
    auto d = std::make_shared<pm::SampleData>();
    d->buf.setSize (2, len); d->rate = r->sampleRate; d->name = f.getFileNameWithoutExtension();
    r->read (&d->buf, 0, len, 0, true, true);
    if (r->numChannels == 1) d->buf.copyFrom (1, 0, d->buf, 0, 0, len);
    const float pk = d->buf.getMagnitude (0, len);
    if (pk > 1.0e-6f) d->buf.applyGain (0.89f / pk);       // level it so every sample plays at the same volume
    const int root = pm::estimateRootNote (d->buf, d->rate);
    engine.setSample (d);
    sampleFile = f;
    if (! applying)
    {
        setParam ("sampleroot", (float) root);
        if ((int) apvts.getRawParameterValue ("source")->load() == pm::srcSynth) setParam ("source", (float) pm::srcSample);
    }
    return true;
}

void PM82AudioProcessor::clearSample() { engine.setSample (nullptr); sampleFile = juce::File(); setParam ("source", (float) pm::srcSynth); }
juce::String PM82AudioProcessor::sampleName() const { auto s = engine.getSample(); return s ? s->name : juce::String(); }

void PM82AudioProcessor::audition (int note, double seconds)
{
    auditionLen = (int) (seconds * sr);
    auditionNote = note;
}

bool PM82AudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo();
}

void PM82AudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    engine.prepare (sr, samplesPerBlock);
    fx.prepare (sr, samplesPerBlock);
}

void PM82AudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    buffer.clear();
    const int n = buffer.getNumSamples();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);     // adds on-screen keys, and lights keys from MIDI
    auto fs = fxSettings();
    if (auto* ph = getPlayHead()) if (auto pos = ph->getPosition()) if (auto b = pos->getBpm()) fs.bpm = *b;
    // pitch bend / mod wheel: from MIDI, or the on-screen wheels (whichever is moved further)
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        if (msg.isPitchWheel()) midiBend = (float) (msg.getPitchWheelValue() - 8192) / 8192.0f;
        else if (msg.isController() && msg.getControllerNumber() == 1) midiMod = (float) msg.getControllerValue() / 127.0f;
    }
    auto ss = synthSettings();
    const float wb = wheelBend.load(), mb = midiBend.load();
    ss.bend = 2.0f * (std::abs (wb) > std::abs (mb) ? wb : mb);                 // +/- 2 semitones
    ss.modWheel = std::max (wheelMod.load(), midiMod.load());
    engine.setSettings (ss);

    // changing STAB mode or the key while notes are held would leave chords hanging, so let them go
    const int st = stabOn() ? 1 : 0, ky = keyRoot(), sc = majorKey() ? 1 : 0, sv = seventh() ? 1 : 0;
    if (st != lastStab || ky != lastKey || sc != lastScale || sv != lastSeventh) { if (lastStab >= 0) engine.allNotesOff(); lastStab = st; lastKey = ky; lastScale = sc; lastSeventh = sv; }

    auto startNote = [&] (int note, float vel, int tag)
    {
        if (st) for (int c : pm::stabChord (note, ky, sc == 1, sv == 1)) engine.noteOn (c, vel, tag);
        else engine.noteOn (note, vel, tag);
        lastTrigger = (float) juce::Time::getMillisecondCounterHiRes();
    };

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    std::vector<float> tmpR; if (R == nullptr) { tmpR.assign ((size_t) n, 0.0f); R = tmpR.data(); }

    int pos = 0;
    auto renderTo = [&] (int end)
    {
        while (pos < end)
        {
            int m = end - pos;
            if (auditionLeft > 0) m = std::min (m, auditionLeft);
            engine.render (L + pos, R + pos, m);
            if (auditionLeft > 0) { auditionLeft -= m; if (auditionLeft <= 0) engine.noteOff (auditionTag); }
            pos += m;
        }
    };
    const int an = auditionNote.exchange (-1);
    if (an >= 0)
    {
        if (auditionLeft > 0) engine.noteOff (auditionTag);
        auditionTag = 100000 + an; auditionLeft = std::max (1, auditionLen.load());
        if (an >= 1000) { for (int c : pm::stabChord (an - 1000, ky, sc == 1, sv == 1)) engine.noteOn (c, 0.85f, auditionTag); lastTrigger = (float) juce::Time::getMillisecondCounterHiRes(); }
        else startNote (an, 0.85f, auditionTag);
    }
    for (const auto m : midi)
    {
        const auto msg = m.getMessage();
        renderTo (juce::jlimit (0, n, m.samplePosition));
        if (msg.isNoteOn()) startNote (msg.getNoteNumber(), msg.getFloatVelocity(), msg.getNoteNumber());
        else if (msg.isNoteOff()) engine.noteOff (msg.getNoteNumber());
        else if (msg.isAllNotesOff() || msg.isAllSoundOff()) engine.allNotesOff();
    }
    renderTo (n);
    fx.process (L, R, n, fs);
    if (buffer.getNumChannels() == 1) for (int i = 0; i < n; ++i) L[i] = 0.5f * (L[i] + R[i]);
    voiceCount = engine.activeVoices();
}

juce::File PM82AudioProcessor::userPresetFolder() { return juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("PM82 Presets"); }

juce::Array<juce::File> PM82AudioProcessor::userPresetFiles()
{
    auto files = userPresetFolder().findChildFiles (juce::File::findFiles, false, "*.pm82");
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b) { return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0; });
    return files;
}

bool PM82AudioProcessor::saveUserPreset (const juce::File& f)
{
    const auto before = currentUserPreset();
    setUserPreset (f.getFileNameWithoutExtension());
    juce::MemoryBlock mb; getStateInformation (mb);
    f.getParentDirectory().createDirectory();
    const bool ok = f.replaceWithData (mb.getData(), mb.getSize());
    if (! ok) setUserPreset (before);
    return ok;
}

bool PM82AudioProcessor::loadUserPreset (const juce::File& f)
{
    juce::MemoryBlock mb;
    if (! f.loadFileAsData (mb) || mb.getSize() == 0) return false;
    if (getXmlFromBinary (mb.getData(), (int) mb.getSize()) == nullptr) return false;
    setStateInformation (mb.getData(), (int) mb.getSize());
    setUserPreset (f.getFileNameWithoutExtension());     // named after the file, even if it was renamed
    return true;
}

juce::AudioProcessorEditor* PM82AudioProcessor::createEditor() { return new PM82AudioProcessorEditor (*this); }

void PM82AudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto st = apvts.copyState();
    st.setProperty ("presetIndex", presetIndex.load(), nullptr);
    st.setProperty ("presetName", pm::factoryPresets()[(size_t) presetIndex.load()].name, nullptr);
    st.setProperty ("samplePath", sampleFile.getFullPathName(), nullptr);
    st.setProperty ("userPreset", currentUserPreset(), nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, destData);
}

void PM82AudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto vt = juce::ValueTree::fromXml (*xml);
            applying = true;
            apvts.replaceState (vt);
            int idx = (int) vt.getProperty ("presetIndex", 0);
            const juce::String nm = vt.getProperty ("presetName", "").toString();
            const auto& all = pm::factoryPresets();
            for (int i = 0; i < (int) all.size(); ++i) if (all[(size_t) i].name == nm) idx = i;    // survives presets being reordered later
            idx = juce::jlimit (0, (int) all.size() - 1, idx);
            engine.setOsc (all[(size_t) idx].osc); presetIndex = idx;
            setUserPreset (vt.getProperty ("userPreset", "").toString());
            const juce::String sp = vt.getProperty ("samplePath", "").toString();
            if (sp.isNotEmpty() && juce::File::isAbsolutePath (sp) && juce::File (sp).existsAsFile()) loadSample (juce::File (sp));
            else { engine.setSample (nullptr); sampleFile = juce::File(); }
            applying = false;
        }
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PM82AudioProcessor(); }
