#pragma once

// =============================================================================
//  MixPilot — interface commune (thème sombre "studio")
// =============================================================================

#include <juce_gui_basics/juce_gui_basics.h>
#include <functional>
#include "Profiles.h"
#include "Review.h"

namespace mp::ui
{
    // Couleurs courantes (modifiées par applyPalette)
    namespace col
    {
        inline juce::Colour bg { 0xff080a14 }, panel { 0xff0d1124 }, panelHi { 0xff141a33 }, border { 0xff232a4a };
        inline juce::Colour text { 0xffdfe6f5 }, textDim { 0xff7d88b5 };
        inline juce::Colour accent { 0xff00e5ff }, accent2 { 0xff39ff88 };
        inline juce::Colour warn { 0xffffb020 }, good { 0xff39ff88 }, bad { 0xffff3d6e };
        inline juce::Colour purple { 0xff7c5cff };   // correction demandée par le Master / référence
        inline juce::Colour band[4] { juce::Colour (0xff00e5ff), juce::Colour (0xff7c5cff), juce::Colour (0xffff3df2), juce::Colour (0xffffb020) };
    }

    // -------------------------------------------------------------------------
    //  Palettes néon (fond sombre) et réglages d'affichage partagés Master/Track
    // -------------------------------------------------------------------------
    struct Palette { const char* name; juce::uint32 bg, panel, panelHi, border, accent, accent2, purple, band[4]; };
    inline const Palette& palette (int i)
    {
        static const Palette p[] = {
            { "Néon Cyber", 0xff080a14, 0xff0d1124, 0xff141a33, 0xff232a4a, 0xff00e5ff, 0xff39ff88, 0xff7c5cff, { 0xff00e5ff, 0xff7c5cff, 0xffff3df2, 0xffffb020 } },
            { "Synthwave",  0xff12061e, 0xff1a0a2a, 0xff24103a, 0xff3a1d55, 0xffff5ea0, 0xff3cc8ff, 0xffb450ff, { 0xffff5ea0, 0xffff8c3c, 0xffb450ff, 0xff3cc8ff } },
            { "Acide",      0xff060c06, 0xff0b140b, 0xff122012, 0xff1f361f, 0xffaaff00, 0xff00ff8c, 0xff00c8ff, { 0xffaaff00, 0xff00ff8c, 0xffe6ff3c, 0xff00c8ff } },
            { "Glace",      0xff050a14, 0xff0a1222, 0xff101c33, 0xff1d2e4d, 0xffa0e6ff, 0xff5aa0ff, 0xff7878ff, { 0xffa0e6ff, 0xff5aa0ff, 0xffdcf0ff, 0xff7878ff } },
            { "Lave",       0xff100604, 0xff1a0b07, 0xff26110b, 0xff422016, 0xffff3c1e, 0xffffd23c, 0xffff5a78, { 0xffff3c1e, 0xffff8c00, 0xffffd23c, 0xffff5a78 } } };
        return p[juce::jlimit (0, 4, i)];
    }
    constexpr int numPalettes = 5;

    inline void applyPalette (int i)
    {
        const auto& p = palette (i);
        col::bg = juce::Colour (p.bg); col::panel = juce::Colour (p.panel); col::panelHi = juce::Colour (p.panelHi); col::border = juce::Colour (p.border);
        col::accent = juce::Colour (p.accent); col::accent2 = juce::Colour (p.accent2); col::purple = juce::Colour (p.purple);
        for (int k = 0; k < 4; ++k) col::band[k] = juce::Colour (p.band[k]);
    }

    // Couleur par rôle : suit la palette en cours (0 accent, 1-4 bandes, 5 alerte, 6 rouge, 7 violet, 8 vert)
    inline juce::Colour roleColour (int r)
    {
        switch (r)
        {
            case 1: case 2: case 3: case 4: return col::band[r - 1];
            case 5: return col::warn;  case 6: return col::bad;
            case 7: return col::purple; case 8: return col::accent2;
            default: return col::accent;
        }
    }
    inline void setRole (juce::Component& c, int role) { c.getProperties().set ("role", role); }
    inline juce::Colour colourOf (const juce::Component& c, juce::Colour fallback)
    {
        const auto& v = c.getProperties()["role"];
        return v.isVoid() ? fallback : roleColour ((int) v);
    }

    // Préférences d'affichage (palette, visualisation) : un fichier commun aux deux plugins
    inline juce::PropertiesFile& uiSettings()
    {
        static juce::PropertiesFile f ([] { juce::PropertiesFile::Options o; o.applicationName = "MixPilot"; o.filenameSuffix = "settings";
                                            o.folderName = "MixPilot"; o.osxLibrarySubFolder = "Application Support";
                                            o.millisecondsBeforeSaving = 0; return o; }());   // 0 = écrit tout de suite
        return f;
    }

    inline juce::Font font (float h, bool bold = false)
    {
        return juce::Font (juce::FontOptions (h, bold ? juce::Font::bold : juce::Font::plain));
    }

    // -------------------------------------------------------------------------
    class StudioLook : public juce::LookAndFeel_V4
    {
    public:
        StudioLook() { refresh(); }

        void refresh()
        {
            setColour (juce::ComboBox::backgroundColourId, col::panelHi);
            setColour (juce::ComboBox::outlineColourId,    col::border);
            setColour (juce::ComboBox::textColourId,       col::text);
            setColour (juce::ComboBox::arrowColourId,      col::textDim);
            setColour (juce::PopupMenu::backgroundColourId, col::panel);
            setColour (juce::PopupMenu::textColourId,       col::text);
            setColour (juce::PopupMenu::highlightedBackgroundColourId, col::accent.withAlpha (0.25f));
            setColour (juce::PopupMenu::highlightedTextColourId,       col::text);
            setColour (juce::TextButton::buttonColourId,   col::panelHi);
            setColour (juce::TextButton::buttonOnColourId, col::accent);
            setColour (juce::TextButton::textColourOffId,  col::text);
            setColour (juce::TextButton::textColourOnId,   juce::Colours::white);
            setColour (juce::Slider::textBoxTextColourId,  col::text);
            setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
            setColour (juce::Label::textColourId, col::text);
        }

        void drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                               float start, float end, juce::Slider& s) override
        {
            auto b = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (4.0f);
            const float r = juce::jmin (b.getWidth(), b.getHeight()) * 0.5f;
            const auto c  = b.getCentre();
            const float a = start + pos * (end - start);
            const auto accent = colourOf (s, s.findColour (juce::Slider::rotarySliderFillColourId));

            juce::Path track; track.addCentredArc (c.x, c.y, r - 3, r - 3, 0, start, end, true);
            g.setColour (col::border);
            g.strokePath (track, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

            // arc bipolaire si la plage est centrée sur 0
            const bool bipolar = s.getMinimum() < 0 && s.getMaximum() > 0;
            const float from = bipolar ? start + (float) ((0 - s.getMinimum()) / (s.getMaximum() - s.getMinimum())) * (end - start) : start;
            if (std::abs (a - from) > 0.01f)
            {
                juce::Path v; v.addCentredArc (c.x, c.y, r - 3, r - 3, 0, juce::jmin (from, a), juce::jmax (from, a), true);
                g.setColour (accent.withAlpha (0.25f));   // halo néon
                g.strokePath (v, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
                g.setColour (accent);
                g.strokePath (v, juce::PathStrokeType (3.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
            }

            const float kr = r - 9;
            g.setGradientFill (juce::ColourGradient (col::panelHi.brighter (0.15f), c.x, c.y - kr, col::bg, c.x, c.y + kr, false));
            g.fillEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2);
            g.setColour (col::border.brighter (0.2f));
            g.drawEllipse (c.x - kr, c.y - kr, kr * 2, kr * 2, 1.0f);

            juce::Path p;
            p.startNewSubPath (c.getPointOnCircumference (kr * 0.35f, a));
            p.lineTo (c.getPointOnCircumference (kr * 0.85f, a));
            g.setColour (col::text);
            g.strokePath (p, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        }

        void drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float,
                               juce::Slider::SliderStyle style, juce::Slider& s) override
        {
            if (style != juce::Slider::LinearVertical) { LookAndFeel_V4::drawLinearSlider (g, x, y, w, h, pos, 0, 0, style, s); return; }
            const float cx = (float) x + (float) w * 0.5f;
            const float zeroY = (float) y + (float) h * (float) (s.getMaximum() / (s.getMaximum() - s.getMinimum()));
            g.setColour (col::border);
            g.fillRoundedRectangle (cx - 1.5f, (float) y, 3.0f, (float) h, 1.5f);
            g.setColour (col::textDim.withAlpha (0.4f));
            g.drawHorizontalLine ((int) zeroY, cx - 6, cx + 6);
            const auto accent = colourOf (s, s.findColour (juce::Slider::trackColourId));
            g.setColour (accent);
            g.fillRect (juce::Rectangle<float> (cx - 1.5f, juce::jmin (pos, zeroY), 3.0f, std::abs (pos - zeroY)));
            g.setColour (col::text);
            g.fillRoundedRectangle (cx - 7, pos - 3, 14, 6, 2);
        }

        void drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down) override
        {
            auto r = b.getLocalBounds().toFloat().reduced (0.5f);
            const bool on = b.getToggleState();
            if (b.getProperties()["rail"])   // entrée du rail de modules : pastille + contour néon si sélectionnée
            {
                const auto c = colourOf (b, col::accent);
                if (on || over) { g.setColour (on ? col::panelHi : col::panel); g.fillRoundedRectangle (r, 8.0f); }
                if (on) { g.setColour (c.withAlpha (0.25f)); g.drawRoundedRectangle (r.reduced (1.0f), 8.0f, 4.0f); g.setColour (c); g.drawRoundedRectangle (r.reduced (1.0f), 8.0f, 1.2f); }
                const bool active = (bool) b.getProperties().getWithDefault ("active", true);
                g.setColour (active ? c : col::border);
                g.fillEllipse (r.getX() + 12, r.getCentreY() - 4, 8, 8);
                return;
            }
            const auto accent = colourOf (b, b.findColour (juce::TextButton::buttonOnColourId));
            auto fill = on ? accent.withAlpha (0.22f) : b.findColour (juce::TextButton::buttonColourId);
            if (over) fill = fill.brighter (0.08f);
            if (down) fill = fill.darker (0.1f);
            g.setColour (fill);
            g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
            if (on) { g.setColour (accent.withAlpha (0.3f)); g.drawRoundedRectangle (r.reduced (1.0f), r.getHeight() * 0.5f, 3.0f); }
            g.setColour (on ? accent : col::border.brighter (0.2f));
            g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        }

        void drawButtonText (juce::Graphics& g, juce::TextButton& b, bool, bool) override
        {
            const bool on = b.getToggleState();
            g.setFont (getTextButtonFont (b, b.getHeight()));
            if (b.getProperties()["rail"])
            {
                g.setColour (on ? col::text : col::textDim);
                g.drawText (b.getButtonText(), b.getLocalBounds().withTrimmedLeft (30), juce::Justification::centredLeft);
                return;
            }
            g.setColour (on ? colourOf (b, col::accent).brighter (0.4f) : col::text.withAlpha (b.isEnabled() ? 1.0f : 0.4f));
            g.drawText (b.getButtonText(), b.getLocalBounds(), juce::Justification::centred);
        }

        // Bulles d'aide ------------------------------------------------------
        static juce::TextLayout tooltipLayout (const juce::String& text)
        {
            juce::AttributedString a;
            a.setJustification (juce::Justification::topLeft);
            a.append (text, font (12.5f), col::text);
            a.setLineSpacing (2.0f);
            juce::TextLayout tl; tl.createLayout (a, 300.0f);
            return tl;
        }

        juce::Rectangle<int> getTooltipBounds (const juce::String& text, juce::Point<int> pos, juce::Rectangle<int> parent) override
        {
            const auto tl = tooltipLayout (text);
            const int w = (int) std::ceil (tl.getWidth()) + 24, h = (int) std::ceil (tl.getHeight()) + 18;
            return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 14,
                                         pos.y > parent.getCentreY() ? pos.y - (h + 8)  : pos.y + 18, w, h).constrainedWithin (parent);
        }

        void drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h) override
        {
            const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h);
            g.setColour (col::panelHi.withAlpha (0.96f)); g.fillRoundedRectangle (r, 6.0f);
            g.setColour (col::accent.withAlpha (0.6f)); g.drawRoundedRectangle (r.reduced (0.5f), 6.0f, 1.0f);
            tooltipLayout (text).draw (g, r.reduced (12.0f, 9.0f));
        }

        juce::Font getTextButtonFont (juce::TextButton&, int h) override { return font (juce::jmin (13.0f, (float) h * 0.5f), true); }
        juce::Font getComboBoxFont (juce::ComboBox&) override             { return font (13.0f); }
        juce::Font getPopupMenuFont() override                            { return font (13.0f); }
        juce::Font getLabelFont (juce::Label&) override                   { return font (12.0f); }
    };

    // -------------------------------------------------------------------------
    //  Petit bouton on/off de module
    // -------------------------------------------------------------------------
    inline void stylePower (juce::TextButton& b)
    {
        b.setClickingTogglesState (true);
        b.setColour (juce::TextButton::buttonOnColourId, col::accent.withAlpha (0.85f));
    }

    // -------------------------------------------------------------------------
    //  Analyseur de spectre (log 20 Hz – 20 kHz) + courbes
    // -------------------------------------------------------------------------
    class SpectrumView : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        std::vector<float> specIn, specOut;     // dB par bin FFT
        double sampleRate = 48000.0;
        int fftSize = 2048;
        std::function<float (float)> eqCurve;   // dB de correction
        bool showTarget = false;
        Bands target {};                         // forme cible (dB relatifs)
        Bands measured {};                       // spectre appris (dB)
        bool showMeasured = false;
        Bands refBands {};                       // spectre de la référence
        bool showRef = false;
        juce::String caption;

        float xForFreq (float f) const
        {
            const auto b = getLocalBounds().toFloat();
            return b.getX() + b.getWidth() * (std::log10 (f / 20.0f) / 3.0f);
        }
        float freqForX (float x) const { return 20.0f * std::pow (1000.0f, x / (float) juce::jmax (1, getWidth())); }

        void paint (juce::Graphics& g) override
        {
            const auto b = getLocalBounds().toFloat();
            g.setColour (col::panel);
            g.fillRoundedRectangle (b, 6.0f);

            // Grille
            g.setFont (font (10.0f));
            for (float f : { 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f })
            {
                const float x = xForFreq (f);
                g.setColour (col::border.withAlpha (0.6f));
                g.drawVerticalLine ((int) x, b.getY() + 4, b.getBottom() - 14);
                g.setColour (col::textDim);
                g.drawText (f >= 1000 ? juce::String (f / 1000.0f, 0) + "k" : juce::String ((int) f),
                            juce::Rectangle<float> (x - 20, b.getBottom() - 14, 40, 12), juce::Justification::centred);
            }
            for (int db = -80; db <= 0; db += 20)
            {
                const float y = yForSpec ((float) db);
                g.setColour (col::border.withAlpha (0.35f));
                g.drawHorizontalLine ((int) y, b.getX(), b.getRight());
            }

            drawSpectrum (g, specIn,  col::textDim.withAlpha (0.25f), true);
            drawSpectrum (g, specOut, col::accent.withAlpha (0.9f),   false);

            if (showRef) drawBands (g, refBands, col::purple, false);
            if (showTarget) drawBands (g, target, col::warn, true);
            if (showMeasured) drawBands (g, measured, col::accent2.withAlpha (0.8f), false);

            // Courbe de correction (échelle ±12 dB autour du centre)
            if (eqCurve)
            {
                juce::Path p;
                const float mid = b.getCentreY();
                for (float x = b.getX(); x <= b.getRight(); x += 2.0f)
                {
                    const float db = juce::jlimit (-12.0f, 12.0f, eqCurve (freqForX (x)));
                    const float y = mid - db / 12.0f * (b.getHeight() * 0.42f);
                    if (x == b.getX()) p.startNewSubPath (x, y); else p.lineTo (x, y);
                }
                g.setColour (col::accent2.withAlpha (0.12f));
                juce::Path fill (p); fill.lineTo (b.getRight(), mid); fill.lineTo (b.getX(), mid); fill.closeSubPath();
                g.fillPath (fill);
                g.setColour (col::accent2);
                g.strokePath (p, juce::PathStrokeType (2.0f));
                g.setColour (col::accent2.withAlpha (0.3f));
                g.drawHorizontalLine ((int) mid, b.getX(), b.getRight());
            }

            if (caption.isNotEmpty())
            {
                g.setColour (col::textDim);
                g.setFont (font (11.0f, true));
                g.drawText (caption, b.reduced (10, 6), juce::Justification::topLeft);
            }
        }

    private:
        float yForSpec (float db) const
        {
            const auto b = getLocalBounds().toFloat();
            return b.getY() + 6 + (1.0f - (db + 90.0f) / 90.0f) * (b.getHeight() - 22);
        }

        void drawSpectrum (juce::Graphics& g, const std::vector<float>& s, juce::Colour c, bool filled)
        {
            if (s.size() < 4) return;
            const auto b = getLocalBounds().toFloat();
            juce::Path p; bool started = false;
            float lastX = -10;
            for (size_t k = 1; k < s.size(); ++k)
            {
                const float f = (float) (k * sampleRate / fftSize);
                if (f < 20 || f > 20000) continue;
                const float x = xForFreq (f);
                if (x - lastX < 1.5f && k + 1 < s.size()) continue;
                // pente +4,5 dB/oct pour un affichage "plat" sur un mix équilibré
                const float tilt = 4.5f * std::log2 (f / 1000.0f);
                const float y = yForSpec (juce::jlimit (-90.0f, 0.0f, s[k] + tilt));
                if (! started) { p.startNewSubPath (x, y); started = true; } else p.lineTo (x, y);
                lastX = x;
            }
            if (! started) return;
            if (filled)
            {
                juce::Path f (p); f.lineTo (lastX, b.getBottom() - 14); f.lineTo (xForFreq (20), b.getBottom() - 14); f.closeSubPath();
                g.setColour (c); g.fillPath (f);
            }
            else
            {
                g.setColour (c); g.strokePath (p, juce::PathStrokeType (1.5f));
            }
        }

        void drawBands (juce::Graphics& g, const Bands& v, juce::Colour c, bool dashed)
        {
            // affichage relatif centré (forme seulement)
            float mean = 0; for (auto x : v) mean += x; mean /= (float) kBands;
            const auto b = getLocalBounds().toFloat();
            juce::Path p;
            for (int i = 0; i < kBands; ++i)
            {
                const float x = xForFreq (kBandFreqs[(size_t) i]);
                const float y = b.getCentreY() - (v[(size_t) i] - mean) / 24.0f * (b.getHeight() * 0.42f);
                if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
            }
            g.setColour (c);
            if (dashed)
            {
                juce::Path d; const float dash[] = { 5.0f, 4.0f };
                juce::PathStrokeType (1.5f).createDashedStroke (d, p, dash, 2);
                g.fillPath (d);
            }
            else g.strokePath (p, juce::PathStrokeType (1.5f));
        }
    };

    // -------------------------------------------------------------------------
    //  Vumètre vertical
    // -------------------------------------------------------------------------
    class Meter : public juce::Component
    {
    public:
        float valueDb = -100, peakDb = -100, minDb = -60, maxDb = 0;
        bool inverted = false;             // pour la réduction de gain
        juce::String label;
        juce::Colour colour = col::accent;

        void setValue (float db)
        {
            valueDb = db;
            peakDb = db > peakDb ? db : peakDb - 0.3f;
            repaint();
        }

        void paint (juce::Graphics& g) override
        {
            auto b = getLocalBounds().toFloat();
            auto lab = b.removeFromBottom (14);
            g.setColour (col::textDim); g.setFont (font (10.0f, true));
            g.drawText (label, lab, juce::Justification::centred);

            g.setColour (col::panelHi); g.fillRoundedRectangle (b, 2.0f);
            auto norm = [this] (float db) { return juce::jlimit (0.0f, 1.0f, (db - minDb) / (maxDb - minDb)); };
            const float v = norm (valueDb);
            if (inverted)
            {
                const float h = b.getHeight() * juce::jlimit (0.0f, 1.0f, valueDb / maxDb);
                g.setColour (col::warn); g.fillRect (b.withHeight (h));
            }
            else
            {
                const float h = b.getHeight() * v;
                g.setGradientFill (juce::ColourGradient (colour, 0, b.getBottom(), valueDb > -3 ? col::bad : colour.brighter (0.4f), 0, b.getY(), false));
                g.fillRect (b.withTop (b.getBottom() - h));
                const float py = b.getBottom() - b.getHeight() * norm (peakDb);
                g.setColour (col::text); g.drawHorizontalLine ((int) py, b.getX(), b.getRight());
            }
        }
    };

    // Étiquette de section
    inline void drawSectionTitle (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& t, bool active = true)
    {
        g.setColour (active ? col::text : col::textDim);
        g.setFont (font (11.0f, true));
        g.drawText (t, r, juce::Justification::centredLeft);
    }

    inline void drawPanel (juce::Graphics& g, juce::Rectangle<int> r)
    {
        g.setColour (col::panel);
        g.fillRoundedRectangle (r.toFloat(), 6.0f);
        g.setColour (col::border);
        g.drawRoundedRectangle (r.toFloat().reduced (0.5f), 6.0f, 1.0f);
    }

    // Slider rotatif standard avec valeur sous le knob
    inline void setupKnob (juce::Slider& s, int role = 0)
    {
        setRole (s, role);
        const auto c = roleColour (role);
        s.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        s.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 70, 16);
        s.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
        s.setColour (juce::Slider::rotarySliderFillColourId, c);
        s.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        s.setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
        s.setColour (juce::Slider::textBoxTextColourId, col::text);
    }
    // -------------------------------------------------------------------------
    //  Panneau d'aide "?" (sections défilantes)
    // -------------------------------------------------------------------------
    class HelpOverlay : public juce::Component
    {
    public:
        struct Section { juce::String title, body; };

        HelpOverlay (const juce::String& heading, std::vector<Section> s) : title (heading), content (std::move (s))
        {
            addAndMakeVisible (viewport);
            viewport.setViewedComponent (&page, false);
            viewport.setScrollBarsShown (true, false);
            viewport.setScrollBarThickness (8);
            closeBtn.setButtonText ("FERMER");
            closeBtn.onClick = [this] { setVisible (false); };
            addAndMakeVisible (closeBtn);
            page.owner = this;
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colours::black.withAlpha (0.55f));
            auto r = panelBounds().toFloat();
            g.setColour (col::panel); g.fillRoundedRectangle (r, 10.0f);
            g.setColour (col::border); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);
            g.setColour (col::text); g.setFont (font (18.0f, true));
            g.drawText (title, r.reduced (24, 14).removeFromTop (28).toNearestInt(), juce::Justification::centredLeft);
        }

        void resized() override
        {
            auto r = panelBounds();
            closeBtn.setBounds (r.getRight() - 104, r.getY() + 14, 84, 28);
            auto inner = r.reduced (24, 0).withTrimmedTop (56).withTrimmedBottom (16);
            viewport.setBounds (inner);
            page.setSize (inner.getWidth() - 12, page.computeHeight (inner.getWidth() - 12));
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (! panelBounds().contains (e.getPosition())) setVisible (false);
        }

    private:
        juce::Rectangle<int> panelBounds() const { return getLocalBounds().reduced (60, 40); }

        struct Page : public juce::Component
        {
            HelpOverlay* owner = nullptr;

            juce::TextLayout layoutFor (const Section& s, float w) const
            {
                juce::AttributedString a;
                a.setLineSpacing (3.0f);
                a.append (s.title + "\n", font (14.5f, true), col::accent);
                a.append (s.body, font (13.0f), col::text);
                juce::TextLayout tl; tl.createLayout (a, w);
                return tl;
            }

            int computeHeight (int w) const
            {
                float h = 0;
                for (auto& s : owner->content) h += layoutFor (s, (float) w).getHeight() + 18.0f;
                return (int) std::ceil (h) + 10;
            }

            void paint (juce::Graphics& g) override
            {
                float y = 0;
                for (auto& s : owner->content)
                {
                    auto tl = layoutFor (s, (float) getWidth());
                    tl.draw (g, { 0.0f, y, (float) getWidth(), tl.getHeight() });
                    y += tl.getHeight() + 9.0f;
                    g.setColour (col::border); g.drawHorizontalLine ((int) y, 0.0f, (float) getWidth());
                    y += 9.0f;
                }
            }
        };

        juce::String title;
        std::vector<Section> content;
        juce::Viewport viewport;
        Page page;
        juce::TextButton closeBtn;
    };

    // -------------------------------------------------------------------------
    //  Barre de conseils automatiques (défile toutes les 8 s, clic = suivant)
    // -------------------------------------------------------------------------
    class TipsBar : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        TipsBar() { setTooltip (juce::String::fromUTF8 ("Conseils automatiques selon la situation. Clique pour passer au conseil suivant.")); }

        void setTips (const juce::StringArray& t)
        {
            if (t != tips) { tips = t; if (index >= tips.size()) index = 0; repaint(); }
            if (++ticks > 240) { ticks = 0; next(); }   // ~8 s à 30 images/s
        }

        void next() { if (tips.size() > 1) { index = (index + 1) % tips.size(); repaint(); } }

        void mouseDown (const juce::MouseEvent&) override { ticks = 0; next(); }

        void paint (juce::Graphics& g) override
        {
            auto r = getLocalBounds().toFloat();
            g.setColour (col::accent.withAlpha (0.08f)); g.fillRoundedRectangle (r, 4.0f);
            g.setColour (col::accent.withAlpha (0.35f)); g.drawRoundedRectangle (r.reduced (0.5f), 4.0f, 1.0f);
            auto left = r.removeFromLeft (110);
            g.setColour (col::accent); g.setFont (font (11.0f, true));
            g.drawText (juce::String::fromUTF8 ("CONSEIL ") + (tips.size() > 1 ? juce::String (index + 1) + "/" + juce::String (tips.size()) : juce::String()),
                        left.reduced (12, 0), juce::Justification::centredLeft);
            g.setColour (col::text); g.setFont (font (12.0f));
            if (index < tips.size())
                g.drawFittedText (tips[index], r.reduced (6, 2).toNearestInt(), juce::Justification::centredLeft, 2, 0.9f);
        }

    private:
        juce::StringArray tips;
        int index = 0, ticks = 0;
    };

    // -------------------------------------------------------------------------
    //  Panneau de révision du mix (note + constats colorés par gravité)
    // -------------------------------------------------------------------------
    class ReviewOverlay : public juce::Component
    {
    public:
        ReviewOverlay()
        {
            addAndMakeVisible (viewport);
            viewport.setViewedComponent (&page, false);
            viewport.setScrollBarsShown (true, false);
            viewport.setScrollBarThickness (8);
            closeBtn.setButtonText ("FERMER");
            closeBtn.onClick = [this] { setVisible (false); };
            addAndMakeVisible (closeBtn);
            page.owner = this;
        }

        void setReview (const MixReview& r)
        {
            review = r;
            page.setSize (viewport.getWidth() - 12, page.computeHeight (viewport.getWidth() - 12));
            repaint(); page.repaint();
        }

        static juce::Colour sevColour (int sev)
        {
            return sev == SevProblem ? col::bad : sev == SevWarn ? col::warn : sev == SevInfo ? col::accent : col::good;
        }

        void paint (juce::Graphics& g) override
        {
            g.fillAll (juce::Colours::black.withAlpha (0.55f));
            auto r = panelBounds().toFloat();
            g.setColour (col::panel); g.fillRoundedRectangle (r, 10.0f);
            g.setColour (col::border); g.drawRoundedRectangle (r.reduced (0.5f), 10.0f, 1.0f);

            auto head = panelBounds().reduced (24, 14).removeFromTop (54);
            // note
            auto scoreBox = head.removeFromLeft (64).toFloat();
            const auto sc = review.score >= 90 ? col::good : review.score >= 70 ? col::accent : review.score >= 50 ? col::warn : col::bad;
            g.setColour (sc.withAlpha (0.15f)); g.fillRoundedRectangle (scoreBox, 8.0f);
            g.setColour (sc); g.drawRoundedRectangle (scoreBox.reduced (0.5f), 8.0f, 1.5f);
            g.setFont (font (24.0f, true)); g.drawText (juce::String (review.score), scoreBox.withTrimmedBottom (12), juce::Justification::centred);
            g.setFont (font (9.5f, true)); g.drawText ("/ 100", scoreBox.withTrimmedTop (34), juce::Justification::centred);
            head.removeFromLeft (14);
            g.setColour (col::text); g.setFont (font (18.0f, true));
            g.drawText (juce::String::fromUTF8 ("Révision du mix"), head.removeFromTop (26), juce::Justification::centredLeft);
            g.setFont (font (12.5f)); g.setColour (col::textDim);
            g.drawText (review.verdict + "   " + juce::String (review.problems) + juce::String::fromUTF8 (" problème(s) · ")
                        + juce::String (review.warnings) + juce::String::fromUTF8 (" point(s) à vérifier"), head, juce::Justification::centredLeft);
        }

        void resized() override
        {
            auto r = panelBounds();
            closeBtn.setBounds (r.getRight() - 104, r.getY() + 14, 84, 28);
            auto inner = r.reduced (24, 0).withTrimmedTop (78).withTrimmedBottom (16);
            viewport.setBounds (inner);
            page.setSize (inner.getWidth() - 12, page.computeHeight (inner.getWidth() - 12));
        }

        void mouseDown (const juce::MouseEvent& e) override
        {
            if (! panelBounds().contains (e.getPosition())) setVisible (false);
        }

    private:
        juce::Rectangle<int> panelBounds() const { return getLocalBounds().reduced (50, 30); }

        struct Page : public juce::Component
        {
            ReviewOverlay* owner = nullptr;

            juce::TextLayout layoutFor (const ReviewItem& it, float w) const
            {
                juce::AttributedString a;
                a.setLineSpacing (2.0f);
                a.append (it.title + "  ", font (13.0f, true), col::text);
                a.append (it.text, font (12.5f), col::textDim.brighter (0.35f));
                juce::TextLayout tl; tl.createLayout (a, w);
                return tl;
            }

            int computeHeight (int w) const
            {
                float h = 0;
                for (auto& sec : owner->review.sections)
                {
                    h += 30;
                    for (auto& it : sec.items) h += layoutFor (it, (float) w - 22).getHeight() + 10;
                }
                return (int) std::ceil (h) + 10;
            }

            void paint (juce::Graphics& g) override
            {
                float y = 0;
                for (auto& sec : owner->review.sections)
                {
                    g.setColour (col::accent); g.setFont (font (13.5f, true));
                    g.drawText (sec.name.toUpperCase(), 0, (int) y + 6, getWidth(), 18, juce::Justification::centredLeft);
                    g.setColour (col::border); g.drawHorizontalLine ((int) y + 26, 0.0f, (float) getWidth());
                    y += 30;
                    for (auto& it : sec.items)
                    {
                        auto tl = layoutFor (it, (float) getWidth() - 22);
                        g.setColour (sevColour (it.severity));
                        g.fillEllipse (2.0f, y + 5.0f, 9.0f, 9.0f);
                        tl.draw (g, { 20.0f, y, (float) getWidth() - 22, tl.getHeight() });
                        y += tl.getHeight() + 10;
                    }
                }
            }
        };

        MixReview review;
        juce::Viewport viewport;
        Page page;
        juce::TextButton closeBtn;
    };


    // -------------------------------------------------------------------------
    //  Visualisation animée de la dynamique (5 modes au choix)
    //  Chaque canal reçoit une activité 0..1 (ex. réduction de gain / 12 dB).
    // -------------------------------------------------------------------------
    class DynViz : public juce::Component, public juce::SettableTooltipClient
    {
    public:
        enum Mode { Histo, Histo3D, Grains, Oscillo, Shock };
        static juce::StringArray modeNames() { return { "Histo", "Histo 3D", "Grains", "Oscilloscope", juce::String::fromUTF8 ("Onde de choc") }; }
        int mode = Grains;

        // nombre de canaux, libellés et rôles de couleur (voir roleColour)
        void setChannels (const juce::StringArray& labels, const std::vector<int>& roles)
        {
            ch.assign ((size_t) labels.size(), {});
            for (int i = 0; i < labels.size(); ++i) { ch[(size_t) i].label = labels[i]; ch[(size_t) i].role = roles[(size_t) i]; }
        }
        void setValue (int i, float activity, const juce::String& text)
        {
            if (i < 0 || i >= (int) ch.size()) return;
            ch[(size_t) i].value = juce::jlimit (0.0f, 1.0f, activity); ch[(size_t) i].text = text;
        }
        void tick() { repaint(); }

        void paint (juce::Graphics& g) override
        {
            const double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
            const float dt = (float) juce::jlimit (0.0, 0.1, now - lastT); lastT = now;
            const auto b = getLocalBounds().toFloat();
            g.setColour (col::bg.darker (0.3f)); g.fillRoundedRectangle (b, 10.0f);
            if (ch.empty()) return;
            const float w = b.getWidth() / (float) ch.size();
            for (size_t i = 0; i < ch.size(); ++i)
            {
                auto& c = ch[i];
                const auto colr = roleColour (c.role);
                auto r = juce::Rectangle<float> (b.getX() + w * (float) i, b.getY(), w, b.getHeight());
                g.setColour (colr.withAlpha (0.05f)); g.fillRect (r.reduced (1.0f));
                if (i > 0) { g.setColour (col::border); g.drawVerticalLine ((int) r.getX(), r.getY() + 6, r.getBottom() - 6); }
                g.setColour (col::textDim); g.setFont (font (11.0f, true));
                g.drawText (c.label, r.reduced (10, 8).removeFromTop (14), juce::Justification::topLeft);
                g.setColour (col::text); g.setFont (font (13.0f, true));
                g.drawText (c.text, r.reduced (8, 8).removeFromBottom (16), juce::Justification::centred);
                c.smooth += (c.value - c.smooth) * juce::jmin (1.0f, dt * 12.0f);
                auto area = r.reduced (12.0f, 28.0f);
                switch (mode)
                {
                    case Histo:   drawHisto (g, area, c, colr, false); break;
                    case Histo3D: drawHisto (g, area, c, colr, true);  break;
                    case Oscillo: drawOscillo (g, area, c, colr, dt, (int) i); break;
                    case Shock:   drawShock (g, area, c, colr, dt); break;
                    default:      drawGrains (g, area, c, colr, dt); break;
                }
            }
        }

    private:
        struct Ch
        {
            juce::String label, text; int role = 0; float value = 0, smooth = 0, last = 0, phase = 0;
            std::vector<juce::Point<float>> p;              // grains : (angle, rayon relatif)
            std::vector<juce::Point<float>> rings;          // onde de choc : (rayon relatif, opacité)
        };
        std::vector<Ch> ch;
        double lastT = juce::Time::getMillisecondCounterHiRes() * 0.001;
        juce::Random rnd;

        static void glowLine (juce::Graphics& g, const juce::Path& p, juce::Colour c, float w)
        {
            g.setColour (c.withAlpha (0.2f)); g.strokePath (p, juce::PathStrokeType (w * 4));
            g.setColour (c); g.strokePath (p, juce::PathStrokeType (w));
        }

        void drawHisto (juce::Graphics& g, juce::Rectangle<float> a, Ch& c, juce::Colour colr, bool depth)
        {
            const float h = juce::jmax (2.0f, c.smooth * a.getHeight());
            const float bw = a.getWidth() * 0.45f, d = depth ? juce::jmin (16.0f, bw * 0.25f) : 0.0f;
            auto bar = juce::Rectangle<float> (a.getCentreX() - bw * 0.5f - d * 0.5f, a.getBottom() - h, bw, h);
            if (depth)
            {
                juce::Path side, top;
                side.addQuadrilateral (bar.getRight(), bar.getY(), bar.getRight() + d, bar.getY() - d, bar.getRight() + d, bar.getBottom() - d, bar.getRight(), bar.getBottom());
                top.addQuadrilateral (bar.getX(), bar.getY(), bar.getX() + d, bar.getY() - d, bar.getRight() + d, bar.getY() - d, bar.getRight(), bar.getY());
                g.setColour (colr.withAlpha (0.35f)); g.fillPath (side);
                g.setColour (colr); g.fillPath (top);
            }
            g.setGradientFill (juce::ColourGradient (colr, bar.getX(), bar.getY(), colr.withAlpha (0.2f), bar.getX(), bar.getBottom(), false));
            g.fillRect (bar);
            g.setColour (colr.withAlpha (0.25f)); g.fillRect (bar.withHeight (6).translated (0, -2));
            g.setColour (juce::Colours::white.withAlpha (0.8f)); g.fillRect (bar.withHeight (2));
        }

        void drawGrains (juce::Graphics& g, juce::Rectangle<float> a, Ch& c, juce::Colour colr, float dt)
        {
            const float R = juce::jmin (a.getWidth(), a.getHeight()) * 0.5f - 2;
            const auto ctr = a.getCentre();
            if (c.p.empty()) for (int k = 0; k < 420; ++k) c.p.push_back ({ rnd.nextFloat() * 6.2832f, std::sqrt (rnd.nextFloat()) * 0.9f });
            g.setColour (colr.withAlpha (0.06f)); g.fillEllipse (ctr.x - R, ctr.y - R, 2 * R, 2 * R);
            g.setColour (colr.withAlpha (0.45f)); g.drawEllipse (ctr.x - R, ctr.y - R, 2 * R, 2 * R, 1.2f);
            // figure de Chladni : plus la bande travaille, plus le motif est serré et les grains agités
            const float gr = c.smooth * 4.0f, kick = juce::jmax (0.0f, c.value - c.last) * 6.0f;
            const int k = 2 + (int) (gr + 0.5f); const float m = 1.0f + gr * 0.5f, pi = 3.14159f;
            const float step = juce::jmin (1.0f, dt * 30.0f);
            for (auto& q : c.p)
            {
                float& ang = q.x; float& rr = q.y;
                const float sa = std::sin (k * ang), ca = std::cos (k * ang), sr = std::sin (pi * rr * m), cr = std::cos (pi * rr * m);
                const float v = ca * sr;
                // les grains glissent vers les lignes immobiles ; l'énergie les en éjecte
                ang += step * 0.05f * v * k * sa * sr / (rr + 0.2f);
                rr  -= step * 0.08f * v * ca * cr * pi * m;
                ang += (rnd.nextFloat() - 0.5f) * 0.02f * (gr + kick);
                rr  += (rnd.nextFloat() - 0.5f) * 0.02f * (gr * 0.5f + kick);
                rr = juce::jlimit (0.0f, 0.95f, rr);
                const float x = ctr.x + rr * R * std::cos (ang), y = ctr.y + rr * R * std::sin (ang);
                g.setColour (colr.withAlpha (0.25f)); g.fillRect (x - 1.5f, y - 1.5f, 3.0f, 3.0f);
                g.setColour (colr.brighter (0.5f)); g.fillRect (x - 0.6f, y - 0.6f, 1.3f, 1.3f);
            }
            c.last = c.value;
        }

        void drawOscillo (juce::Graphics& g, juce::Rectangle<float> a, Ch& c, juce::Colour colr, float dt, int idx)
        {
            c.phase += dt * (3.0f + 10.0f * c.smooth);
            juce::Path p;
            const float amp = (0.08f + 0.9f * c.smooth) * a.getHeight() * 0.45f, f = 0.05f + 0.025f * (float) idx;
            for (float x = 0; x <= a.getWidth(); x += 2)
            {
                const float env = std::sin (3.14159f * x / a.getWidth());
                const float y = a.getCentreY() - env * amp * (std::sin (x * f + c.phase) + 0.25f * std::sin (x * f * 3.1f - c.phase * 1.7f));
                if (x == 0) p.startNewSubPath (a.getX() + x, y); else p.lineTo (a.getX() + x, y);
            }
            glowLine (g, p, colr, 2.0f);
        }

        void drawShock (juce::Graphics& g, juce::Rectangle<float> a, Ch& c, juce::Colour colr, float dt)
        {
            if (c.value > c.last + 0.04f || (c.rings.empty() && c.value > 0.05f)) c.rings.push_back ({ 0.05f, juce::jmin (1.0f, 0.4f + c.value) });
            c.last = c.value;
            const float R = juce::jmin (a.getWidth(), a.getHeight()) * 0.5f;
            const auto ctr = a.getCentre();
            for (auto& r : c.rings) { r.x += dt * 0.9f; r.y -= dt * 0.8f; }
            c.rings.erase (std::remove_if (c.rings.begin(), c.rings.end(), [] (auto& r) { return r.y <= 0 || r.x > 1.2f; }), c.rings.end());
            for (auto& r : c.rings)
            {
                const float rad = r.x * R;
                g.setColour (colr.withAlpha (r.y * 0.25f)); g.drawEllipse (ctr.x - rad, ctr.y - rad, 2 * rad, 2 * rad, 6.0f);
                g.setColour (colr.withAlpha (r.y)); g.drawEllipse (ctr.x - rad, ctr.y - rad, 2 * rad, 2 * rad, 1.5f);
            }
            const float core = 4 + c.smooth * R * 0.35f;
            g.setColour (colr.withAlpha (0.3f)); g.fillEllipse (ctr.x - core * 1.6f, ctr.y - core * 1.6f, core * 3.2f, core * 3.2f);
            g.setColour (colr); g.fillEllipse (ctr.x - core, ctr.y - core, 2 * core, 2 * core);
        }
    };

    // Petit bouton "?"
    inline void styleHelpButton (juce::TextButton& b)
    {
        b.setButtonText ("?");
        b.setColour (juce::TextButton::buttonColourId, col::panelHi);
        b.setTooltip (juce::String::fromUTF8 ("Ouvre le guide complet du plugin (chaque section expliquée)."));
    }
}

