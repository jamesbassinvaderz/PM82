#include "PluginEditor.h"
#include "BinaryData.h"

namespace pm
{
PMLookAndFeel::PMLookAndFeel()
{
    setColour (juce::ComboBox::backgroundColourId, panel);
    setColour (juce::ComboBox::outlineColourId, yellow.withAlpha (0.6f));
    setColour (juce::ComboBox::textColourId, juce::Colours::white);
    setColour (juce::ComboBox::arrowColourId, yellow);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff0d0d0d));
    setColour (juce::PopupMenu::highlightedBackgroundColourId, yellow);
    setColour (juce::PopupMenu::highlightedTextColourId, black);
    setColour (juce::PopupMenu::textColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxTextColourId, juce::Colours::white);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Label::textColourId, juce::Colours::white);
    setColour (juce::ToggleButton::textColourId, juce::Colours::white);
    setColour (juce::ToggleButton::tickColourId, yellow);
    setColour (juce::ToggleButton::tickDisabledColourId, grey);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff1e1e1e));
    setColour (juce::TooltipWindow::textColourId, juce::Colours::white);
}

void PMLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                      float start, float end, juce::Slider& s)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (6.0f);
    const float r = std::min (bounds.getWidth(), bounds.getHeight()) / 2.0f;
    const auto c = bounds.getCentre();
    const float angle = start + pos * (end - start);
    juce::Path track, val;
    track.addCentredArc (c.x, c.y, r - 4, r - 4, 0.0f, start, end, true);
    g.setColour (juce::Colour (0xff2a2a2a));
    g.strokePath (track, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    const bool bipolar = s.getMinimum() < 0.0 && s.getMaximum() > 0.0;
    const float from = bipolar ? (start + end) / 2.0f : start;
    val.addCentredArc (c.x, c.y, r - 4, r - 4, 0.0f, std::min (from, angle), std::max (from, angle), true);
    g.setColour (yellow);
    g.strokePath (val, juce::PathStrokeType (4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (juce::Colour (0xff1c1c1c));
    g.fillEllipse (juce::Rectangle<float> (r * 1.3f, r * 1.3f).withCentre (c));
    juce::Path ptr;
    ptr.addRoundedRectangle (-1.5f, -r * 0.62f, 3.0f, r * 0.34f, 1.5f);
    g.setColour (juce::Colours::white);
    g.fillPath (ptr, juce::AffineTransform::rotation (angle).translated (c));
}

void PMLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const bool on = b.getToggleState();
    juce::Colour fill = on ? yellow : juce::Colour (0xff1c1c1c);
    if (down) fill = fill.darker (0.25f); else if (over) fill = fill.brighter (0.12f);
    g.setColour (fill);
    g.fillRoundedRectangle (r, 5.0f);
    if (! on) { g.setColour (yellow.withAlpha (0.45f)); g.drawRoundedRectangle (r, 5.0f, 1.2f); }
    b.setColour (juce::TextButton::textColourOffId, on ? black : juce::Colours::white);
    b.setColour (juce::TextButton::textColourOnId, black);
}

juce::Font PMLookAndFeel::getTextButtonFont (juce::TextButton&, int h)
{
    return juce::Font (juce::FontOptions (std::min (18.0f, h * 0.42f), juce::Font::bold));
}

//==============================================================================
void ChordPads::paint (juce::Graphics& g)
{
    static const char* white[7] = { "C", "D", "E", "F", "G", "A", "B" };
    const bool on = proc.stabOn();
    const int w = (getWidth() - 6 * 8) / 7;
    const bool lit = juce::Time::getMillisecondCounterHiRes() - flashAt < 160.0;
    for (int d = 0; d < 7; ++d)
    {
        auto r = juce::Rectangle<float> ((float) (d * (w + 8)), 0.0f, (float) w, (float) getHeight());
        const bool f = lit && flash == d;
        g.setColour (f ? yellow : juce::Colour (on ? 0xff1c1c1c : 0xff141414)); g.fillRoundedRectangle (r, 8.0f);
        g.setColour (on ? yellow.withAlpha (f ? 1.0f : 0.7f) : juce::Colour (0xff333333)); g.drawRoundedRectangle (r.reduced (1.0f), 8.0f, 1.5f);
        const auto txt = f ? juce::Colours::black : (on ? juce::Colours::white : grey);
        g.setColour (f ? juce::Colours::black : grey); g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
        g.drawText (juce::String ("KEY ") + white[d], r.reduced (8, 6).toNearestInt(), juce::Justification::topLeft);
        g.setColour (f ? juce::Colours::black : yellow); g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (pm::romanNumeral (d, proc.majorKey(), proc.seventh()), r.reduced (8, 6).toNearestInt(), juce::Justification::topRight);
        g.setColour (txt); g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
        g.drawText (pm::chordName (d, proc.keyRoot(), proc.majorKey(), proc.seventh()), r.reduced (8, 6).toNearestInt(), juce::Justification::bottomLeft);
    }
}

void ChordPads::mouseDown (const juce::MouseEvent& e)
{
    static const int whiteNote[7] = { 60, 62, 64, 65, 67, 69, 71 };
    const int w = (getWidth() - 6 * 8) / 7;
    const int d = juce::jlimit (0, 6, e.x / (w + 8));
    flash = d; flashAt = juce::Time::getMillisecondCounterHiRes();
    proc.auditionChord (whiteNote[d]);
    repaint();
}

//==============================================================================
SynthKeyboard::SynthKeyboard (PM82AudioProcessor& p)
    : juce::MidiKeyboardComponent (p.keyboardState, juce::KeyboardComponentBase::horizontalKeyboard), proc (p)
{
    setScrollButtonsVisible (false);
    setVelocity (0.85f, true);              // click lower on a key = harder
    setBlackNoteLengthProportion (0.62f);
    setBlackNoteWidthProportion (0.62f);
    setOctaveForMiddleC (3);                // middle C = C3, like Ableton
    setColour (keySeparatorLineColourId, juce::Colour (0xff2a2a2a));
    setColour (shadowColourId, juce::Colours::transparentBlack);
    setColour (upDownButtonBackgroundColourId, juce::Colours::black);
}

void SynthKeyboard::drawWhiteNote (int note, juce::Graphics& g, juce::Rectangle<float> a, bool down, bool over, juce::Colour, juce::Colour)
{
    auto r = a.reduced (1.0f, 0.0f);
    const bool stab = proc.stabOn();
    juce::ColourGradient grad (down ? yellow : juce::Colour (0xfff4f4f0), r.getX(), r.getY(),
                               down ? juce::Colour (0xffd8e000) : juce::Colour (over ? 0xffdedbd0 : 0xffd6d4cc), r.getX(), r.getBottom(), false);
    g.setGradientFill (grad);
    g.fillRoundedRectangle (r.withTrimmedTop (-4.0f), 3.0f);
    g.setColour (juce::Colours::black.withAlpha (0.25f)); g.fillRect (r.withHeight (5.0f));          // shadow under the panel edge
    if (! down) { g.setColour (juce::Colours::black.withAlpha (0.12f)); g.fillRect (r.removeFromBottom (5.0f)); }
    const int pc = note % 12;
    if (stab)
    {
        static const int deg[12] = { 0, -1, 1, -1, 2, 3, -1, 4, -1, 5, -1, 6 };
        const auto name = chordName (deg[pc], proc.keyRoot(), proc.majorKey(), proc.seventh());
        g.setColour (down ? juce::Colours::black : juce::Colour (0xff222222));
        g.setFont (juce::FontOptions (a.getWidth() > 26 ? 11.0f : 9.0f, juce::Font::bold));
        g.drawFittedText (name, a.reduced (2.0f, 0.0f).withTrimmedBottom (20.0f).removeFromBottom (16.0f).toNearestInt(), juce::Justification::centred, 1, 0.6f);
    }
    if (pc == 0)
    {
        g.setColour (juce::Colour (down ? 0xff000000 : 0xff777777));
        g.setFont (juce::FontOptions (10.0f, juce::Font::bold));
        g.drawText (juce::MidiMessage::getMidiNoteName (note, true, true, 3), a.withTrimmedBottom (4.0f).removeFromBottom (14.0f).toNearestInt(), juce::Justification::centred);
    }
}

void SynthKeyboard::drawBlackNote (int, juce::Graphics& g, juce::Rectangle<float> a, bool down, bool over, juce::Colour)
{
    const bool stab = proc.stabOn();
    auto r = a.withTrimmedTop (-4.0f);
    g.setColour (juce::Colours::black); g.fillRoundedRectangle (r, 3.0f);
    auto top = r.reduced (2.5f, 0.0f).withTrimmedBottom (down ? 2.0f : 7.0f);
    juce::ColourGradient grad (down ? yellow : juce::Colour (stab ? 0xff1a1a1a : (over ? 0xff3a3a3a : 0xff2c2c2c)), top.getX(), top.getY(),
                               down ? juce::Colour (0xffc8d000) : juce::Colour (stab ? 0xff101010 : 0xff141414), top.getX(), top.getBottom(), false);
    g.setGradientFill (grad); g.fillRoundedRectangle (top, 2.5f);
    if (! down && ! stab) { g.setColour (juce::Colours::white.withAlpha (0.10f)); g.fillRect (top.reduced (2.0f, 0.0f).withHeight (top.getHeight() * 0.7f).removeFromLeft (2.0f)); }
}

juce::String SynthKeyboard::getWhiteNoteText (int) { return {}; }   // drawn above

//==============================================================================
Wheel::Wheel (std::atomic<float>& target, bool springBack, std::function<float()> fromMidi)
    : value (target), spring (springBack), midi (std::move (fromMidi))
{
    setMouseCursor (juce::MouseCursor::UpDownResizeCursor);
    startTimerHz (30);
}

void Wheel::paint (juce::Graphics& g)
{
    auto b = getLocalBounds().toFloat();
    g.setColour (juce::Colours::black); g.fillRoundedRectangle (b, 6.0f);
    auto slot = b.reduced (6.0f, 6.0f);
    g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (slot, 4.0f);
    // the wheel: shaded drum with ridges that move as it turns
    const float v = shown;                                   // -1..1
    juce::ColourGradient drum (juce::Colour (0xff0e0e0e), slot.getX(), slot.getY(), juce::Colour (0xff0e0e0e), slot.getX(), slot.getBottom(), false);
    drum.addColour (0.5, juce::Colour (0xff3c3c3c));
    g.setGradientFill (drum); g.fillRoundedRectangle (slot.reduced (2.0f, 1.0f), 3.0f);
    g.saveState(); g.reduceClipRegion (slot.reduced (2.0f, 1.0f).toNearestInt());
    const float cy = slot.getCentreY(), rad = slot.getHeight() * 0.5f;
    for (int i = -12; i <= 12; ++i)
    {
        const float ang = (float) i * 0.13f + v * 0.9f;
        if (std::abs (ang) > 1.5f) continue;
        const float y = cy - std::sin (ang) * rad;
        g.setColour (juce::Colours::black.withAlpha (0.6f * std::cos (ang)));
        g.drawHorizontalLine ((int) y, slot.getX() + 3.0f, slot.getRight() - 3.0f);
    }
    // the marker
    const float my = cy - std::sin (v * 0.9f) * rad;
    g.setColour (yellow); g.fillRect (slot.getX() + 3.0f, my - 2.0f, slot.getWidth() - 6.0f, 4.0f);
    g.restoreState();
}

void Wheel::mouseDown (const juce::MouseEvent& e) { startVal = value.load(); startY = e.y; }
void Wheel::mouseDrag (const juce::MouseEvent& e)
{
    const float lo = spring ? -1.0f : 0.0f;
    value = juce::jlimit (lo, 1.0f, startVal - (float) (e.y - startY) / ((float) getHeight() * (spring ? 0.45f : 0.9f)));
}
void Wheel::mouseUp (const juce::MouseEvent&) { if (spring) value = 0.0f; }
void Wheel::mouseDoubleClick (const juce::MouseEvent&) { value = 0.0f; }

void Wheel::timerCallback()
{
    const float own = value.load(), m = midi ? midi() : 0.0f;
    const float v = spring ? (std::abs (own) > std::abs (m) ? own : m) : 2.0f * std::max (own, m) - 1.0f;   // MOD shown 0..1 as bottom..top
    if (std::abs (v - shown) > 0.002f) { shown = v; repaint(); }
}
} // namespace pm

//==============================================================================
juce::Label& PM82AudioProcessorEditor::label (const juce::String& t, const juce::String& tag, bool yellowText)
{
    auto* l = labels.add (new juce::Label());
    l->setText (t, juce::dontSendNotification);
    l->setFont (juce::FontOptions (12.0f, juce::Font::bold));
    l->setColour (juce::Label::textColourId, yellowText ? pm::yellow : pm::grey);
    l->setJustificationType (yellowText ? juce::Justification::centred : juce::Justification::centredLeft);
    l->setMinimumHorizontalScale (0.7f);
    l->getProperties().set ("tag", tag);
    addAndMakeVisible (l);
    return *l;
}

void PM82AudioProcessorEditor::place (const juce::String& tag, int x, int y, int w)
{
    for (auto* l : labels) if (l->getProperties()["tag"].toString() == tag) l->setBounds (x, y, w, 16);
}

juce::Slider& PM82AudioProcessorEditor::knob (const char* id, const juce::String& name, const juce::String& tip, int t)
{
    auto* k = ownedKnobs.add (new juce::Slider());
    k->setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k->setTextBoxStyle (juce::Slider::TextBoxBelow, false, 62, 18);
    k->setTooltip (tip);
    addAndMakeVisible (k);
    sAtt.add (new SA (proc.apvts, id, *k));
    knobs[id] = k; tabOf[k] = t;
    auto& l = label (name, juce::String ("k_") + id, true); tabOf[&l] = t;
    return *k;
}

juce::ComboBox& PM82AudioProcessorEditor::combo (const char* id, const juce::String& name, const juce::String& tip, int t)
{
    auto* c = ownedCombos.add (new juce::ComboBox());
    if (auto* prm = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id))) c->addItemList (prm->choices, 1);
    c->setTooltip (tip);
    addAndMakeVisible (c);
    cAtt.add (new CA (proc.apvts, id, *c));
    combos[id] = c; tabOf[c] = t;
    auto& l = label (name, juce::String ("c_") + id); tabOf[&l] = t;
    return *c;
}

PM82AudioProcessorEditor::PM82AudioProcessorEditor (PM82AudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), chordPads (p), keyboard (p),
      pitchWheel (p.wheelBend, true, [&p] { return p.shownBend(); }),
      modWheel (p.wheelMod, false, [&p] { return p.shownMod(); })
{
    setLookAndFeel (&lnf);
    logo = juce::ImageCache::getFromMemory (BinaryData::pianoman_logo_png, BinaryData::pianoman_logo_pngSize);

    // ---- browser
    label ("SOUNDS", "SOUNDS_T");
    const char* cats[10] = { "ALL", "BASS", "STAB", "LEAD", "PAD", "PLUCK", "ORGAN", "PIANO", "FX", "USER" };
    catBtns[9].setTooltip ("Your own presets (saved with SAVE PRESET).");
    for (int i = 0; i < 10; ++i)
    {
        catBtns[(size_t) i].setButtonText (cats[i]);
        catBtns[(size_t) i].onClick = [this, i] { setCategory (i - 1); };
        addAndMakeVisible (catBtns[(size_t) i]);
    }
    genreBox.addItem ("All genres", 1);
    for (int g = 0; g < pm::numGenres; ++g) genreBox.addItem (pm::genreName (g), g + 2);
    genreBox.setSelectedId (1, juce::dontSendNotification);
    genreBox.onChange = [this] { refilter(); };
    addAndMakeVisible (genreBox);
    search.setTextToShowWhenEmpty ("Search sounds", pm::grey);
    search.setColour (juce::TextEditor::backgroundColourId, juce::Colour (0xff1a1a1a));
    search.setColour (juce::TextEditor::outlineColourId, juce::Colour (0xff3a3a3a));
    search.setColour (juce::TextEditor::textColourId, juce::Colours::white);
    search.setFont (juce::FontOptions (15.0f));
    search.onTextChange = [this] { refilter(); };
    addAndMakeVisible (search);
    favOnly.setClickingTogglesState (true);
    favOnly.setTooltip ("Show only your starred sounds. Click the star next to a sound to star it.");
    favOnly.onClick = [this] { refilter(); };
    addAndMakeVisible (favOnly);
    list.setModel (this);
    list.setRowHeight (30);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colour (0xff0a0a0a));
    list.setColour (juce::ListBox::outlineColourId, juce::Colour (0xff262626));
    list.setOutlineThickness (1);
    addAndMakeVisible (list);
    randomBtn.setTooltip ("A random sound from the list.");
    randomBtn.onClick = [this] { pickRandom(); };
    addAndMakeVisible (randomBtn);

    label ("YOUR SAMPLE", "SAMPLE_T");
    loadSampleBtn.setTooltip ("Load your own WAV, AIFF or FLAC. PM82 finds its note and plays it across the keyboard.");
    loadSampleBtn.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Load a sample", juce::File::getSpecialLocation (juce::File::userMusicDirectory), "*.wav;*.aif;*.aiff;*.flac");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            if (! fc.getResult().existsAsFile()) return;
            juce::String err;
            if (proc.loadSample (fc.getResult(), &err)) { info.setText ("Loaded " + fc.getResult().getFileName() + ". Root note found: " + juce::MidiMessage::getMidiNoteName ((int) proc.apvts.getRawParameterValue ("sampleroot")->load(), true, true, 3), juce::dontSendNotification); proc.audition (60); }
            else info.setText (err, juce::dontSendNotification);
        });
    };
    clearSampleBtn.onClick = [this] { proc.clearSample(); };
    addAndMakeVisible (loadSampleBtn); addAndMakeVisible (clearSampleBtn);
    sampleLabel.setFont (juce::FontOptions (13.0f, juce::Font::bold)); sampleLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    addAndMakeVisible (sampleLabel);
    label ("ROOT", "ROOT_T");
    for (int nn = 0; nn < 128; ++nn) rootBox.addItem (juce::MidiMessage::getMidiNoteName (nn, true, true, 3), nn + 1);
    rootBox.setTooltip ("The note your sample was recorded on. PM82 finds it for you; change it if it's wrong.");
    rootBox.onChange = [this] { if (auto* prm = proc.apvts.getParameter ("sampleroot")) { const int v = rootBox.getSelectedId() - 1; if (v >= 0) prm->setValueNotifyingHost (prm->convertTo0to1 ((float) v)); } };
    addAndMakeVisible (rootBox);

    // ---- top
    presetName.setFont (juce::FontOptions (30.0f, juce::Font::bold)); presetName.setColour (juce::Label::textColourId, pm::yellow);
    presetInfo.setFont (juce::FontOptions (13.0f, juce::Font::bold)); presetInfo.setColour (juce::Label::textColourId, pm::grey);
    addAndMakeVisible (presetName); addAndMakeVisible (presetInfo);
    label ("SOURCE", "SOURCE_T");
    const char* src[3] = { "SYNTH", "SAMPLE", "LAYER" };
    const char* srcTip[3] = { "Play the synth sound.", "Play your own sample.", "Play the synth and your sample together." };
    for (int i = 0; i < 3; ++i) { sourceBtns[(size_t) i].setButtonText (src[i]); sourceBtns[(size_t) i].setTooltip (srcTip[i]); sourceBtns[(size_t) i].onClick = [this, i] { setChoice ("source", i); }; addAndMakeVisible (sourceBtns[(size_t) i]); }
    knob ("layermix", "LAYER MIX", "LAYER: synth (left) to sample (right).", -1);

    // ---- STAB
    label ("STAB CHORDS", "STAB_T");
    stabBtn.setClickingTogglesState (true);
    bAtt.add (new BA (proc.apvts, "stab", stabBtn));
    stabBtn.setTooltip ("On: the white keys C to B play the 7 chords of your key (I to VII). Black keys are silent.");
    addAndMakeVisible (stabBtn);
    combo ("key", "KEY", "The key of your track.", -1);
    minorBtn.onClick = [this] { setChoice ("scale", 0); }; majorBtn.onClick = [this] { setChoice ("scale", 1); };
    addAndMakeVisible (minorBtn); addAndMakeVisible (majorBtn);
    seventhBtn.setClickingTogglesState (true);
    bAtt.add (new BA (proc.apvts, "seventh", seventhBtn));
    seventhBtn.setTooltip ("Adds the 7th to every chord.");
    addAndMakeVisible (seventhBtn);
    addAndMakeVisible (chordPads);

    // ---- tabs
    synthTab.onClick = [this] { showTab (0); }; fxTab.onClick = [this] { showTab (1); };
    addAndMakeVisible (synthTab); addAndMakeVisible (fxTab);

    // SYNTH tab
    for (auto t : { "AMP", "FILTER", "UNISON", "FILTER ENVELOPE", "LFO", "MORE" }) { auto& l = label (t, juce::String ("S_") + t); tabOf[&l] = 0; }
    knob ("attack", "ATTACK", "How quickly the sound starts.", 0);
    knob ("decay", "DECAY", "How quickly it falls to the sustain level.", 0);
    knob ("sustain", "SUSTAIN", "The level while you hold the key.", 0);
    knob ("release", "RELEASE", "How long it rings after you let go.", 0);
    combo ("filtertype", "TYPE", "Low-pass, band-pass or high-pass.", 0);
    knob ("cutoff", "CUTOFF", "Filter cut-off.", 0);
    knob ("res", "RES", "Filter resonance.", 0);
    knob ("fenv", "ENV", "How much the filter envelope opens (+) or closes (-) the filter.", 0);
    knob ("keyfollow", "KEY", "Higher notes open the filter more.", 0);
    knob ("unison", "VOICES", "Unison voices: stacks detuned copies for a big, wide sound.", 0);
    knob ("detune", "DETUNE", "How far apart the unison voices are.", 0);
    knob ("fattack", "ATTACK", "Filter envelope attack.", 0);
    knob ("fdecay", "DECAY", "Filter envelope decay.", 0);
    knob ("fsustain", "SUSTAIN", "Filter envelope sustain.", 0);
    knob ("frelease", "RELEASE", "Filter envelope release.", 0);
    knob ("lforate", "RATE", "LFO speed.", 0);
    knob ("lfodepth", "DEPTH", "LFO amount.", 0);
    combo ("lfodest", "TARGET", "What the LFO moves.", 0);
    knob ("sub", "SUB", "A sine an octave below.", 0);
    knob ("drive", "DRIVE", "Drives the sound into the filter.", 0);
    knob ("glide", "GLIDE", "MONO: slides between notes.", 0);
    knob ("velbright", "VEL BRIGHT", "Harder notes = brighter. (Velocity always sets the level.)", 0);
    monoBtn.setClickingTogglesState (true);
    bAtt.add (new BA (proc.apvts, "mono", monoBtn));
    monoBtn.setTooltip ("One note at a time, with GLIDE. (STAB mode always plays chords.)");
    addAndMakeVisible (monoBtn); tabOf[&monoBtn] = 0;

    // FX tab
    for (auto t : { "DISTORTION", "FILTER ", "EQ", "COMP", "MOD", "DELAY", "WIDTH", "SPACE" }) { auto& l = label (t, juce::String ("F_") + t); tabOf[&l] = 1; }
    combo ("disttype", "TYPE", "Distortion type.", 1);
    knob ("dist", "DRIVE", "Distortion amount.", 1);
    knob ("fxhp", "HI-PASS", "High-pass filter. 20 Hz = off.", 1);
    knob ("fxlp", "LO-PASS", "Low-pass filter. 20 kHz = off.", 1);
    knob ("eqlow", "LOW", "Low shelf at 150 Hz.", 1);
    knob ("eqmid", "MID", "Bell at 1 kHz.", 1);
    knob ("eqhigh", "HIGH", "High shelf at 8 kHz.", 1);
    knob ("comp", "COMP", "Compressor amount (4:1, with make-up gain).", 1);
    knob ("chorus", "CHORUS", "Chorus.", 1);
    knob ("phaser", "PHASER", "Phaser.", 1);
    knob ("flanger", "FLANGER", "Flanger.", 1);
    combo ("delaytime", "TIME", "Delay time, in time with your track.", 1);
    knob ("delay", "MIX", "Ping-pong delay level.", 1);
    knob ("feedback", "FEEDBACK", "How many repeats.", 1);
    knob ("width", "WIDTH", "Stereo width. 0 = mono, 100 % = normal, 200 % = extra wide.", 1);
    knob ("space", "MIX", "Reverb level.", 1);
    knob ("spacesize", "SIZE", "Reverb size.", 1);

    // ---- macros
    label ("MACROS", "MACRO_T");
    for (int i = 1; i <= 4; ++i)
    {
        const juce::String id = "macro" + juce::String (i);
        knob (id.toRawUTF8(), "MACRO " + juce::String (i), "Turn me: I move the FX dial picked below.", -1);
        combo ((id + "dest").toRawUTF8(), "", "Which FX dial this macro turns.", -1);
    }
    knob ("level", "OUTPUT", "Output level. A safety limiter stops PM82 going over -1 dB.", -1);
    savePresetBtn.setTooltip ("Save your sound. It appears under USER in the list.");
    savePresetBtn.onClick = [this] { savePresetDialog(); };
    loadPresetBtn.setTooltip ("Open a .pm82 preset from anywhere (e.g. one a friend sent you). It's copied into your USER presets.");
    loadPresetBtn.onClick = [this]
    {
        auto dir = PM82AudioProcessor::userPresetFolder(); dir.createDirectory();
        chooser = std::make_unique<juce::FileChooser> ("Load a preset", dir, "*.pm82");
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles, [this] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (! f.existsAsFile()) return;
            auto dir = PM82AudioProcessor::userPresetFolder();
            if (f.getParentDirectory() != dir) { auto copy = dir.getChildFile (f.getFileName()); if (! copy.exists() && f.copyFileTo (copy)) f = copy; }
            if (proc.loadUserPreset (f)) { info.setText ("Loaded your preset: " + f.getFileNameWithoutExtension(), juce::dontSendNotification); refilter(); proc.audition (60); }
            else info.setText ("That file isn't a PM82 preset.", juce::dontSendNotification);
        });
    };
    addAndMakeVisible (savePresetBtn); addAndMakeVisible (loadPresetBtn);

    info.setFont (juce::FontOptions (12.0f)); info.setColour (juce::Label::textColourId, pm::grey);
    info.setJustificationType (juce::Justification::centredRight);
    info.setText ("Pick a sound, turn on STAB MODE and play the white keys for chords in your key.", juce::dontSendNotification);
    addAndMakeVisible (info);

    // ---- keyboard section
    addAndMakeVisible (keyboard);
    pitchWheel.setTooltip ("PITCH: drag up or down to bend 2 semitones. Springs back when you let go.");
    modWheel.setTooltip ("MOD: turns the LFO up (wobble, vibrato or tremolo, whatever LFO TARGET is). Double-click = 0.");
    addAndMakeVisible (pitchWheel); addAndMakeVisible (modWheel);
    label ("PITCH", "PITCH_T").setJustificationType (juce::Justification::centred); label ("MOD", "MOD_T").setJustificationType (juce::Justification::centred);
    label ("OCTAVE", "OCT_T").setJustificationType (juce::Justification::centred);
    octDown.onClick = [this] { setOctave (keyboard.getRangeStart() - 12); };
    octUp.onClick   = [this] { setOctave (keyboard.getRangeStart() + 12); };
    octDown.setTooltip ("Keyboard down an octave."); octUp.setTooltip ("Keyboard up an octave.");
    addAndMakeVisible (octDown); addAndMakeVisible (octUp);
    octLabel.setFont (juce::FontOptions (13.0f, juce::Font::bold)); octLabel.setColour (juce::Label::textColourId, juce::Colours::white);
    octLabel.setJustificationType (juce::Justification::centred);
    addAndMakeVisible (octLabel);
    setOctave (36);                                   // C1 to C6

    setCategory (-1);
    showTab (0);

    // everything lives on one panel, so the whole synth can be resized as one
    panelComp.painter = [this] (juce::Graphics& g) { paintPanel (g); };
    for (auto* c : juce::Array<juce::Component*> (getChildren())) { removeChildComponent (c); panelComp.addChildComponent (c); }
    addAndMakeVisible (panelComp);
    tooltips = std::make_unique<juce::TooltipWindow> (&panelComp, 700);
    panelComp.setBounds (0, 0, W, H);
    layout();
    setOctave (36);                                   // C1 to C6 (set again now the keyboard has its size)

    float scale = PM82AudioProcessor::loadUiScale();
    if (scale <= 0.0f)
    {   // first time: fit the screen
        scale = 1.0f;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay())
            scale = juce::jmin (1.0f, (float) (d->userBounds.getHeight() - 110) / (float) H, (float) (d->userBounds.getWidth() - 40) / (float) W);
    }
    scale = juce::jlimit (0.5f, 1.5f, scale);
    setResizable (true, true);
    setResizeLimits (W / 2, H / 2, W * 3 / 2, H * 3 / 2);
    if (auto* c = getConstrainer()) c->setFixedAspectRatio ((double) W / (double) H);
    setSize (juce::roundToInt (W * scale), juce::roundToInt (H * scale));
    startTimerHz (30);
    timerCallback();
}

void PM82AudioProcessorEditor::setOctave (int lowest)
{
    lowest = juce::jlimit (0, 60, lowest - lowest % 12);
    keyboard.setAvailableRange (lowest, lowest + 60);     // exactly 5 octaves on screen
    keyboard.setLowestVisibleKey (lowest);
    octLabel.setText (juce::MidiMessage::getMidiNoteName (lowest, true, true, 3) + " - " + juce::MidiMessage::getMidiNoteName (lowest + 60, true, true, 3), juce::dontSendNotification);
}

PM82AudioProcessorEditor::~PM82AudioProcessorEditor() { list.setModel (nullptr); setLookAndFeel (nullptr); }

void PM82AudioProcessorEditor::setChoice (const char* id, int index)
{
    if (auto* prm = proc.apvts.getParameter (id)) { prm->beginChangeGesture(); prm->setValueNotifyingHost (prm->convertTo0to1 ((float) index)); prm->endChangeGesture(); }
}

void PM82AudioProcessorEditor::setCategory (int c)
{
    category = c;
    for (int i = 0; i < 10; ++i) catBtns[(size_t) i].setToggleState (i - 1 == c, juce::dontSendNotification);
    refilter();
}

void PM82AudioProcessorEditor::refilter()
{
    const auto& all = pm::factoryPresets();
    const int g = genreBox.getSelectedId() - 2;
    const auto q = search.getText().trim().toLowerCase();
    visible.clear();
    if (category != userCategory)
        for (int i = 0; i < (int) all.size(); ++i)
        {
            const auto& p = all[(size_t) i];
            if (category >= 0 && p.category != category) continue;
            if (g >= 0 && p.genre != g) continue;
            if (favOnly.getToggleState() && ! proc.isFavourite (p.name)) continue;
            if (q.isNotEmpty() && ! p.name.toLowerCase().contains (q) && ! juce::String (pm::categoryName (p.category)).toLowerCase().contains (q)) continue;
            visible.push_back (i);
        }
    userFiles = PM82AudioProcessor::userPresetFiles();
    if (category == -1 || category == userCategory)
        for (int u = 0; u < userFiles.size(); ++u)
        {
            const auto n = userFiles[u].getFileNameWithoutExtension();
            if (g >= 0 && category != userCategory) continue;     // your presets have no genre
            if (favOnly.getToggleState() && ! proc.isFavourite (PM82AudioProcessor::favKey (n))) continue;
            if (q.isNotEmpty() && ! n.toLowerCase().contains (q) && ! juce::String ("user").contains (q)) continue;
            visible.push_back (-(u + 1));
        }
    list.updateContent();
    selectCurrentInList();
    list.repaint();
}

void PM82AudioProcessorEditor::savePresetDialog()
{
    auto dir = PM82AudioProcessor::userPresetFolder(); dir.createDirectory();
    const auto cur = proc.currentUserPreset();
    const auto start = cur.isNotEmpty() ? cur : "My " + pm::factoryPresets()[(size_t) proc.currentPreset()].name;
    chooser = std::make_unique<juce::FileChooser> ("Save your preset", dir.getChildFile (start + ".pm82"), "*.pm82");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting, [this] (const juce::FileChooser& fc)
    {
        if (fc.getResult() == juce::File()) return;
        const auto f = fc.getResult().withFileExtension ("pm82");
        if (proc.saveUserPreset (f)) { info.setText ("Saved: " + f.getFileNameWithoutExtension() + " (in USER)", juce::dontSendNotification); refilter(); }
        else info.setText ("Couldn't save there. Try your Documents folder.", juce::dontSendNotification);
    });
}

void PM82AudioProcessorEditor::selectCurrentInList()
{
    listUpdating = true;
    int want = proc.currentPreset();
    const auto cu = proc.currentUserPreset();
    if (cu.isNotEmpty()) { want = 0x7fffffff; for (int u = 0; u < userFiles.size(); ++u) if (userFiles[u].getFileNameWithoutExtension() == cu) want = -(u + 1); }
    const auto it = std::find (visible.begin(), visible.end(), want);
    if (it != visible.end()) { const int row = (int) (it - visible.begin()); list.selectRow (row, true, true); list.scrollToEnsureRowIsOnscreen (row); }
    else list.deselectAllRows();
    listUpdating = false;
}

void PM82AudioProcessorEditor::pickRandom()
{
    if (visible.empty()) return;
    int row = juce::Random::getSystemRandom().nextInt ((int) visible.size());
    if (visible.size() > 1 && list.getSelectedRow() == row) row = (row + 1) % (int) visible.size();
    list.selectRow (row);
    list.scrollToEnsureRowIsOnscreen (row);
}

void PM82AudioProcessorEditor::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool selected)
{
    if (! juce::isPositiveAndBelow (row, (int) visible.size())) return;
    const int v = visible[(size_t) row];
    const bool user = v < 0;
    const juce::String name = user ? userFiles[-v - 1].getFileNameWithoutExtension() : pm::factoryPresets()[(size_t) v].name;
    const juce::String tag = user ? "USER" : pm::categoryName (pm::factoryPresets()[(size_t) v].category);
    if (selected) { g.setColour (juce::Colour (0xff2a2a00)); g.fillRect (0, 0, w, h); g.setColour (pm::yellow); g.fillRect (0, 0, 3, h); }
    else if (row % 2) { g.setColour (juce::Colour (0xff0f0f0f)); g.fillRect (0, 0, w, h); }
    const bool fav = proc.isFavourite (user ? PM82AudioProcessor::favKey (name) : name);
    g.setColour (fav ? pm::yellow : juce::Colour (0xff4a4a4a)); g.setFont (juce::FontOptions (17.0f));
    g.drawText (juce::String (juce::CharPointer_UTF8 (fav ? "\xe2\x98\x85" : "\xe2\x98\x86")), 8, 0, 22, h, juce::Justification::centred);
    g.setColour (selected ? pm::yellow : juce::Colours::white); g.setFont (juce::FontOptions (15.0f, juce::Font::bold));
    g.drawText (name, 36, 0, w - 110, h, juce::Justification::centredLeft);
    g.setColour (user ? pm::yellow.withAlpha (0.75f) : pm::grey); g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText (tag, w - 70, 0, 62, h, juce::Justification::centredRight);
}

void PM82AudioProcessorEditor::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (! juce::isPositiveAndBelow (row, (int) visible.size())) return;
    const int v = visible[(size_t) row];
    if (e.x < 32)
    {
        proc.toggleFavourite (v < 0 ? PM82AudioProcessor::favKey (userFiles[-v - 1].getFileNameWithoutExtension()) : pm::factoryPresets()[(size_t) v].name);
        if (favOnly.getToggleState()) refilter(); else list.repaintRow (row);
        return;
    }
    proc.audition (60);
}

void PM82AudioProcessorEditor::selectedRowsChanged (int row)
{
    if (listUpdating || ! juce::isPositiveAndBelow (row, (int) visible.size())) return;
    const int v = visible[(size_t) row];
    if (v < 0)
    {
        const auto f = userFiles[-v - 1];
        if (f.getFileNameWithoutExtension() == proc.currentUserPreset()) return;
        if (proc.loadUserPreset (f)) proc.audition (60);
        else { info.setText ("Couldn't open " + f.getFileName() + ".", juce::dontSendNotification); refilter(); }
    }
    else if (v != proc.currentPreset() || proc.currentUserPreset().isNotEmpty()) { proc.loadPreset (v); proc.audition (60); }
}

void PM82AudioProcessorEditor::showTab (int t)
{
    tab = t;
    synthTab.setToggleState (t == 0, juce::dontSendNotification); fxTab.setToggleState (t == 1, juce::dontSendNotification);
    for (auto& [c, tb] : tabOf) if (tb >= 0) c->setVisible (tb == t);
}

void PM82AudioProcessorEditor::paint (juce::Graphics& g) { g.fillAll (pm::black); }

void PM82AudioProcessorEditor::resized()
{
    const float sc = (float) getWidth() / (float) W;
    panelComp.setTransform (juce::AffineTransform::scale (sc));
    if (isShowing()) PM82AudioProcessor::saveUiScale (sc);
}

void PM82AudioProcessorEditor::paintPanel (juce::Graphics& g)
{
    // ---- the case: brushed dark metal with end cheeks
    {
        juce::ColourGradient bg (juce::Colour (0xff1b1b1b), 0, 0, juce::Colour (0xff070707), 0, (float) H, false);
        g.setGradientFill (bg); g.fillAll();
        juce::Random rnd (82);
        for (int y = 0; y < H; y += 2) { g.setColour (juce::Colours::white.withAlpha (0.008f + 0.012f * rnd.nextFloat())); g.drawHorizontalLine (y, 0.0f, (float) W); }
        for (int side = 0; side < 2; ++side)
        {
            const float x0 = side == 0 ? 0.0f : (float) W - 12.0f;
            juce::ColourGradient ch (juce::Colour (0xff2a2a2a), x0, 0, juce::Colour (0xff050505), x0 + 12.0f, 0, false);
            g.setGradientFill (ch); g.fillRect (x0, 0.0f, 12.0f, (float) H);
            g.setColour (pm::yellow.withAlpha (0.55f)); g.fillRect (side == 0 ? 12.0f : (float) W - 14.0f, 0.0f, 2.0f, (float) H);
        }
    }
    auto screw = [&g] (float cx, float cy)
    {
        g.setColour (juce::Colour (0xff3a3a3a)); g.fillEllipse (cx - 4.5f, cy - 4.5f, 9.0f, 9.0f);
        g.setColour (juce::Colour (0xff111111)); g.drawEllipse (cx - 4.5f, cy - 4.5f, 9.0f, 9.0f, 1.0f);
        g.drawLine (cx - 3.0f, cy + 1.5f, cx + 3.0f, cy - 1.5f, 1.4f);
    };
    auto section = [&] (float x, float y, float w, float h, bool screws)
    {
        g.setColour (juce::Colours::black.withAlpha (0.55f)); g.fillRoundedRectangle (x + 1.0f, y + 2.0f, w, h, 8.0f);   // drop shadow
        juce::ColourGradient pg (juce::Colour (0xff171717), x, y, juce::Colour (0xff0e0e0e), x, y + h, false);
        g.setGradientFill (pg); g.fillRoundedRectangle (x, y, w, h, 8.0f);
        g.setColour (juce::Colours::white.withAlpha (0.07f)); g.drawHorizontalLine ((int) y + 1, x + 8.0f, x + w - 8.0f);      // top bevel
        g.setColour (juce::Colour (0xff262626)); g.drawRoundedRectangle (x + 0.5f, y + 0.5f, w - 1.0f, h - 1.0f, 8.0f, 1.0f);
        if (screws) { screw (x + 10, y + 10); screw (x + w - 10, y + 10); screw (x + 10, y + h - 10); screw (x + w - 10, y + h - 10); }
    };

    // ---- header
    const float logoH = 32.0f;
    const float logoW = logo.isValid() ? logoH * (float) logo.getWidth() / (float) logo.getHeight() : 0.0f;
    g.setOpacity (1.0f);
    if (logo.isValid()) g.drawImage (logo, juce::Rectangle<float> (26.0f, 18.0f, logoW, logoH), juce::RectanglePlacement::centred);
    const int x = 26 + (int) logoW + 16;
    g.setColour (juce::Colour (0xff3a3a3a)); g.fillRect (x, 15, 2, 38);
    g.setColour (juce::Colours::white); g.setFont (juce::FontOptions (38.0f, juce::Font::bold));
    g.drawText ("PM82", x + 14, 12, 120, 44, juce::Justification::centredLeft);
    g.setColour (pm::yellow); g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
    g.drawText ("AUTO SYNTH  |  STABS, BASSES, PIANOS & PADS  -  CHORDS IN YOUR KEY", x + 132, 18, 620, 16, juce::Justification::centredLeft);
    g.setColour (pm::grey); g.setFont (juce::FontOptions (11.0f));
    g.drawText ("Pianoman Productions  |  Est. 1991", x + 132, 36, 300, 14, juce::Justification::centredLeft);
    // voice LED
    const int nv = proc.activeVoices();
    g.setColour (nv > 0 ? pm::yellow : juce::Colour (0xff2a2a2a)); g.fillEllipse ((float) W - 112.0f, 21.0f, 8.0f, 8.0f);
    g.setColour (pm::grey); g.setFont (juce::FontOptions (11.0f, juce::Font::bold));
    g.drawText (juce::String (nv) + " VOICES", W - 100, 18, 74, 14, juce::Justification::centredRight);
    g.setColour (juce::Colour (0xff262626)); g.drawHorizontalLine (66, 26.0f, (float) W - 26.0f);

    // ---- sections
    section (26.0f, 76.0f, 376.0f, 790.0f, false);
    section (416.0f, 76.0f, (float) W - 442.0f, 84.0f, false);
    section (416.0f, 170.0f, (float) W - 442.0f, 170.0f, false);
    section (416.0f, 392.0f, (float) W - 442.0f, 318.0f, false);
    section (416.0f, 720.0f, (float) W - 442.0f, 146.0f, false);
    g.setColour (juce::Colour (0xff262626)); g.drawHorizontalLine (712, 40.0f, 388.0f);

    // ---- keybed
    const float ky = 878.0f, kh = (float) H - ky - 12.0f;
    section (26.0f, ky, (float) W - 52.0f, kh, true);
    g.setColour (juce::Colour (0xff050505)); g.fillRoundedRectangle (40.0f, ky + 16.0f, 210.0f, kh - 32.0f, 6.0f);     // wheel well
    g.setColour (pm::yellow); g.fillRect (262.0f, ky + 13.0f, (float) W - 300.0f, 3.0f);                               // accent strip above the keys
    g.setColour (juce::Colours::black); g.fillRect (262.0f, ky + 16.0f, (float) W - 300.0f, kh - 30.0f);
}

void PM82AudioProcessorEditor::layout()
{
    const int w = W;
    // browser
    place ("SOUNDS_T", 36, 84, 200);
    for (int i = 0; i < 10; ++i) catBtns[(size_t) i].setBounds (36 + (i % 5) * 71, 104 + (i / 5) * 36, 66, 30);
    genreBox.setBounds (36, 178, 352, 30);
    search.setBounds (36, 216, 300, 30); favOnly.setBounds (342, 216, 46, 30);
    list.setBounds (36, 254, 352, 404);
    randomBtn.setBounds (36, 666, 352, 38);
    place ("SAMPLE_T", 36, 722, 200);
    sampleLabel.setBounds (36, 740, 352, 22);
    loadSampleBtn.setBounds (36, 766, 200, 34); clearSampleBtn.setBounds (244, 766, 144, 34);
    place ("ROOT_T", 36, 812, 60); rootBox.setBounds (96, 808, 140, 28);

    // top
    presetName.setBounds (432, 84, 470, 40); presetInfo.setBounds (432, 124, 470, 20);
    place ("SOURCE_T", 912, 84, 120);
    for (int i = 0; i < 3; ++i) sourceBtns[(size_t) i].setBounds (912 + i * 86, 104, 80, 40);
    place ("k_layermix", w - 22 - 88, 80, 80); knobs["layermix"]->setBounds (w - 22 - 86, 96, 76, 60);

    // stab
    place ("STAB_T", 432, 178, 200);
    stabBtn.setBounds (432, 198, 150, 34);
    place ("c_key", 596, 182, 60); combos["key"]->setBounds (596, 198, 110, 34);
    minorBtn.setBounds (716, 198, 90, 34); majorBtn.setBounds (810, 198, 90, 34);
    seventhBtn.setBounds (910, 198, 80, 34);
    chordPads.setBounds (432, 242, w - 22 - 16 - 432, 88);

    // tabs
    synthTab.setBounds (416, 350, 160, 34); fxTab.setBounds (582, 350, 160, 34);
    auto knobRow = [this] (std::initializer_list<const char*> ids, int x0, int y, int kw)
    {
        int x = x0;
        for (auto* id : ids) { place (juce::String ("k_") + id, x, y, kw); knobs[id]->setBounds (x + 1, y + 16, kw - 2, 82); x += kw; }
        return x;
    };
    auto cb = [this] (const char* id, int x, int y, int cw) { place (juce::String ("c_") + id, x, y + 18, cw); combos[id]->setBounds (x, y + 36, cw, 28); };
    const int kw = 66, r1 = 420, r2 = 560;
    // SYNTH
    place ("S_AMP", 432, r1 - 18, 200);
    int x = knobRow ({ "attack", "decay", "sustain", "release" }, 426, r1, kw) + 14;
    place ("S_FILTER", x + 6, r1 - 18, 200); cb ("filtertype", x + 6, r1, 96); x += 106;
    x = knobRow ({ "cutoff", "res", "fenv", "keyfollow" }, x, r1, kw) + 14;
    place ("S_UNISON", x + 6, r1 - 18, 200); knobRow ({ "unison", "detune" }, x, r1, kw);
    place ("S_FILTER ENVELOPE", 432, r2 - 18, 200);
    x = knobRow ({ "fattack", "fdecay", "fsustain", "frelease" }, 426, r2, kw) + 14;
    place ("S_LFO", x + 6, r2 - 18, 200); x = knobRow ({ "lforate", "lfodepth" }, x, r2, kw); cb ("lfodest", x + 4, r2, 84); x += 96;
    place ("S_MORE", x + 6, r2 - 18, 200); x = knobRow ({ "sub", "drive", "glide", "velbright" }, x, r2, kw);
    monoBtn.setBounds (x + 4, r2 + 36, 56, 30);
    // FX
    place ("F_DISTORTION", 432, r1 - 18, 200); cb ("disttype", 432, r1, 110); x = knobRow ({ "dist" }, 548, r1, kw) + 14;
    place ("F_FILTER ", x + 6, r1 - 18, 200); x = knobRow ({ "fxhp", "fxlp" }, x, r1, kw) + 14;
    place ("F_EQ", x + 6, r1 - 18, 200); x = knobRow ({ "eqlow", "eqmid", "eqhigh" }, x, r1, kw) + 14;
    place ("F_COMP", x + 6, r1 - 18, 200); knobRow ({ "comp" }, x, r1, kw);
    place ("F_MOD", 432, r2 - 18, 200); x = knobRow ({ "chorus", "phaser", "flanger" }, 426, r2, kw) + 14;
    place ("F_DELAY", x + 6, r2 - 18, 200); cb ("delaytime", x + 6, r2, 90); x = knobRow ({ "delay", "feedback" }, x + 102, r2, kw) + 14;
    place ("F_WIDTH", x + 6, r2 - 18, 200); x = knobRow ({ "width" }, x, r2, kw) + 14;
    place ("F_SPACE", x + 6, r2 - 18, 200); knobRow ({ "space", "spacesize" }, x, r2, kw);

    // macros
    place ("MACRO_T", 432, 728, 200);
    for (int i = 1; i <= 4; ++i)
    {
        const juce::String id = "macro" + juce::String (i);
        const int mx = 432 + (i - 1) * 140;
        place ("k_" + id, mx, 746, 130); knobs[id]->setBounds (mx + 25, 760, 80, 64);
        combos[id + "dest"]->setBounds (mx, 828, 130, 28);
    }
    place ("k_level", 1004, 746, 80); knobs["level"]->setBounds (1006, 760, 76, 70);
    savePresetBtn.setBounds (1100, 750, w - 22 - 12 - 1100, 40); loadPresetBtn.setBounds (1100, 798, w - 22 - 12 - 1100, 40);
    info.setBounds (700, 38, w - 726, 16);

    // keybed
    const int ky = 878;
    pitchWheel.setBounds (52, ky + 26, 44, 116); place ("PITCH_T", 52, ky + 146, 44);
    modWheel.setBounds (104, ky + 26, 44, 116);  place ("MOD_T", 104, ky + 146, 44);
    place ("OCT_T", 160, ky + 28, 80);
    octDown.setBounds (160, ky + 50, 38, 32); octUp.setBounds (202, ky + 50, 38, 32);
    octLabel.setBounds (156, ky + 88, 88, 20);
    keyboard.setBounds (264, ky + 16, w - 304, H - ky - 12 - 30);
    keyboard.setKeyWidth ((float) keyboard.getWidth() / 36.0f);
}

void PM82AudioProcessorEditor::timerCallback()
{
    const int cur = proc.currentPreset();
    const auto cu = proc.currentUserPreset();
    if (cur != shownPreset || cu != shownUser)
    {
        shownPreset = cur; shownUser = cu;
        const auto& p = pm::factoryPresets()[(size_t) cur];
        if (cu.isNotEmpty())
        {
            presetName.setText (cu, juce::dontSendNotification);
            presetInfo.setText ("YOUR PRESET  |  made from " + p.name, juce::dontSendNotification);
        }
        else
        {
            presetName.setText (p.name, juce::dontSendNotification);
            presetInfo.setText (juce::String (pm::categoryName (p.category)) + "  |  " + pm::genreName (p.genre) + (p.stabFriendly ? "  |  GREAT IN STAB MODE" : ""), juce::dontSendNotification);
        }
        selectCurrentInList();
    }
    const int src = (int) proc.apvts.getRawParameterValue ("source")->load();
    for (int i = 0; i < 3; ++i) sourceBtns[(size_t) i].setToggleState (src == i, juce::dontSendNotification);
    knobs["layermix"]->setEnabled (src == 2);
    const bool major = proc.majorKey();
    minorBtn.setToggleState (! major, juce::dontSendNotification); majorBtn.setToggleState (major, juce::dontSendNotification);
    const auto sn = proc.sampleName();
    sampleLabel.setText (sn.isEmpty() ? "No sample loaded" : sn, juce::dontSendNotification);
    sampleLabel.setColour (juce::Label::textColourId, sn.isEmpty() ? pm::grey : juce::Colours::white);
    rootBox.setEnabled (sn.isNotEmpty()); clearSampleBtn.setEnabled (sn.isNotEmpty());
    const int root = (int) proc.apvts.getRawParameterValue ("sampleroot")->load();
    if (rootBox.getSelectedId() != root + 1) rootBox.setSelectedId (root + 1, juce::dontSendNotification);
    chordPads.repaint();
    panelComp.repaint (W - 160, 26, 140, 22);
}
