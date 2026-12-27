#pragma once

// =============================================================================
//  MixPilot — Shape: attack/tone EQ, dynamic EQ bands, resonance suppressor
// =============================================================================

#include <algorithm>
#include "DSP.h"

namespace mp
{
    // Gains (dB) of the low / mid / high bands, per layer
    struct ShapeGains { float attack[3] {}, tone[3] {}; };

    // Smart defaults: more snap and less ring on a snare, tighter kick, clearer vocal...
    inline ShapeGains autoShape (int inst)
    {
        switch (inst)
        {
            case Kick:   return { { 0, 2.5f, 1.0f },  { -2.0f, -1.0f, 0 } };
            case Snare:  return { { 0, 1.5f, 3.0f },  { 0, -2.5f, -1.0f } };
            case Hats:   return { { 0, 0, 1.5f },     { 0, 0, -1.5f } };
            case Bass:   return { { 0, 1.5f, 0 },     { -1.0f, 0, 0 } };
            case Vocal:
            case Acapella: return { { 0, 1.5f, 0 },   { 0, -1.0f, -1.0f } };
            case Lead:   return { { 0, 1.0f, 1.0f },  { 0, -1.0f, 0 } };
            case Guitar: return { { 0, 1.0f, 0.5f },  { 0, -0.5f, 0 } };
            default:     return {};
        }
    }

    // -------------------------------------------------------------------------
    //  Splits the signal into ATTACK (the hit) and TONE (the body) with a smooth
    //  transient detector, gives each layer its own 3-band EQ, then sums them.
    //  With flat gains, attack + tone = the input.
    // -------------------------------------------------------------------------
    class AttackToneEQ
    {
    public:
        static constexpr float kFreq[3] = { 150.0f, 1800.0f, 6000.0f };

        void prepare (double sampleRate)
        {
            sr = sampleRate;
            fastAtt = coef (0.001); fastRel = coef (0.020); slowAtt = coef (0.020); slowRel = coef (0.120);
            fast = slow = 0; lastKey = -1e9f;
            for (auto& l : st) for (auto& c : l) for (auto& b : c) b.reset();
        }

        void setGains (const ShapeGains& g)
        {
            for (int i = 0; i < 3; ++i) { gain[i].store (juce::jlimit (-12.0f, 12.0f, g.attack[i])); gain[3 + i].store (juce::jlimit (-12.0f, 12.0f, g.tone[i])); }
        }

        void process (juce::AudioBuffer<float>& buf)
        {
            float g[6]; bool any = false; float key = 0;
            for (int i = 0; i < 6; ++i) { g[i] = gain[i].load(); any = any || std::abs (g[i]) > 0.05f; key += g[i] * (float) (i + 1); }
            if (! any) return;
            if (key != lastKey)
            {
                lastKey = key;
                for (int l = 0; l < 2; ++l)
                {
                    cf[l][0] = BiquadCoeffs::make (BiquadCoeffs::LowShelf,  sr, kFreq[0], 0.7,  g[l * 3]);
                    cf[l][1] = BiquadCoeffs::make (BiquadCoeffs::Peak,      sr, kFreq[1], 0.8,  g[l * 3 + 1]);
                    cf[l][2] = BiquadCoeffs::make (BiquadCoeffs::HighShelf, sr, kFreq[2], 0.7,  g[l * 3 + 2]);
                }
            }

            const int nCh = juce::jmin (buf.getNumChannels(), 2), n = buf.getNumSamples();
            for (int i = 0; i < n; ++i)
            {
                float m = 0; for (int c = 0; c < nCh; ++c) m += buf.getReadPointer (c)[i];
                const float a = std::abs (m / (float) nCh);
                fast = a > fast ? a + fastAtt * (fast - a) : a + fastRel * (fast - a);
                slow = a > slow ? a + slowAtt * (slow - a) : a + slowRel * (slow - a);
                const float atk = juce::jlimit (0.0f, 1.0f, fast / (slow + 1e-5f) - 1.0f);   // 0 = body, 1 = hit

                for (int c = 0; c < nCh; ++c)
                {
                    float* d = buf.getWritePointer (c);
                    float layer[2] = { d[i] * atk, d[i] * (1.0f - atk) };
                    float out = 0;
                    for (int l = 0; l < 2; ++l)
                    {
                        for (int b = 0; b < 3; ++b)
                            if (std::abs (g[l * 3 + b]) > 0.05f) layer[l] = st[l][c][b].process (cf[l][b], layer[l]);
                        out += layer[l];
                    }
                    d[i] = out;
                }
            }
        }

    private:
        float coef (double sec) const { return std::exp (-1.0f / (float) (sec * sr)); }

        double sr = 48000.0;
        std::atomic<float> gain[6] {};
        float fast = 0, slow = 0, fastAtt = 0, fastRel = 0, slowAtt = 0, slowRel = 0, lastKey = -1e9f;
        BiquadCoeffs cf[2][3];
        BiquadState st[2][2][3];   // layer, channel, band
    };

    // -------------------------------------------------------------------------
    //  One dynamic EQ band. The gain only moves while the band is active.
    //   - normal mode: range dB (cut < 0, boost > 0) reached 6 dB above the threshold
    //   - resonance mode: acts when the band is much more tonal than its surroundings
    // -------------------------------------------------------------------------
    class DynBand
    {
    public:
        std::atomic<float> freq { 1000.0f }, rangeDb { 0.0f }, thresholdDb { -30.0f };
        std::atomic<bool>  on { false };
        std::atomic<float> grDb { 0.0f };       // current gain change (display)

        void setResonanceMode() { resonance = true; q = 8.0f; }

        void prepare (double sampleRate)
        {
            sr = sampleRate;
            envAtt = std::exp (-1.0f / (float) (0.003 * sr)); envRel = std::exp (-1.0f / (float) (0.060 * sr));
            narrow.reset(); wide.reset(); envN = envW = red = 0; lastF = -1; lastG = 1e9f;
            for (auto& s : ch) s.reset();
        }

        void process (juce::AudioBuffer<float>& buf)
        {
            const float range = rangeDb.load();
            if (! on.load() || std::abs (range) < 0.05f) { grDb.store (0.0f); return; }

            const float f = freq.load(), thr = thresholdDb.load();
            if (f != lastF)
            {
                lastF = f;
                dN = BiquadCoeffs::make (BiquadCoeffs::BandPass, sr, f, q, 0.0);
                dW = BiquadCoeffs::make (BiquadCoeffs::BandPass, sr, f, 0.7, 0.0);
                lastG = 1e9f;
            }

            const int nCh = juce::jmin (buf.getNumChannels(), 2), n = buf.getNumSamples();
            for (int i = 0; i < n; ++i)
            {
                float m = 0; for (int c = 0; c < nCh; ++c) m += buf.getReadPointer (c)[i];
                m /= (float) nCh;
                const float an = std::abs (narrow.process (dN, m));
                envN = an > envN ? an + envAtt * (envN - an) : an + envRel * (envN - an);
                if (resonance)
                {
                    const float aw = std::abs (wide.process (dW, m));
                    envW = aw > envW ? aw + envAtt * (envW - aw) : aw + envRel * (envW - aw);
                }

                if ((i & 31) == 31 || i == n - 1)
                {
                    float target;
                    if (resonance)
                    {
                        // noise: narrow band ~10 dB under the wide one; a resonance: about the same level
                        const float d = gainToDb (envW) - gainToDb (envN);
                        target = gainToDb (envW) > -65.0f ? juce::jlimit (0.0f, 1.0f, (8.0f - d) / 5.0f) : 0.0f;
                    }
                    else target = juce::jlimit (0.0f, 1.0f, (gainToDb (envN) - thr) / 6.0f);

                    red += 0.25f * (target - red);
                    const float g = range * red;
                    if (std::abs (g - lastG) > 0.02f)
                    {
                        lastG = g;
                        eq = BiquadCoeffs::make (BiquadCoeffs::Peak, sr, f, q, g);
                    }
                    grDb.store (g);
                }
                if (std::abs (lastG) < 0.02f) continue;
                for (int c = 0; c < nCh; ++c)
                {
                    float* d = buf.getWritePointer (c);
                    d[i] = ch[c].process (eq, d[i]);
                }
            }
        }

    private:
        double sr = 48000.0;
        bool resonance = false;
        float q = 2.0f, envAtt = 0, envRel = 0, envN = 0, envW = 0, red = 0, lastF = -1, lastG = 1e9f;
        BiquadCoeffs dN, dW, eq;
        BiquadState narrow, wide, ch[2];
    };

    // -------------------------------------------------------------------------
    //  Picks up to maxN prominent narrow peaks (150 Hz – 10 kHz) in a spectrum (dB per FFT bin).
    //  Returns their frequencies in Hz, ascending.
    // -------------------------------------------------------------------------
    inline std::vector<float> findResonances (const std::vector<float>& s, double sr, int fftSize, int maxN)
    {
        std::vector<std::pair<float, float>> c;   // prominence, freq
        const float binHz = (float) (sr / fftSize);
        const int k0 = std::max (4, (int) (150.0f / binHz)), k1 = std::min ((int) s.size() - 2, (int) (10000.0f / binHz));
        for (int k = k0; k < k1; ++k)
        {
            if (s[(size_t) k] < -70.0f || s[(size_t) k] < s[(size_t) k - 1] || s[(size_t) k] < s[(size_t) k + 1]) continue;
            const int w = std::max (3, (int) (k * 0.12f));
            float sum = 0; int cnt = 0;
            for (int j = std::max (1, k - w); j <= std::min ((int) s.size() - 1, k + w); ++j) { sum += s[(size_t) j]; ++cnt; }
            const float prom = s[(size_t) k] - sum / (float) cnt;
            if (prom > 8.0f) c.push_back ({ prom, k * binHz });
        }
        std::sort (c.begin(), c.end(), [] (auto& a, auto& b) { return a.first > b.first; });
        std::vector<float> out;
        for (auto& [p, f] : c)
        {
            bool near = false;
            for (float o : out) near = near || std::abs (std::log2 (f / o)) < 0.34f;
            if (! near) out.push_back (f);
            if ((int) out.size() >= maxN) break;
        }
        std::sort (out.begin(), out.end());
        return out;
    }
}
