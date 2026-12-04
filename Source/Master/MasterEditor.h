#pragma once

#include "MasterProcessor.h"
#include "../Shared/UI.h"
#include "../Shared/ProEqPanel.h"
#include "../Shared/ScaledEditor.h"

// Zone passive qui affiche une bulle d'aide au survol
struct HelpZone : public juce::Component, public juce::SettableTooltipClient
{
    HelpZone() { setInterceptsMouseClicks (true, false); }
};

// Forme d'onde de la référence (clic = se placer)
class RefWaveform : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit RefWaveform (MasterProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { seek (e); }
    void mouseDrag (const juce::MouseEvent& e) override { seek (e); }
    bool dragHover = false;
private:
    void seek (const juce::MouseEvent& e) { proc.seekReference ((double) e.x / juce::jmax (1, getWidth())); }
    MasterProcessor& proc;
};

// "New track detected" window: tracks added since the last Assistant run
class NewTracksPopup : public juce::Component
{
public:
    NewTracksPopup();
    void setTracks (const std::vector<MasterProcessor::TrackInfo>& t) { tracks = t; repaint(); }
    void paint (juce::Graphics&) override;
    void resized() override;
    juce::TextButton laterBtn { "LATER" }, redoBtn { "REDO MIX" };
private:
    juce::Rectangle<int> card() const;
    std::vector<MasterProcessor::TrackInfo> tracks;
};

class MasterView : public juce::Component,
                     public juce::FileDragAndDropTarget,
                     private juce::Timer
{
public:
    explicit MasterView (MasterProcessor&);
    ~MasterView() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    bool isInterestedInFileDrag (const juce::StringArray&) override;
    void filesDropped (const juce::StringArray&, int, int) override;
    void fileDragEnter (const juce::StringArray&, int, int) override { waveform.dragHover = true; repaint(); }
    void fileDragExit (const juce::StringArray&) override              { waveform.dragHover = false; repaint(); }

private:
    enum Page { PEq, PDyn, PImg, PChar, PMax, PRef, NumPages };
    void timerCallback() override;
    void addKnob (juce::Slider&, const char* paramId, const juce::String& title, const juce::String& tip, int role, int page);
    void addToggle (juce::TextButton&, const char* paramId, const juce::String& tip, int role, int page);
    void addChoice (juce::ComboBox&, const char* paramId, const juce::String& title, const juce::String& tip, int page);
    void showPage (int);
    void selectBand (int);
    void applyPreset (int);
    void setPalette (int);
    void drawLoudnessPanel (juce::Graphics&, juce::Rectangle<int>);
    void drawTrackPanel (juce::Graphics&, juce::Rectangle<int>);
    void drawReferencePanel (juce::Graphics&, juce::Rectangle<int>);
    void drawCorrectionPanel (juce::Graphics&, juce::Rectangle<int>);
    void chooseReferenceFile();

    MasterProcessor& proc;
    mp::ui::StudioLook look;
    juce::TooltipWindow tooltipWindow { this, 450 };

    using SA = juce::AudioProcessorValueTreeState::SliderAttachment;
    using BA = juce::AudioProcessorValueTreeState::ButtonAttachment;
    using CA = juce::AudioProcessorValueTreeState::ComboBoxAttachment;

    HelpZone statusZone, loudZone, tracksZone, refInfoZone, corrZone;

    juce::ComboBox genreBox, outputBox, targetBox, presetBox, vizBox, paletteBox;
    juce::Slider amountSlider, shareSlider;
    juce::TextButton assistantBtn { "ASSISTANT" }, compareBtn { "A/B" }, bypassBtn { "BYPASS" }, resetLufsBtn { "RESET" }, helpBtn;
    juce::TextButton rail[NumPages];
    juce::TextButton eqOn { "EQ ON" }, dynOn { "DYNAMICS ON" }, imageOn { "STEREO ON" }, maxOn { "LIMITER ON" };
    juce::TextButton loadRefBtn, clearRefBtn { "X" }, listenRefBtn, matchRefBtn, refLevelBtn;

    juce::Slider eqSliders[mp::kBands + 1];
    juce::Slider glue, warmth, width, monoBass, push, clipKnob, ceiling, release;
    // fine controls
    juce::Slider xover[3], dynMix, bandThr[4], bandForce[4], bandAtt[4], bandRel[4], widthBand[3], satBand[3];
    juce::TextButton bandBtn[4], noiseShape { "NOISE SHAPING" };
    juce::ComboBox glueMode, satType, osQuality, limMode, ditherBox;
    mp::ui::DynViz dynViz, imgViz, charViz, maxViz;

    mp::ui::SpectrumView spectrum;
    std::unique_ptr<mp::ui::BandPanel> bandPanel;
    RefWaveform waveform { proc };
    mp::ui::TipsBar tipsBar;
    std::unique_ptr<mp::ui::HelpOverlay> help;
    std::unique_ptr<mp::ui::ReviewOverlay> review;
    juce::TextButton reviewBtn, redoMixBtn { "REDO MIX" };
    NewTracksPopup newTracksPopup;
    std::vector<uint64_t> dismissedTracks;
    std::vector<MasterProcessor::TrackInfo> newTracks;
    int reviewTick = 0, page = PEq, band = 0;
    std::unique_ptr<juce::FileChooser> chooser;

    std::vector<std::unique_ptr<SA>> sliderAtt;
    std::vector<std::unique_ptr<BA>> buttonAtt;
    std::vector<std::unique_ptr<CA>> comboAtt;
    std::vector<juce::Component*> pageComps[NumPages];
    std::vector<std::pair<juce::Component*, juce::String>> titles;   // label above each control

    juce::Rectangle<int> statusArea, tipsArea, loudArea, tracksArea, railArea, topArea, ctrlArea, refArea, corrArea;
    float shortTerm = -70, integrated = -70, truePeakDb = -100, glueGr = 0, limGr = 0;
    float tpHold = -100;
    std::vector<MasterProcessor::TrackInfo> tracks;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MasterView)
};

using MasterEditor = mp::ui::ScaledEditor<MasterView, MasterProcessor>;
