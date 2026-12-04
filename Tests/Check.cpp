// Vérifications hors ligne : stabilité audio (Master + Track) et captures de l'interface.
// Compiler avec -DMIXPILOT_TESTS=ON, lancer : MixPilotCheck [dossier_captures]
#include "../Source/Master/MasterEditor.h"
#include "../Source/Track/TrackEditor.h"

using namespace juce;
static int fails = 0;
static void check (bool ok, const String& what) { std::printf ("%s %s\n", ok ? "OK   " : "ECHEC", what.toRawUTF8()); if (! ok) ++fails; }

static void setP (AudioProcessorValueTreeState& v, const String& id, float x) { if (auto* p = v.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (x)); }

// Signal test : kick 55 Hz toutes les 500 ms + bruit stéréo + nappe 440 Hz, autour de -12 dBFS
struct Gen
{
    double t = 0; Random r { 1 };
    void fill (AudioBuffer<float>& b, double sr)
    {
        for (int i = 0; i < b.getNumSamples(); ++i, t += 1.0 / sr)
        {
            const double ph = std::fmod (t, 0.5);
            const float kick = (float) (0.6 * std::exp (-ph * 18) * std::sin (2 * MathConstants<double>::pi * 55 * t));
            const float pad = (float) (0.1 * std::sin (2 * MathConstants<double>::pi * 440 * t));
            b.setSample (0, i, kick + pad + 0.08f * (r.nextFloat() - 0.5f));
            b.setSample (1, i, kick + pad * 0.7f + 0.08f * (r.nextFloat() - 0.5f));
        }
    }
};

static float runAudio (AudioProcessor& p, Gen& g, double seconds, bool& finite)
{
    AudioBuffer<float> b (2, 512); MidiBuffer midi; float peak = 0;
    for (int k = 0; k < (int) (seconds * 48000 / 512); ++k)
    {
        g.fill (b, 48000); p.processBlock (b, midi);
        for (int c = 0; c < 2; ++c) for (int i = 0; i < 512; ++i) { const float x = b.getSample (c, i); finite &= std::isfinite (x); if (k > 20) peak = jmax (peak, std::abs (x)); }
    }
    return peak;
}

static void snapshot (Component& ed, const File& f)
{
    auto img = ed.createComponentSnapshot (ed.getLocalBounds(), true, 2.0f);
    f.deleteFile(); FileOutputStream os (f); PNGImageFormat().writeImageToStream (img, os);
}

static void clickByText (Component& root, const String& text)
{
    for (auto* c : root.getChildren())
    {
        if (auto* b = dynamic_cast<TextButton*> (c); b != nullptr && b->getButtonText() == text) { b->setToggleState (true, dontSendNotification); if (b->onClick) b->onClick(); return; }
        clickByText (*c, text);   // the view sits inside the resizable wrapper
    }
}

// Offline render: MixPilotCheck --render <audio file> <output dir>
// Renders the song through the Master with a few settings, push calibrated to -14 LUFS, and prints the measurements.
static int render (const File& in, const File& outDir)
{
    AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<AudioFormatReader> rd (fm.createReaderFor (in));
    if (rd == nullptr) { std::printf ("cannot read %s\n", in.getFullPathName().toRawUTF8()); return 1; }
    const double sr = rd->sampleRate; const int len = (int) rd->lengthInSamples;
    AudioBuffer<float> src (2, len);
    rd->read (&src, 0, len, 0, true, rd->numChannels > 1);
    outDir.createDirectory();

    struct V { const char* name; std::vector<std::pair<const char*, float>> p; };
    const V variants[] = {
        { "1 Smooth (default)", {} },
        { "2 Multiband",        { { "glueMode", 1 } } },
        { "3 Punch",            { { "glueMode", 1 }, { "limMode", 1 }, { "force0", 1.3f }, { "att0", 25 }, { "widthHigh", 1.15f }, { "satMid", 1.2f } } },
        { "4 Warm",             { { "satType", 2 }, { "limMode", 2 }, { "satHigh", 0.6f }, { "satLow", 1.3f } } } };
    constexpr float target = -14.0f;
    const int bs = 512;
    for (auto& v : variants)
    {
        float push = 0, lufs = -70, tp = -100, glueAvg = 0, limAvg = 0;
        AudioBuffer<float> out (2, len);
        for (int pass = 0; pass < 4; ++pass)
        {
            MasterProcessor m;
            for (auto& [id, x] : v.p) setP (m.apvts, id, x);
            setP (m.apvts, "push", push);
            m.prepareToPlay (sr, bs);
            const int lat = m.getLatencySamples();
            AudioBuffer<float> b (2, bs); MidiBuffer midi;
            double gSum = 0, lSum = 0; int blocks = 0; tp = -100;
            for (int pos = 0; pos < len + lat; pos += bs)
            {
                b.clear();
                const int n = jmin (bs, len - pos);
                for (int c = 0; c < 2; ++c) if (n > 0) b.copyFrom (c, 0, src, c, pos, n);
                m.processBlock (b, midi);
                tp = jmax (tp, m.truePeak.takeDb());
                gSum += m.glueGrDb.load(); lSum += m.getLimiterGr(); ++blocks;
                // compensate latency when writing
                for (int i = 0; i < bs; ++i)
                {
                    const int o = pos + i - lat;
                    if (o >= 0 && o < len) for (int c = 0; c < 2; ++c) out.setSample (c, o, b.getSample (c, i));
                }
            }
            lufs = m.outMeter.getIntegrated();
            glueAvg = (float) (gSum / jmax (1, blocks)); limAvg = (float) (lSum / jmax (1, blocks));
            if (std::abs (lufs - target) < 0.2f) break;
            push = jlimit (0.0f, 24.0f, push + (target - lufs));
        }
        auto f = outDir.getChildFile (in.getFileNameWithoutExtension() + " - " + v.name + ".wav");
        f.deleteFile();
        WavAudioFormat wav;
        std::unique_ptr<AudioFormatWriter> w (wav.createWriterFor (new FileOutputStream (f), sr, 2, 24, {}, 0));
        if (w != nullptr) w->writeFromAudioSampleBuffer (out, 0, len);
        std::printf ("%-30s | %-20s | push %5.1f dB | %6.1f LUFS | TP %5.1f dBTP | glue %4.1f dB | limiter %4.1f dB\n",
                     in.getFileNameWithoutExtension().substring (0, 30).toRawUTF8(), v.name, push, lufs, tp, glueAvg, limAvg);
        std::fflush (stdout);
    }
    return 0;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    if (argc > 3 && String (argv[1]) == "--render")
        return render (File::getCurrentWorkingDirectory().getChildFile (String::fromUTF8 (argv[2])),
                       File::getCurrentWorkingDirectory().getChildFile (String::fromUTF8 (argv[3])));
    Gen gen;

    // --- Audio : Master avec réglages par défaut puis réglages extrêmes ----------
    {
        MasterProcessor m; m.prepareToPlay (48000, 512);
        setP (m.apvts, "push", 8); setP (m.apvts, "ceiling", -1);
        bool fin = true; float pk = runAudio (m, gen, 4, fin);
        check (fin, "Master défaut : sortie finie");
        check (pk <= Decibels::decibelsToGain (-1.0f) * 1.01f, "Master défaut : crête " + String (Decibels::gainToDecibels (pk), 2) + " dBFS <= -1");
        check (m.getLatencySamples() > 0, "Latence annoncée " + String (m.getLatencySamples()) + " échantillons");

        auto& v = m.apvts;
        for (int b = 0; b < 4; ++b) { setP (v, "thr" + String (b), -12); setP (v, "force" + String (b), 3); setP (v, "att" + String (b), 1); setP (v, "rel" + String (b), 20); }
        for (auto [id, x] : std::initializer_list<std::pair<const char*, float>> {
                 { "glueMode", 1 }, { "glue", 1 }, { "dynMix", 0.5f }, { "xover1", 400 }, { "xover2", 400 }, { "xover3", 2000 },
                 { "widthLow", 2 }, { "widthMid", 0 }, { "widthHigh", 2 }, { "width", 2 }, { "monoBass", 150 },
                 { "warmth", 1 }, { "satType", 2 }, { "satLow", 2 }, { "satMid", 0 }, { "satHigh", 2 },
                 { "limMode", 1 }, { "dither", 2 }, { "clip", 1 }, { "push", 18 } })
            setP (v, id, x);
        fin = true; pk = runAudio (m, gen, 4, fin);
        check (fin, "Master extrême : sortie finie");
        check (pk <= Decibels::decibelsToGain (-1.0f) * 1.01f, "Master extrême : crête " + String (Decibels::gainToDecibels (pk), 2) + " dBFS <= -1");
        float grSum = 0; for (auto& g : m.bandGrDb) grSum += g.load();
        check (grSum > 0.1f, "Dynamique 4 bandes active (réduction totale " + String (grSum, 1) + " dB)");

        for (int q : { 0, 2 })
        {
            setP (v, "osQuality", (float) q); m.prepareToPlay (48000, 512);
            fin = true; pk = runAudio (m, gen, 2, fin);
            check (fin && pk <= Decibels::decibelsToGain (-1.0f) * 1.01f, "Qualité x" + String (1 << (q + 1)) + " : stable, crête " + String (Decibels::gainToDecibels (pk), 2));
        }
    }
    // --- Audio : Track avec réglages fins --------------------------------------
    {
        TrackProcessor t; t.prepareToPlay (48000, 512);
        setP (t.apvts, "gainTrim", 6); setP (t.apvts, "compThrOfs", -12); setP (t.apvts, "compForce", 3); setP (t.apvts, "duckAmt", 2);
        bool fin = true; runAudio (t, gen, 3, fin);
        check (fin, "Track : sortie finie");
        setP (t.apvts, "instrument", (float) mp::Drums + 1);   // "Auto" is the first choice
        fin = true; runAudio (t, gen, 2, fin);
        check (fin, "Track Drums : sortie finie");
    }

    // --- Captures de l'interface (toutes les pages, une palette par page) ------
    if (argc > 1)
    {
        auto dir = File::getCurrentWorkingDirectory().getChildFile (String (argv[1])); dir.createDirectory();
        MasterProcessor m; m.prepareToPlay (48000, 512);
        setP (m.apvts, "push", 6); setP (m.apvts, "glue", 0.8f); setP (m.apvts, "glueMode", 1); setP (m.apvts, "warmth", 0.4f);
        TrackProcessor t; t.prepareToPlay (48000, 512);
        std::unique_ptr<AudioProcessorEditor> me (m.createEditor()), te (t.createEditor());
        auto animate = [&] (int frames)
        {
            AudioBuffer<float> b (2, 512); MidiBuffer midi;
            for (int k = 0; k < frames; ++k)
            {
                for (int j = 0; j < 3; ++j) { gen.fill (b, 48000); m.processBlock (b, midi); gen.fill (b, 48000); t.processBlock (b, midi); }
                MessageManager::getInstance()->runDispatchLoopUntil (30);
            }
        };
        const char* pages[] = { "Balance", "Dynamics", "Stereo", "Character", "Final level", "Reference" };
        for (int i = 0; i < 6; ++i)
        {
            mp::ui::uiSettings().setValue ("palette", i % 5);
            mp::ui::applyPalette (i % 5); me->sendLookAndFeelChange();
            clickByText (*me, String::fromUTF8 (pages[i]));
            animate (40);
            snapshot (*me, dir.getChildFile ("master-" + String (i + 1) + ".png"));
        }
        mp::ui::applyPalette (0); te->sendLookAndFeelChange();
        const char* tp[] = { "Tone", "Dynamics", "Space", "Level" };
        for (int i = 0; i < 4; ++i)
        {
            clickByText (*te, String::fromUTF8 (tp[i]));
            animate (30);
            snapshot (*te, dir.getChildFile ("track-" + String (i + 1) + ".png"));
        }
    }

    std::printf ("%s\n", fails == 0 ? "TOUT EST OK" : "DES VERIFICATIONS ONT ECHOUE");
    return fails == 0 ? 0 : 1;
}
