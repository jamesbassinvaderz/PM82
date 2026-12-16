#pragma once

#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"

namespace pm
{
const juce::Colour yellow { 0xfff5ff00 };
const juce::Colour black  { 0xff000000 };
const juce::Colour panel  { 0xff121212 };
const juce::Colour grey   { 0xff8a8a8a };

class PMLookAndFeel : public juce::LookAndFeel_V4
{
public:
    PMLookAndFeel();
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float start, float end, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
};

// The 7 STAB chords (white keys C..B), as pads you can click
class ChordPads : public juce::Component
{
public:
    explicit ChordPads (PM82AudioProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    int flash = -1; double flashAt = 0;
private:
    PM82AudioProcessor& proc;
};
// The playable keyboard: yellow when pressed; in STAB mode the white keys show their chords
class SynthKeyboard : public juce::MidiKeyboardComponent
{
public:
    SynthKeyboard (PM82AudioProcessor& p);
    void drawWhiteNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver, juce::Colour, juce::Colour) override;
    void drawBlackNote (int note, juce::Graphics&, juce::Rectangle<float> area, bool isDown, bool isOver, juce::Colour) override;
    juce::String getWhiteNoteText (int note) override;
private:
    PM82AudioProcessor& proc;
};

// PITCH and MOD wheels. PITCH springs back to the middle when you let go.
class Wheel : public juce::Component, public juce::SettableTooltipClient, private juce::Timer
{
public:
    Wheel (std::atomic<float>& target, bool springBack, std::function<float()> fromMidi);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
private:
    void timerCallback() override;
    std::atomic<float>& value; bool spring; std::function<float()> midi;
    float startVal = 0; int startY = 0; float shown = -99.0f;
};

// Holds the whole front panel so it can be scaled up or down as one
struct Panel : public juce::Component
{
    std::function<void (juce::Graphics&)> painter;
    void paint (juce::Graphics& g) override { if (painter) painter (g); }
};
} // namespace pm

class PM82AudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer, private juce::ListBoxModel
{
public:
    explicit PM82AudioProcessorEditor (PM82AudioProcessor&);
    ~PM82AudioProcessorEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;
    static constexpr int W = 1280, H = 1060;    // design size; the window scales this

    // the preset list (public for the tests)
    void refilter();
    int  visibleCount() const { return (int) visible.size(); }
    int  userCount() const { int n = 0; for (int v : visible) n += v < 0; return n; }
    void selectRowForTest (int row) { list.selectRow (row); }
    juce::String shownName() const { return presetName.getText(); }
    pm::SynthKeyboard& getKeyboard() { return keyboard; }
    juce::TextEditor search;
    juce::ComboBox genreBox;
    void setCategory (int c);   // -1 = all
    void pickRandom();

private:
    void timerCallback() override;
    int getNumRows() override { return (int) visible.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void selectedRowsChanged (int row) override;

    juce::Label& label (const juce::String& text, const juce::String& tag, bool yellowText = false);
    void place (const juce::String& tag, int x, int y, int w);
    juce::Slider& knob (const char* id, const juce::String& name, const juce::String& tip, int tab);
    juce::ComboBox& combo (const char* id, const juce::String& name, const juce::String& tip, int tab);
    void setChoice (const char* id, int index);
    void showTab (int t);
    void selectCurrentInList();
    void layout();
    void paintPanel (juce::Graphics&);
    void setOctave (int lowest);

    PM82AudioProcessor& proc;
    pm::PMLookAndFeel lnf;
    juce::Image logo;

    // browser
    std::array<juce::TextButton, 10> catBtns;
    juce::TextButton favOnly { juce::String (juce::CharPointer_UTF8 ("\xe2\x98\x85")) }, randomBtn { "RANDOM" }, loadSampleBtn { "LOAD SAMPLE" }, clearSampleBtn { "CLEAR" };
    juce::ListBox list;
    std::vector<int> visible;
    int category = -1;
    juce::Label sampleLabel, presetName, presetInfo, info;
    juce::ComboBox rootBox;
    // top
    std::array<juce::TextButton, 3> sourceBtns;
    juce::TextButton stabBtn { "STAB MODE" }, minorBtn { "MINOR" }, majorBtn { "MAJOR" }, seventhBtn { "7TH" }, monoBtn { "MONO" };
    juce::TextButton synthTab { "SYNTH" }, fxTab { "FX" }, savePresetBtn { "SAVE PRESET" }, loadPresetBtn { "LOAD PRESET" };
    pm::ChordPads chordPads;
    pm::SynthKeyboard keyboard;
    pm::Wheel pitchWheel, modWheel;
    juce::TextButton octDown { "<" }, octUp { ">" };
    juce::Label octLabel;
    pm::Panel panelComp;
    std::unique_ptr<juce::TooltipWindow> tooltips;
    int tab = 0;

    std::map<juce::String, juce::Slider*> knobs;
    std::map<juce::String, juce::ComboBox*> combos;
    std::map<juce::Component*, int> tabOf;
    juce::OwnedArray<juce::Slider> ownedKnobs;
    juce::OwnedArray<juce::ComboBox> ownedCombos;
    juce::OwnedArray<juce::Label> labels;

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    juce::OwnedArray<SA> sAtt; juce::OwnedArray<CA> cAtt; juce::OwnedArray<BA> bAtt;
    std::unique_ptr<juce::FileChooser> chooser;
    int shownPreset = -1; juce::String shownUser { "\x01" };
    juce::Array<juce::File> userFiles;
    static constexpr int userCategory = 8;
    void savePresetDialog();
    bool listUpdating = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PM82AudioProcessorEditor)
};
