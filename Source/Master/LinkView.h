#pragma once

#include "../Shared/UI.h"
#include "../Shared/SharedBus.h"
#include <array>

// Overlay: the EQ of every linked MixPilot Track on one graph
class LinkView : public juce::Component, private juce::Timer
{
public:
    LinkView()
    {
        closeBtn.setButtonText ("CLOSE"); closeBtn.onClick = [this] { setVisible (false); };
        addAndMakeVisible (closeBtn);
        startTimerHz (10);
    }

    void paint (juce::Graphics& g) override
    {
        using namespace mp::ui;
        g.fillAll (juce::Colours::black.withAlpha (0.55f));
        const auto r = box();
        g.setColour (col::panel); g.fillRoundedRectangle (r.toFloat(), 10.0f);
        g.setColour (col::border); g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 10.0f, 1.0f);
        g.setColour (col::text); g.setFont (font (18.0f, true));
        g.drawText ("LINK VIEW  -  EQ of every track", r.getX() + 24, r.getY() + 14, 500, 28, juce::Justification::centredLeft);

        const auto gr = graph().toFloat();
        g.setColour (col::bg); g.fillRoundedRectangle (gr, 6.0f);
        auto xFor = [&] (float f) { return gr.getX() + gr.getWidth() * std::log10 (f / 20.0f) / 3.0f; };
        g.setFont (font (10.0f));
        for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
        {
            g.setColour (col::border.withAlpha (0.6f)); g.drawVerticalLine ((int) xFor (f), gr.getY(), gr.getBottom());
            g.setColour (col::textDim);
            g.drawText (f >= 1000 ? juce::String (f / 1000, 0) + "k" : juce::String ((int) f), (int) xFor (f) - 20, (int) gr.getBottom() - 14, 40, 12, juce::Justification::centred);
        }
        for (int db = -9; db <= 9; db += 3)
        {
            const float y = gr.getCentreY() - db / 9.0f * gr.getHeight() * 0.45f;
            g.setColour (db == 0 ? col::textDim : col::border.withAlpha (0.4f)); g.drawHorizontalLine ((int) y, gr.getX(), gr.getRight());
            g.setColour (col::textDim); g.drawText ((db > 0 ? "+" : "") + juce::String (db), (int) gr.getX() + 3, (int) y - 12, 30, 12, juce::Justification::left);
        }

        int row = 0;
        auto list = legend();
        for (auto& s : rows)
        {
            const auto c = colourFor (row++);
            juce::Path p;
            for (int k = 0; k < mp::kBands; ++k)
            {
                const float x = xFor (mp::kBandFreqs[(size_t) k]);
                const float y = gr.getCentreY() - juce::jlimit (-9.0f, 9.0f, s.eq[(size_t) k]) / 9.0f * gr.getHeight() * 0.45f;
                if (k == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            g.setColour (c.withAlpha (s.bypassed ? 0.25f : 0.95f)); g.strokePath (p, juce::PathStrokeType (2.0f));

            auto line = list.removeFromTop (22);
            g.setColour (c); g.fillRoundedRectangle (line.toFloat().withWidth (10).reduced (0, 5), 2.0f);
            g.setColour (col::text); g.setFont (font (12.0f, true));
            g.drawText (s.name, line.withTrimmedLeft (16).removeFromLeft (150), juce::Justification::centredLeft);
            g.setColour (col::textDim); g.setFont (font (11.0f));
            g.drawText (juce::String (s.peakDb >= 0 ? "+" : "") + juce::String (s.peakDb, 1) + " dB", line.withTrimmedLeft (166), juce::Justification::centredLeft);
        }
        if (rows.empty())
        {
            g.setColour (col::textDim); g.setFont (font (13.0f));
            g.drawText ("No MixPilot Track linked yet.", gr, juce::Justification::centred);
        }
    }

    void resized() override { closeBtn.setBounds (box().getRight() - 104, box().getY() + 14, 84, 28); }
    void mouseDown (const juce::MouseEvent& e) override { if (! box().contains (e.getPosition())) setVisible (false); }

private:
    struct Row { juce::String name; std::array<float, mp::kBands> eq {}; float peakDb = 0; bool bypassed = false; };

    juce::Rectangle<int> box() const { return getLocalBounds().reduced (50, 30); }
    juce::Rectangle<int> graph() const { return box().reduced (24, 0).withTrimmedTop (56).withTrimmedBottom (20).withTrimmedRight (250); }
    juce::Rectangle<int> legend() const { return box().withTrimmedTop (56).withTrimmedLeft (box().getWidth() - 240).reduced (0, 4).withTrimmedRight (14); }
    static juce::Colour colourFor (int i) { return juce::Colour::fromHSV (std::fmod (0.55f + 0.137f * (float) i, 1.0f), 0.65f, 0.95f, 1.0f); }

    void timerCallback() override
    {
        if (! isVisible()) return;
        rows.clear();
        for (auto& s : mp::bus().slots)
        {
            if (s.owner.load() == 0 || ! mp::isAlive (s.heartbeat.load())) continue;
            Row r; char nm[32]; s.getName (nm); r.name = juce::String::fromUTF8 (nm);
            for (int k = 0; k < mp::kBands; ++k)
            {
                r.eq[(size_t) k] = s.eq[k].load();
                if (std::abs (r.eq[(size_t) k]) > std::abs (r.peakDb)) r.peakDb = r.eq[(size_t) k];
            }
            r.bypassed = s.bypassed.load() != 0;
            rows.push_back (r);
        }
        repaint();
    }

    std::vector<Row> rows;
    juce::TextButton closeBtn;
};
