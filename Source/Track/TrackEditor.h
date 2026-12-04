#pragma once

#include "TrackProcessor.h"
#include "../Shared/UI.h"
#include "../Shared/ProEqPanel.h"
#include "../Shared/ScaledEditor.h"

struct TrackHelpZone : public juce::Component, public juce::SettableTooltipClient
{
    TrackHelpZone() { setInterceptsMouseClicks (true, false); }
};

class TrackView : public juce::Component,
                    private juce::Timer
{
public:
    explicit TrackView (TrackProcessor&);
    ~TrackView() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    void timerCallback() override;
    void drawDetection (juce::Graphics&, juce::Rectangle<int>);
    void drawCard (juce::Graphics&, int index);
    enum Page { PTone, PDyn, PSpace, PLevel, NumPages };
    void showPage (int);
    void addKnob (juce::Slider&, const char* paramId, const juce::String& title, const juce::String& tip, int role, int page);

    TrackProcessor& proc;
    mp::ui::StudioLook look;
    juce::TooltipWindow tooltipWindow { this, 450 };

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    TrackHelpZone linkZone, statusZone, detectZone, cardZones[5];

    juce::ComboBox instrumentBox, genreBox;
    juce::Slider amountSlider;
    juce::TextButton listenBtn, bypassBtn { "BYPASS" }, followBtn, helpBtn;
    juce::TextButton gainOn { "GAIN" }, eqOn { "EQ" }, compOn { "COMPRESSION" }, duckOn { "SPACE" };
    juce::TextButton rail[NumPages];
    juce::ComboBox vizBox, paletteBox;
    juce::Slider gainTrim, compThrOfs, compForce, duckAmt;
    mp::ui::DynViz compViz, spaceViz, levelViz;
    std::vector<juce::Component*> pageComps[NumPages];
    std::vector<std::pair<juce::Component*, juce::String>> titles;
    std::vector<std::unique_ptr<SA>> sliderAtt;
    int page = PTone;
    mp::ui::SpectrumView spectrum;
    std::unique_ptr<mp::ui::BandPanel> bandPanel;
    mp::ui::TipsBar tipsBar;
    std::unique_ptr<mp::ui::HelpOverlay> help;

    std::unique_ptr<SA> amountAtt;
    std::unique_ptr<CA> instAtt, genreAtt;
    std::vector<std::unique_ptr<BA>> buttonAtt;

    juce::Rectangle<int> statusArea, detectArea, linkArea, cards[5], railArea, topArea, ctrlArea;
    float outShort = -70, compGr = 0, duckGr = 0, vDuckGr = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TrackView)
};

using TrackEditor = mp::ui::ScaledEditor<TrackView, TrackProcessor>;
