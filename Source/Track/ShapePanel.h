#pragma once

#include "TrackProcessor.h"
#include "../Shared/UI.h"

// Overlay: attack/tone EQ, dynamic EQ, resonance suppressor and profiles
class ShapePanel : public juce::Component, private juce::Timer
{
public:
    explicit ShapePanel (TrackProcessor& p) : proc (p)
    {
        using namespace mp::ui;
        struct K { const char* id; const char* label; const char* tip; };
        static const K defs[kKnobs] = {
            { "aLow", "LOW", "Attack layer, low shelf (150 Hz)." }, { "aMid", "MID", "Attack layer, bell (1.8 kHz): the click of the hit." },
            { "aHigh", "HIGH", "Attack layer, high shelf (6 kHz): snap and air of the hit." },
            { "tLow", "LOW", "Tone layer, low shelf (150 Hz): reduce for a tighter kick, less boom." },
            { "tMid", "MID", "Tone layer, bell (1.8 kHz): reduce to calm the ring." },
            { "tHigh", "HIGH", "Tone layer, high shelf (6 kHz)." },
            { "dFreq1", "FREQ", "Dynamic band 1 frequency." }, { "dRange1", "RANGE", "Gain change reached 6 dB over the threshold (negative = cut)." },
            { "dThr1", "THRESH", "Level of the band above which it reacts." },
            { "dFreq2", "FREQ", "Dynamic band 2 frequency." }, { "dRange2", "RANGE", "Gain change reached 6 dB over the threshold (negative = cut)." },
            { "dThr2", "THRESH", "Level of the band above which it reacts." },
            { "dFreq3", "FREQ", "Dynamic band 3 frequency." }, { "dRange3", "RANGE", "Gain change reached 6 dB over the threshold (negative = cut)." },
            { "dThr3", "THRESH", "Level of the band above which it reacts." },
            { "resAmt", "AMOUNT", "Finds narrow resonances in the signal and cuts them only while they ring (up to -9 dB)." } };
        for (int i = 0; i < kKnobs; ++i)
        {
            auto& s = knobs[i];
            s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 78, 18);
            s.setColour (juce::Slider::rotarySliderFillColourId, i < 6 ? col::accent2 : (i < 15 ? col::accent : col::warn));
            s.setTooltip (defs[i].tip);
            labels[i] = defs[i].label;
            addAndMakeVisible (s);
            att.push_back (std::make_unique<SA> (proc.apvts, defs[i].id, s));
        }
        struct B { juce::TextButton* b; const char* text; const char* id; const char* tip; };
        B bs[] = {
            { &shapeOn, "SHAPE", "shapeOn", "Turns the whole Shape section on or off." },
            { &autoBtn, "AUTO", "shapeAuto", "Adds instrument-aware attack/tone settings (scaled by INTENSITY) on top of your knobs." },
            { &dynOn, "DYNAMIC EQ", "dynOn", "Turns the three dynamic bands on or off." } };
        for (auto& b : bs)
        {
            b.b->setButtonText (b.text); stylePower (*b.b); b.b->setTooltip (b.tip);
            addAndMakeVisible (*b.b);
            battAtt.push_back (std::make_unique<BA> (proc.apvts, b.id, *b.b));
        }
        closeBtn.setButtonText ("CLOSE"); closeBtn.onClick = [this] { setVisible (false); };
        saveBtn.setButtonText ("SAVE PROFILE"); loadBtn.setButtonText ("LOAD PROFILE");
        saveBtn.setTooltip ("Saves this track's settings and its measured spectrum (the EQ of another track can match it).");
        loadBtn.setTooltip ("Loads a profile: applies its settings and makes the EQ match its spectrum.");
        saveBtn.onClick = [this] { choose (true); };
        loadBtn.onClick = [this] { choose (false); };
        for (auto* b : { &closeBtn, &saveBtn, &loadBtn }) addAndMakeVisible (b);
        startTimerHz (10);
    }

    void paint (juce::Graphics& g) override
    {
        using namespace mp::ui;
        g.fillAll (juce::Colours::black.withAlpha (0.55f));
        const auto r = box().toFloat();
        g.setColour (col::panel); g.fillRoundedRectangle (r, 10.0f);
        g.setColour (col::border); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

        g.setColour (col::text); g.setFont (font (18.0f, true));
        g.drawText ("SHAPE", box().getX() + 24, box().getY() + 14, 120, 28, juce::Justification::centredLeft);

        auto title = [&] (const juce::String& t, juce::Rectangle<int> a)
        {
            g.setColour (col::accent); g.setFont (font (12.5f, true));
            g.drawText (t, a.getX(), a.getY() - 18, a.getWidth(), 16, juce::Justification::centredLeft);
        };
        title ("ATTACK  (the hit)", group[0]); title ("TONE  (the body)", group[1]);
        title ("DYNAMIC EQ  (moves only when the band is loud)", group[2]);
        title ("RESONANCE SUPPRESSOR", group[3]); title ("PROFILES", group[4]);
        for (auto& a : group) { g.setColour (col::border); g.drawRoundedRectangle (a.toFloat(), 6.0f, 1.0f); }

        g.setFont (font (10.0f, true)); g.setColour (col::textDim);
        for (int i = 0; i < kKnobs; ++i)
            g.drawText (labels[i], knobs[i].getX(), knobs[i].getY() - 12, knobs[i].getWidth(), 12, juce::Justification::centred);

        for (int i = 0; i < TrackProcessor::kDynBands; ++i)   // live gain change
        {
            g.setColour (col::textDim); g.setFont (font (10.5f));
            g.drawText ("BAND " + juce::String (i + 1) + "   " + juce::String (proc.dyn[i].grDb.load(), 1) + " dB",
                        knobs[6 + i * 3].getX(), group[2].getBottom() - 14, 200, 12, juce::Justification::centredLeft);
        }

        juce::String found;
        for (auto& rb : proc.res) if (rb.on.load()) found << juce::String (juce::roundToInt (rb.freq.load())) << " Hz ("
                                                           << juce::String (rb.grDb.load(), 1) << " dB)   ";
        g.setColour (col::text); g.setFont (font (11.5f));
        g.drawFittedText (found.isEmpty() ? "No resonance found" : "Found: " + found, group[3].withTrimmedLeft (110).reduced (8, 6), juce::Justification::centredLeft, 3);
        g.setColour (col::textDim);
        g.drawFittedText (proc.getMatch() ? "A profile spectrum is active: the EQ matches it." : "No profile spectrum: the EQ follows the instrument's ideal shape.",
                          group[4].withTrimmedLeft (270).reduced (8, 6), juce::Justification::centredLeft, 3);
    }

    void resized() override
    {
        const auto b = box();
        closeBtn.setBounds (b.getRight() - 104, b.getY() + 14, 84, 28);
        shapeOn.setBounds (b.getX() + 120, b.getY() + 16, 70, 24);
        autoBtn.setBounds (b.getX() + 196, b.getY() + 16, 70, 24);

        const int kw = 94, kh = 98;
        auto rowTop = b.getY() + 76;
        group[0] = { b.getX() + 20, rowTop, 3 * kw + 16, kh + 22 };
        group[1] = { group[0].getRight() + 14, rowTop, 3 * kw + 16, kh + 22 };
        for (int i = 0; i < 6; ++i) knobs[i].setBounds (group[i / 3].getX() + 8 + (i % 3) * kw, rowTop + 16, kw, kh);

        auto dynTop = group[0].getBottom() + 34;
        group[2] = { b.getX() + 20, dynTop, b.getWidth() - 40, kh + 38 };
        dynOn.setBounds (b.getRight() - 150, dynTop - 24, 130, 20);
        for (int i = 0; i < 9; ++i) knobs[6 + i].setBounds (group[2].getX() + 12 + (i / 3) * 280 + (i % 3) * kw, dynTop + 16, kw, kh);

        auto lastTop = group[2].getBottom() + 34;
        group[3] = { b.getX() + 20, lastTop, (b.getWidth() - 54) / 2, 90 };
        group[4] = { group[3].getRight() + 14, lastTop, group[3].getWidth(), 90 };
        knobs[15].setBounds (group[3].getX() + 8, lastTop + 4, kw, 84);
        saveBtn.setBounds (group[4].getX() + 12, lastTop + 14, 120, 28);
        loadBtn.setBounds (group[4].getX() + 12 + 128, lastTop + 14, 120, 28);
    }

    void mouseDown (const juce::MouseEvent& e) override { if (! box().contains (e.getPosition())) setVisible (false); }

private:
    static constexpr int kKnobs = 16;
    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;

    juce::Rectangle<int> box() const { return getLocalBounds().reduced (40, 24); }
    void timerCallback() override { if (isVisible()) repaint(); }

    void choose (bool save)
    {
        auto dir = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory);
        chooser = std::make_unique<juce::FileChooser> (save ? "Save profile" : "Load profile", dir, "*.mpprofile");
        const int flags = save ? juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::warnAboutOverwriting
                               : juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles;
        chooser->launchAsync (flags, [this, save] (const juce::FileChooser& fc)
        {
            auto f = fc.getResult();
            if (f == juce::File()) return;
            if (save) proc.saveProfile (f.withFileExtension ("mpprofile"));
            else      proc.loadProfile (f);
        });
    }

    TrackProcessor& proc;
    juce::Slider knobs[kKnobs];
    juce::String labels[kKnobs];
    juce::TextButton shapeOn, autoBtn, dynOn, closeBtn, saveBtn, loadBtn;
    juce::Rectangle<int> group[5];
    std::vector<std::unique_ptr<SA>> att;
    std::vector<std::unique_ptr<BA>> battAtt;
    std::unique_ptr<juce::FileChooser> chooser;
};
