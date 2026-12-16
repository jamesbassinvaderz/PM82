#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_formats/juce_audio_formats.h>
#include "SynthEngine.h"
#include "FxChain.h"
#include "Presets.h"

class PM82AudioProcessor : public juce::AudioProcessor,
                           private juce::AudioProcessorValueTreeState::Listener,
                           private juce::AsyncUpdater
{
public:
    PM82AudioProcessor();
    ~PM82AudioProcessor() override;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    using juce::AudioProcessor::processBlock;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int) pm::factoryPresets().size(); }
    int getCurrentProgram() override { return presetIndex.load(); }
    void setCurrentProgram (int i) override { loadPreset (i); }
    const juce::String getProgramName (int i) override { return juce::isPositiveAndBelow (i, getNumPrograms()) ? pm::factoryPresets()[(size_t) i].name : juce::String(); }
    void changeProgramName (int, const juce::String&) override {}
    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    juce::MidiKeyboardState keyboardState;                       // the on-screen keyboard
    std::atomic<float> wheelBend { 0.0f }, wheelMod { 0.0f };   // on-screen wheels (bend -1..1, mod 0..1)
    float shownBend() const { return midiBend.load(); }
    float shownMod() const { return midiMod.load(); }

    // Presets, favourites
    void loadPreset (int index);
    int  currentPreset() const { return presetIndex.load(); }
    bool isFavourite (const juce::String& name) const { return favourites.contains (name); }
    void toggleFavourite (const juce::String& name);
    bool saveUserPreset (const juce::File& f);
    bool loadUserPreset (const juce::File& f);
    static float loadUiScale();                                 // remembered window size (0 = not set yet)
    static void  saveUiScale (float scale);
    static juce::File userPresetFolder();                       // Documents/PM82 Presets
    static juce::Array<juce::File> userPresetFiles();           // *.pm82 in that folder, A-Z
    juce::String currentUserPreset() const { const juce::SpinLock::ScopedLockType l (userLock); return userPreset; }   // "" = a factory sound
    static juce::String favKey (const juce::String& userName) { return "user:" + userName; }

    // Your own samples
    bool loadSample (const juce::File& f, juce::String* error = nullptr);
    void clearSample();
    juce::String sampleName() const;
    juce::File samplePath() const { return sampleFile; }

    // STAB / audition
    void audition (int note, double seconds = 0.6);           // plays a note (or, in STAB mode, a chord) from the screen
    void auditionChord (int whiteKeyNote, double seconds = 0.6) { audition (1000 + whiteKeyNote, seconds); }   // always the chord
    bool stabOn() const { return apvts.getRawParameterValue ("stab")->load() > 0.5f; }
    int  keyRoot() const { return (int) apvts.getRawParameterValue ("key")->load(); }
    bool majorKey() const { return (int) apvts.getRawParameterValue ("scale")->load() == 1; }
    bool seventh() const { return apvts.getRawParameterValue ("seventh")->load() > 0.5f; }
    float lastPlayed() const { return lastTrigger.load(); }
    int activeVoices() const { return voiceCount.load(); }

    static const juce::StringArray& macroDestNames();
    static const char* macroDestId (int i);

    pm::SynthSettings synthSettings() const;
    pm::FxSettings fxSettings() const;

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout createLayout();
    void parameterChanged (const juce::String&, float) override;
    void handleAsyncUpdate() override;
    void setParam (const juce::String& id, float value);
    void syncMacros();
    void saveFavourites();

    pm::SynthEngine engine;
    pm::FxChain fx;
    double sr = 44100.0;
    std::atomic<int> presetIndex { 0 };
    juce::StringArray favourites;
    juce::File sampleFile;
    juce::String userPreset; mutable juce::SpinLock userLock;
    void setUserPreset (const juce::String& n) { const juce::SpinLock::ScopedLockType l (userLock); userPreset = n; }
    bool applying = false;
    std::atomic<bool> macroDirty[4] { {false}, {false}, {false}, {false} }, destDirty { false }, panicFlag { false };
    std::atomic<float> lastTrigger { 0.0f };
    std::atomic<int> voiceCount { 0 };
    std::atomic<float> midiBend { 0.0f }, midiMod { 0.0f };    // last pitch-bend / mod-wheel from MIDI (-1..1, 0..1)
    // audition requests from the screen
    std::atomic<int> auditionNote { -1 }; std::atomic<int> auditionLen { 0 };
    int auditionTag = -1, auditionLeft = 0;
    int lastStab = -1, lastKey = -1, lastScale = -1, lastSeventh = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PM82AudioProcessor)
};
