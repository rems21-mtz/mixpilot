#include "MasterEditor.h"

using namespace juce;
using namespace mp::ui;

namespace
{
    String u (const char* s) { return String::fromUTF8 (s); }
    String instrumentName (int i) { return u (mp::instrumentProfile (i).name); }
    const char* eqLabels[] = { "31", "63", "125", "250", "500", "1k", "2k", "4k", "8k", "16k", "AIR" };

    std::vector<HelpOverlay::Section> masterHelp()
    {
        return {
            { u ("Démarrage rapide"),
              u ("1. Mets MixPilot Track à la fin de chaque piste, et MixPilot Master à la fin de la piste Master.\n"
                 "2. Choisis le STYLE et la SORTIE (où le morceau sera diffusé).\n"
                 "3. Lance la lecture sur le passage le plus fort, puis clique sur ASSISTANT (30 à 40 s).\n"
                 "4. Écoute, compare avec A/B, puis ajuste à ton goût : tout reste modifiable.") },
            { u ("Style et Sortie"),
              u ("STYLE donne l'équilibre visé (graves, médiums, aigus), la densité de compression et la largeur stéréo.\n"
                 "SORTIE fixe le volume final (LUFS) et le plafond de crête (dBTP). Streaming (-14) et YouTube (-13) sont fixes car ces plateformes baissent les morceaux trop forts. "
                 "SoundCloud, Club, CD et Vinyle suivent les usages du style (ex. électro : SoundCloud -8, Club -7, CD -8).\n"
                 "Changer l'un ou l'autre après l'Assistant recalcule tout instantanément, pistes comprises, sans nouvelle écoute.") },
            { u ("Intensité"),
              u ("Dose de correction appliquée par l'Assistant : 0 % = aucune, 100 % = correction complète. 70 à 85 % donne un résultat naturel.") },
            { u ("Assistant"),
              u ("Étape 1 : toutes les pistes reliées s'écoutent (8 s), reconnaissent leur instrument et se corrigent.\n"
                 "Étape 2 : le Master écoute le mix obtenu et le compare à la cible (style ou référence).\n"
                 "Étape 3 : il cale le volume final sur la sortie choisie, en plusieurs passes.\n"
                 "Clique de nouveau pour arrêter. Relance-le après un gros changement dans le morceau.") },
            { u ("A/B et Bypass"),
              u ("A/B fait entendre le son d'origine AU MÊME VOLUME que le son traité : tu juges la qualité, pas le volume (un son plus fort paraît toujours meilleur).\n"
                 "BYPASS coupe complètement le Master.") },
            { u ("Spectre"),
              u ("Gris : ce qui entre. Bleu : ce qui sort. Pointillés orange : la cible (style ou référence). Violet : la référence chargée. Vert : la correction d'EQ du Master.\n"
                 "L'affichage est incliné pour qu'un mix équilibré paraisse à peu près plat.") },
            { u ("Loudness"),
              u ("LUFS INTÉGRÉ : volume moyen perçu depuis le dernier RESET (c'est la valeur que mesurent Spotify, YouTube…).\n"
                 "Court terme : volume des 3 dernières secondes. True peak : la crête réelle, y compris entre les échantillons.\n"
                 "Les deux pastilles deviennent vertes quand le volume et les crêtes respectent la sortie choisie.") },
            { u ("Référence"),
              u ("Glisse un morceau (WAV, AIFF, FLAC, MP3, M4A) sur le panneau RÉFÉRENCE, ou clique sur CHARGER.\n"
                 "MixPilot mesure son équilibre spectral, son volume, ses crêtes, sa dynamique (LRA) et sa largeur stéréo.\n"
                 "ÉCOUTER RÉF. remplace ta sortie par la référence pour comparer. Avec VOL. ÉGAL, elle est jouée au même volume que ton mix (comparaison honnête).\n"
                 "Clique sur la forme d'onde pour te placer dans le morceau.") },
            { u ("Cible"),
              u ("STYLE : l'Assistant vise l'équilibre type du style choisi.\n"
                 "RÉFÉRENCE : il vise l'équilibre spectral et la largeur stéréo de ta référence.\n"
                 "VOL. RÉF. : vise aussi le volume de la référence au lieu de celui de la sortie. Les crêtes restent sous le plafond de la sortie.") },
            { u ("Répartition Pistes ↔ Master"),
              u ("Quand le mix s'écarte de la cible (par exemple trop de bas-médiums), il y a deux façons de corriger :\n"
                 "• côté PISTES : les pistes responsables de ces fréquences se corrigent elles-mêmes, en proportion de ce qu'elles apportent (son plus naturel, chaque piste garde sa place) ;\n"
                 "• côté MASTER : l'EQ du Master corrige le mix entier d'un bloc (plus simple, plus global).\n"
                 "Le curseur fixe la part de chacun. Au milieu, c'est moitié-moitié. Sans piste reliée, le Master corrige tout.\n"
                 "Les pistes affichent leur part en violet dans leur carte EQ.") },
            { u ("Équilibre"),
              u ("10 bandes d'octave réglées par l'Assistant pour rapprocher le mix de la cible, plus AIR (aigus extrêmes, utile pour le vinyle). Double-clic : retour à 0.\n"
                 "EQ DYNAMIQUE (2 bandes) : la bande ne corrige que lorsque sa zone dépasse le SEUIL, jusqu'au GAIN MAX. Idéal pour calmer une résonance, des sifflantes ou une basse qui gonfle par moments.\n"
                 "ZONE : Stéréo (tout), Centre (voix, kick, basse) ou Côtés (réverbes, guitares larges).") },
            { u ("Dynamique"),
              u ("Compression en 4 bandes (graves, bas-médiums, hauts-médiums, aigus). GLUE règle la quantité globale, chaque bande s'affine ensuite.\n"
                 "SÉPARATIONS : fréquences qui séparent les 4 bandes. SEUIL : décale le point où la bande commence à compresser. FORCE : plus ou moins de compression que l'automatique.\n"
                 "ATTAQUE / RELÂCHE : vitesse de la compression. MÉLANGE : 100 % = compression pleine, moins = compression parallèle (garde le punch).\n"
                 "La compression anticipe de 3 ms : les attaques sont maîtrisées sans être écrasées.") },
            { u ("Stéréo"),
              u ("LARGEUR : élargit ou resserre toute la stéréo (100 % = inchangé). GRAVES / MÉDIUMS / AIGUS : largeur de chaque zone (séparations à 250 Hz et 4 kHz).\n"
                 "BASSES MONO : met en mono tout ce qui est sous la fréquence choisie. Indispensable en club et pour le vinyle.") },
            { u ("Caractère"),
              u ("CHALEUR : quantité de saturation. TYPE : Douce (tanh), Bande (arrondi progressif), Lampe (harmoniques paires, plus chaud).\n"
                 "GRAVES / MÉDIUMS / AIGUS : saturation de chaque zone (100 % = comme la Chaleur).\n"
                 "QUALITÉ : suréchantillonnage de la saturation et du clip. Haute (x8) = le plus propre, mais plus gourmand ; Éco (x2) pour les ordinateurs modestes.") },
            { u ("Volume final"),
              u ("PUSH : gain envoyé dans le limiteur, c'est lui qui fait monter le volume.\n"
                 "CLIP : écrêtage doux des pointes très brèves avant le limiteur : plus de volume sans pompage. Trop haut, le son durcit.\n"
                 "PLAFOND : crête maximale autorisée (true peak). RELÂCHEMENT : vitesse de récupération du limiteur.\n"
                 "MODE : Transparent (neutre), Punch (attaques plus franches, relâche plus rapide), Chaud (relâche plus lente, un peu de saturation).\n"
                 "RELÂCHE AUTO : rapide après une crête isolée, lente quand le limiteur travaille en continu (moins de pompage).\n"
                 "DITHER : à activer seulement pour exporter en 16 ou 24 bits, en désactivant le dither de ton logiciel.") },
            { u ("Affichage"),
              u ("VISUALISATION : Histo, Histo 3D, Grains (sable sur une membrane), Oscilloscope ou Onde de choc. Plus la zone travaille, plus ça bouge.\n"
                 "COULEURS : 5 palettes néon. Le choix est commun à MixPilot Master et MixPilot Track.") },
            { u ("Révision du mix"),
              u ("Le bouton RÉVISION DU MIX (panneau Pistes reliées) fait le bilan complet, mis à jour en direct pendant la lecture :\n"
                 "• MIX GLOBAL : volume final, crêtes, équilibre par rapport à la cible, stéréo et phase, compression, marge.\n"
                 "• PISTES : pour chacune, son gain, sa saturation éventuelle, sa détection, la place qu'elle laisse aux autres, la correction demandée par le Master.\n"
                 "• CONFLITS : les pistes qui se disputent les mêmes fréquences (kick/basse, voix/instru…) et si c'est déjà réglé. Pour un mashup, vérifie aussi que la voix passe au-dessus de l'instru.\n"
                 "Vert = OK, bleu = info, orange = à vérifier, rouge = problème. La note sur 100 résume le tout.") },
            { u ("Pistes reliées"),
              u ("Liste des MixPilot Track présents dans le projet, avec leur instrument et le gain qu'ils appliquent. Pastille verte = piste analysée et corrigée.") },
            { u ("Conseils"),
              u ("La barre CONSEIL analyse la situation en continu (volume, crêtes, kick/basse, référence…) et propose quoi faire. Clique dessus pour passer au conseil suivant.") },
            { u ("Bonnes pratiques"),
              u ("Garde de la marge : le mix qui arrive au Master ne doit pas dépasser 0 dBFS.\n"
                 "Juge toujours avec A/B à volume égal. Fais des pauses : l'oreille s'habitue.\n"
                 "Vérifie sur plusieurs systèmes (casque, enceintes, téléphone).") },
        };
    }
}

//==============================================================================
void RefWaveform::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (col::panelHi); g.fillRoundedRectangle (r, 4.0f);
    auto ref = proc.getReference();

    if (proc.isLoadingReference())
    {
        g.setColour (col::purple.withAlpha (0.25f));
        g.fillRoundedRectangle (r.withWidth (r.getWidth() * proc.getReferenceProgress()), 4.0f);
        g.setColour (col::text); g.setFont (font (11.0f, true));
        g.drawText (u ("Analyse de la référence… ") + String (roundToInt (proc.getReferenceProgress() * 100)) + " %", r, Justification::centred);
    }
    else if (ref != nullptr && ! ref->overview.empty())
    {
        const float mid = r.getCentreY();
        const int n = (int) ref->overview.size();
        g.setColour (col::purple.withAlpha (0.75f));
        for (int i = 0; i < n; ++i)
        {
            const float x = r.getX() + r.getWidth() * (float) i / (float) n;
            const float h = ref->overview[(size_t) i] * r.getHeight() * 0.45f;
            g.drawVerticalLine ((int) x, mid - h, mid + h);
        }
        const float px = r.getX() + r.getWidth() * (float) proc.getReferencePosition();
        g.setColour (proc.isReferenceListening() ? col::text : col::textDim);
        g.fillRect (px - 1.0f, r.getY(), 2.0f, r.getHeight());
    }
    else
    {
        g.setColour (col::textDim); g.setFont (font (11.5f));
        g.drawText (u ("Glisse un morceau de référence ici (WAV, AIFF, FLAC, MP3, M4A)"), r, Justification::centred);
    }

    if (dragHover)
    {
        g.setColour (col::purple); g.drawRoundedRectangle (r.reduced (1.0f), 4.0f, 2.0f);
    }
}

//==============================================================================
MasterEditor::MasterEditor (MasterProcessor& p) : AudioProcessorEditor (&p), proc (p)
{
    applyPalette (uiSettings().getIntValue ("palette", 0));
    look.refresh();
    setLookAndFeel (&look);
    auto& vts = proc.apvts;

    for (auto* z : { &statusZone, &loudZone, &tracksZone }) addAndMakeVisible (z);
    statusZone.setTooltip (u ("État de l'Assistant et cible de la sortie choisie (volume en LUFS et plafond de crête en dBTP)."));
    loudZone.setTooltip (u ("Mesures de volume de ta sortie. LUFS intégré = volume moyen perçu depuis le dernier RESET. Les pastilles vertes indiquent que la sortie est conforme."));
    tracksZone.setTooltip (u ("Les pistes équipées de MixPilot Track. Pastille verte = analysée et corrigée. À droite : le gain appliqué à la piste."));
    refInfoZone.setTooltip (u ("Infos de la référence : volume intégré (LUFS), crête (dBTP), plage dynamique (LRA) et durée."));
    corrZone.setTooltip (u ("Choisis ce que vise l'Assistant (style ou référence) et qui corrige le mix (les pistes, le Master, ou les deux)."));

    // --- En-tête -------------------------------------------------------------
    for (int i = 0; i < mp::NumGenres; ++i)  genreBox.addItem  (u (mp::genreProfile (i).name), i + 1);
    for (int i = 0; i < mp::NumOutputs; ++i) outputBox.addItem (u (mp::outputProfile (i).name), i + 1);
    addAndMakeVisible (genreBox); addAndMakeVisible (outputBox);
    comboAtt.push_back (std::make_unique<CA> (vts, "genre",  genreBox));
    comboAtt.push_back (std::make_unique<CA> (vts, "output", outputBox));
    genreBox.setTooltip (u ("Style musical : définit l'équilibre visé, la densité de compression et la largeur. Les pistes reliées suivent ce choix."));
    outputBox.setTooltip (u ("Où sera diffusé le morceau : fixe le volume final (LUFS) et le plafond de crête. Ex. Spotify -14 LUFS, club -8 LUFS."));

    presetBox.setTextWhenNothingSelected ("Preset");
    presetBox.addItemList ({ "Neutre", u ("Punch & Clarté"), "Chaleur analogique", u ("Large & aéré"), u ("Basses contrôlées"), "Voix en avant", u ("Douceur acoustique") }, 1);
    presetBox.setTooltip (u ("Point de départ pour les réglages fins (dynamique, stéréo, caractère, limiteur). L'Assistant garde la main sur l'équilibre et le volume."));
    presetBox.onChange = [this] { if (presetBox.getSelectedItemIndex() >= 0) applyPreset (presetBox.getSelectedItemIndex()); };
    addAndMakeVisible (presetBox);

    amountSlider.setSliderStyle (Slider::LinearHorizontal);
    amountSlider.setTextBoxStyle (Slider::TextBoxRight, false, 44, 18);
    amountSlider.setColour (Slider::backgroundColourId, col::border);
    amountSlider.setColour (Slider::thumbColourId, col::text);
    amountSlider.setColour (Slider::textBoxOutlineColourId, Colours::transparentBlack);
    setRole (amountSlider, 0);
    amountSlider.setTooltip (u ("Dose de correction de l'Assistant : 0 % = aucune, 100 % = complète. 70 à 85 % sonne naturel."));
    addAndMakeVisible (amountSlider);
    sliderAtt.push_back (std::make_unique<SA> (vts, "amount", amountSlider));

    assistantBtn.setClickingTogglesState (false);
    setRole (assistantBtn, 0);
    assistantBtn.setTooltip (u ("Lance l'analyse complète (30 à 40 s) pendant le passage le plus fort : les pistes se corrigent, puis le Master cale l'équilibre et le volume."));
    assistantBtn.onClick = [this]
    {
        const auto ph = proc.getPhase();
        if (ph == MasterProcessor::Phase::WaitTracks || ph == MasterProcessor::Phase::Listening || ph == MasterProcessor::Phase::Verifying) proc.cancelAssistant();
        else proc.startAssistant();
    };
    addAndMakeVisible (assistantBtn);

    stylePower (compareBtn); setRole (compareBtn, 5);
    compareBtn.setTooltip (u ("A/B : écoute le son d'origine au même volume que le son traité, pour juger honnêtement."));
    compareBtn.onClick = [this] { proc.setCompare (compareBtn.getToggleState()); };
    addAndMakeVisible (compareBtn);

    stylePower (bypassBtn); setRole (bypassBtn, 6);
    bypassBtn.setTooltip (u ("Coupe tout le traitement du Master."));
    addAndMakeVisible (bypassBtn);
    buttonAtt.push_back (std::make_unique<BA> (vts, "bypass", bypassBtn));

    styleHelpButton (helpBtn);
    helpBtn.onClick = [this] { help->setVisible (true); help->toFront (true); };
    addAndMakeVisible (helpBtn);

    resetLufsBtn.setTooltip (u ("Remet à zéro la mesure du volume intégré (pour mesurer un nouveau passage)."));
    resetLufsBtn.onClick = [this] { proc.outMeter.resetIntegrated(); };
    addAndMakeVisible (resetLufsBtn);
    addAndMakeVisible (tipsBar);

    // libellés accentués (les littéraux du .h ne sont pas lus en UTF-8)
    imageOn.setButtonText (u ("STÉRÉO ACTIVE")); autoRel.setButtonText (u ("RELÂCHE AUTO"));

    // --- Rail de modules + affichage ---------------------------------------
    const char* railNames[] = { "Équilibre", "Dynamique", "Stéréo", "Caractère", "Volume final", "Référence" };
    const int railRoles[] = { 1, 2, 3, 4, 8, 7 };
    for (int i = 0; i < NumPages; ++i)
    {
        rail[i].setButtonText (u (railNames[i]));
        rail[i].getProperties().set ("rail", true);
        setRole (rail[i], railRoles[i]);
        rail[i].setRadioGroupId (77);
        rail[i].setClickingTogglesState (true);
        rail[i].onClick = [this, i] { showPage (i); };
        addAndMakeVisible (rail[i]);
    }
    vizBox.addItemList (DynViz::modeNames(), 1);
    vizBox.setTooltip (u ("Visualisation de la dynamique : Histo, Histo 3D, Grains, Oscilloscope ou Onde de choc."));
    vizBox.onChange = [this] { const int m = vizBox.getSelectedItemIndex(); for (auto* v : { &dynViz, &imgViz, &charViz, &maxViz }) v->mode = m; uiSettings().setValue ("viz", m); };
    for (int i = 0; i < numPalettes; ++i) paletteBox.addItem (u (palette (i).name), i + 1);
    paletteBox.setTooltip (u ("Couleurs de l'interface (commun à Master et Track)."));
    paletteBox.onChange = [this] { setPalette (paletteBox.getSelectedItemIndex()); };
    addAndMakeVisible (vizBox); addAndMakeVisible (paletteBox);

    // --- Page Équilibre -------------------------------------------------------
    spectrum.fftSize = mp::SpectrumAnalyzer::fftSize;
    spectrum.eqCurve = [this] (float f) { return proc.eqResponseDb (f); };
    spectrum.showTarget = true;
    spectrum.caption = u ("ENTRÉE (gris) · SORTIE · CIBLE (pointillés) · RÉFÉRENCE (violet) · CORRECTION + EQ DYNAMIQUE (vert)");
    spectrum.setTooltip (u ("Spectre du mix. Gris = entrée, couleur = sortie, pointillés = cible visée, violet = référence, vert = correction d'EQ (statique + dynamique)."));
    addAndMakeVisible (spectrum); pageComps[PEq].push_back (&spectrum);
    addToggle (eqOn, "eqOn", u ("Active/désactive l'EQ du Master (statique et dynamique)."), 1, PEq);
    for (int i = 0; i <= mp::kBands; ++i)
    {
        auto& s = eqSliders[i];
        s.setSliderStyle (Slider::LinearVertical);
        s.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
        setRole (s, i == mp::kBands ? 5 : 1);
        s.setPopupDisplayEnabled (true, true, this);
        s.setTooltip (i == mp::kBands ? u ("AIR : adoucit les aigus extrêmes (au-dessus de 12 kHz). Utile pour le vinyle ou un mix agressif.")
                                      : u ("Bande ") + eqLabels[i] + u (" Hz. Monte (+) ou baisse (−) cette zone de fréquences sur tout le mix. Double-clic : 0 dB."));
        addAndMakeVisible (s); pageComps[PEq].push_back (&s);
        sliderAtt.push_back (std::make_unique<SA> (vts, i < mp::kBands ? "eq" + String (i) : String ("highTame"), s));
        s.setDoubleClickReturnValue (true, 0.0);
    }
    for (int k = 0; k < 2; ++k)
    {
        const String id = "deq" + String (k);
        deqOn[k].setButtonText (u ("DYN ") + String (k + 1));
        addToggle (deqOn[k], (id + "On").toRawUTF8(), u ("Active la bande d'EQ dynamique ") + String (k + 1) + ".", 2, PEq);
        addKnob (deqFreq[k], (id + "Freq").toRawUTF8(), u ("FRÉQ."), u ("Centre de la bande dynamique."), 2, PEq);
        addKnob (deqGain[k], (id + "Gain").toRawUTF8(), "GAIN MAX", u ("Correction maximale, atteinte quand la zone dépasse le seuil de 6 dB. Négatif = calmer, positif = faire ressortir."), 2, PEq);
        addKnob (deqThr[k],  (id + "Thr").toRawUTF8(),  "SEUIL", u ("Niveau de la zone à partir duquel la bande commence à corriger."), 2, PEq);
        addKnob (deqQ[k],    (id + "Q").toRawUTF8(),    "LARGEUR", u ("Largeur de la bande : petit = large, grand = très précis (résonance)."), 2, PEq);
        addChoice (deqZone[k], (id + "Zone").toRawUTF8(), "ZONE", u ("Stéréo = tout le signal, Centre = ce qui est au milieu (voix, kick, basse), Côtés = ce qui est sur les côtés."), PEq);
    }

    // --- Page Dynamique -------------------------------------------------------
    dynViz.setChannels ({ "GRAVES", u ("BAS-MÉDIUMS"), u ("HAUTS-MÉDIUMS"), "AIGUS" }, { 1, 2, 3, 4 });
    dynViz.setTooltip (u ("Réduction de gain de chaque bande, en direct. Plus la bande compresse, plus ça bouge."));
    addAndMakeVisible (dynViz); pageComps[PDyn].push_back (&dynViz);
    addToggle (dynOn, "dynOn", u ("Active/désactive la compression 4 bandes."), 2, PDyn);
    addKnob (glue,   "glue",   "GLUE", u ("Quantité globale de compression : soude le mix. Plus haut = plus dense, mais moins de punch."), 2, PDyn);
    addKnob (dynMix, "dynMix", u ("MÉLANGE"), u ("100 % = compression pleine. En dessous, le son d'origine est mélangé (compression parallèle) : plus de punch."), 2, PDyn);
    for (int k = 0; k < 3; ++k)
        addKnob (xover[k], ("xover" + String (k + 1)).toRawUTF8(), k == 0 ? u ("SÉP. 1") : (k == 1 ? u ("SÉP. 2") : u ("SÉP. 3")),
                 u ("Fréquence qui sépare deux bandes de compression."), k + 1, PDyn);
    const char* bn[] = { "GRAVES", "BAS-MÉD.", "HAUTS-MÉD.", "AIGUS" };
    for (int b = 0; b < 4; ++b)
    {
        bandBtn[b].setButtonText (u (bn[b]));
        bandBtn[b].setRadioGroupId (78); bandBtn[b].setClickingTogglesState (true); setRole (bandBtn[b], b + 1);
        bandBtn[b].setTooltip (u ("Choisis la bande à régler finement."));
        bandBtn[b].onClick = [this, b] { selectBand (b); };
        addAndMakeVisible (bandBtn[b]); pageComps[PDyn].push_back (&bandBtn[b]);
        const String sb (b);
        addKnob (bandThr[b],   ("thr" + sb).toRawUTF8(),   "SEUIL",   u ("Décale le seuil de la bande : négatif = compresse plus tôt."), b + 1, PDyn);
        addKnob (bandForce[b], ("force" + sb).toRawUTF8(), "FORCE",   u ("Plus (> 100 %) ou moins (< 100 %) de compression que l'automatique."), b + 1, PDyn);
        addKnob (bandAtt[b],   ("att" + sb).toRawUTF8(),   "ATTAQUE", u ("Vitesse de réaction. Court = maîtrise les attaques ; long = laisse passer le punch."), b + 1, PDyn);
        addKnob (bandRel[b],   ("rel" + sb).toRawUTF8(),   u ("RELÂCHE"), u ("Vitesse de retour. Court = plus vivant ; long = plus stable."), b + 1, PDyn);
    }

    // --- Page Stéréo ----------------------------------------------------------
    imgViz.setChannels ({ "GRAVES", u ("MÉDIUMS"), "AIGUS" }, { 1, 2, 3 });
    imgViz.setTooltip (u ("Largeur stéréo de chaque zone (le centre de l'échelle = inchangé)."));
    addAndMakeVisible (imgViz); pageComps[PImg].push_back (&imgViz);
    addToggle (imageOn, "imageOn", u ("Active/désactive le traitement stéréo."), 3, PImg);
    addKnob (width,    "width",    "LARGEUR", u ("Élargit (> 100 %) ou resserre (< 100 %) toute la stéréo."), 3, PImg);
    addKnob (monoBass, "monoBass", "BASSES MONO", u ("Met en mono tout ce qui est sous cette fréquence. Club : 120 Hz, vinyle : 150 Hz."), 3, PImg);
    const char* wn[] = { "widthLow", "widthMid", "widthHigh" };
    const char* wt[] = { "GRAVES", "MÉDIUMS", "AIGUS" };
    for (int k = 0; k < 3; ++k) addKnob (widthBand[k], wn[k], u (wt[k]), u ("Largeur de cette zone (séparations à 250 Hz et 4 kHz)."), k + 1, PImg);

    // --- Page Caractère -------------------------------------------------------
    charViz.setChannels ({ "GRAVES", u ("MÉDIUMS"), "AIGUS" }, { 1, 2, 3 });
    charViz.setTooltip (u ("Quantité de saturation de chaque zone."));
    addAndMakeVisible (charViz); pageComps[PChar].push_back (&charViz);
    addKnob (warmth, "warmth", "CHALEUR", u ("Quantité de saturation : densité et rondeur. Trop haut, le son peut devenir terne."), 4, PChar);
    addChoice (satType, "satType", "TYPE", u ("Douce (neutre), Bande (arrondi progressif), Lampe (harmoniques paires, plus chaud)."), PChar);
    const char* sn[] = { "satLow", "satMid", "satHigh" };
    for (int k = 0; k < 3; ++k) addKnob (satBand[k], sn[k], u (wt[k]), u ("Saturation de cette zone (100 % = comme la Chaleur)."), k + 1, PChar);
    addChoice (osQuality, "osQuality", u ("QUALITÉ"), u ("Suréchantillonnage de la saturation et du clip : Haute (x8) = le plus propre, Éco (x2) = plus léger pour l'ordinateur."), PChar);

    // --- Page Volume final ----------------------------------------------------
    maxViz.setChannels ({ "LIMITEUR", "VOLUME" }, { 8, 0 });
    maxViz.setTooltip (u ("À gauche : réduction du limiteur. À droite : volume court terme par rapport à la cible."));
    addAndMakeVisible (maxViz); pageComps[PMax].push_back (&maxViz);
    addToggle (maxOn, "maxOn", u ("Active/désactive le volume final (Push + clip + limiteur true peak). Désactivé, le volume n'est plus calé sur la sortie."), 8, PMax);
    addKnob (push,     "push",    "PUSH",     u ("Gain envoyé dans le limiteur : fait monter le volume final (réglé par l'Assistant)."), 8, PMax);
    addKnob (clipKnob, "clip",    "CLIP",     u ("Arrondit les pointes très brèves avant le limiteur. Plus de volume sans pompage ; trop haut, le son durcit."), 5, PMax);
    addKnob (ceiling,  "ceiling", "PLAFOND",  u ("Crête maximale (true peak). -1 dBTP pour le streaming, -0,3 dBTP pour club/CD."), 6, PMax);
    addKnob (release,  "release", u ("RELÂCHEMENT"), u ("Vitesse de récupération du limiteur. Court = plus fort mais plus agressif."), 8, PMax);
    addChoice (limMode, "limMode", "MODE", u ("Transparent (neutre), Punch (attaques franches), Chaud (plus rond)."), PMax);
    addToggle (autoRel, "autoRel", u ("Relâchement automatique : rapide après une crête isolée, lent quand le limiteur travaille en continu."), 8, PMax);
    addChoice (ditherBox, "dither", "DITHER", u ("Seulement pour un export en 16 ou 24 bits, avec le dither de ton logiciel désactivé."), PMax);
    addToggle (noiseShape, "noiseShape", u ("Repousse le bruit du dither vers les aigus, où l'oreille l'entend moins."), 8, PMax);

    // --- Page Référence -------------------------------------------------------
    for (auto* z : { &refInfoZone, &corrZone }) { addAndMakeVisible (z); pageComps[PRef].push_back (z); }
    loadRefBtn.setButtonText ("CHARGER");
    loadRefBtn.setTooltip (u ("Choisis un morceau de référence (WAV, AIFF, FLAC, MP3, M4A). Tu peux aussi le glisser sur la forme d'onde."));
    loadRefBtn.onClick = [this] { chooseReferenceFile(); };
    clearRefBtn.setTooltip (u ("Retire la référence."));
    clearRefBtn.onClick = [this] { proc.clearReference(); };
    listenRefBtn.setButtonText (u ("ÉCOUTER RÉF."));
    stylePower (listenRefBtn); setRole (listenRefBtn, 7);
    listenRefBtn.setTooltip (u ("Remplace ta sortie par la référence pour comparer. Reclique pour revenir à ton mix."));
    listenRefBtn.onClick = [this] { proc.setReferenceListening (listenRefBtn.getToggleState()); };
    matchRefBtn.setButtonText (u ("VOL. ÉGAL"));
    stylePower (matchRefBtn); setRole (matchRefBtn, 7);
    matchRefBtn.setToggleState (proc.isReferenceMatched(), dontSendNotification);
    matchRefBtn.setTooltip (u ("Joue la référence au même volume que ton mix : tu compares le son, pas le volume."));
    matchRefBtn.onClick = [this] { proc.setReferenceMatch (matchRefBtn.getToggleState()); };
    waveform.setTooltip (u ("Forme d'onde de la référence. Clique pour te placer. Glisse un fichier ici pour en charger un autre."));
    targetBox.addItem ("Style", 1);
    targetBox.addItem (u ("Référence"), 2);
    targetBox.setTooltip (u ("Ce que vise l'Assistant : l'équilibre type du STYLE, ou celui de ta RÉFÉRENCE (spectre et largeur)."));
    comboAtt.push_back (std::make_unique<CA> (vts, "target", targetBox));
    refLevelBtn.setButtonText (u ("VOL. RÉF."));
    stylePower (refLevelBtn); setRole (refLevelBtn, 7);
    refLevelBtn.setTooltip (u ("Vise aussi le volume de la référence (au lieu de celui de la sortie). Les crêtes restent sous le plafond de la sortie."));
    buttonAtt.push_back (std::make_unique<BA> (vts, "refLevel", refLevelBtn));
    shareSlider.setSliderStyle (Slider::LinearHorizontal);
    shareSlider.setTextBoxStyle (Slider::NoTextBox, false, 0, 0);
    shareSlider.setColour (Slider::thumbColourId, col::text);
    setRole (shareSlider, 7);
    shareSlider.setPopupDisplayEnabled (true, true, this);
    shareSlider.setTooltip (u ("RÉPARTITION : qui corrige l'équilibre du mix. À gauche, les pistes responsables se corrigent elles-mêmes (plus naturel). À droite, l'EQ du Master corrige tout d'un bloc. Au milieu : moitié-moitié."));
    sliderAtt.push_back (std::make_unique<SA> (vts, "masterShare", shareSlider));
    shareSlider.setDoubleClickReturnValue (true, 0.5);
    for (auto* c : std::initializer_list<Component*> { &loadRefBtn, &clearRefBtn, &listenRefBtn, &matchRefBtn, &waveform, &targetBox, &refLevelBtn, &shareSlider })
    { addAndMakeVisible (c); pageComps[PRef].push_back (c); }

    help = std::make_unique<HelpOverlay> (u ("Guide de MixPilot Master"), masterHelp());
    addChildComponent (*help);

    reviewBtn.setButtonText (u ("RÉVISION DU MIX"));
    setRole (reviewBtn, 0);
    reviewBtn.setTooltip (u ("Bilan complet du mix : chaque piste (niveau, saturation, détection), les conflits entre pistes, et le mix global (volume, crêtes, équilibre, stéréo, compression), avec une note et quoi faire."));
    reviewBtn.onClick = [this] { review->setReview (proc.buildReview()); review->setVisible (true); review->toFront (true); };
    addAndMakeVisible (reviewBtn);
    review = std::make_unique<ReviewOverlay>();
    addChildComponent (*review);

    vizBox.setSelectedItemIndex (uiSettings().getIntValue ("viz", DynViz::Grains), sendNotification);
    paletteBox.setSelectedItemIndex (uiSettings().getIntValue ("palette", 0), dontSendNotification);
    setSize (1200, 780);
    rail[PEq].setToggleState (true, dontSendNotification);
    showPage (PEq);
    selectBand (0);
    startTimerHz (30);
}

MasterEditor::~MasterEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void MasterEditor::addKnob (Slider& s, const char* id, const String& title, const String& tip, int role, int pg)
{
    setupKnob (s, role);
    s.setTooltip (tip);
    addAndMakeVisible (s);
    pageComps[pg].push_back (&s);
    titles.push_back ({ &s, title });
    sliderAtt.push_back (std::make_unique<SA> (proc.apvts, id, s));
}

void MasterEditor::addToggle (TextButton& b, const char* id, const String& tip, int role, int pg)
{
    stylePower (b); setRole (b, role);
    b.setTooltip (tip);
    addAndMakeVisible (b);
    pageComps[pg].push_back (&b);
    buttonAtt.push_back (std::make_unique<BA> (proc.apvts, id, b));
}

void MasterEditor::addChoice (ComboBox& c, const char* id, const String& title, const String& tip, int pg)
{
    if (auto* p = dynamic_cast<AudioParameterChoice*> (proc.apvts.getParameter (id))) c.addItemList (p->choices, 1);
    c.setTooltip (tip);
    addAndMakeVisible (c);
    pageComps[pg].push_back (&c);
    titles.push_back ({ &c, title });
    comboAtt.push_back (std::make_unique<CA> (proc.apvts, id, c));
}

void MasterEditor::showPage (int p)
{
    page = p;
    for (int i = 0; i < NumPages; ++i)
        for (auto* c : pageComps[i]) c->setVisible (i == p);
    if (p == PDyn) selectBand (band);
    repaint();
}

void MasterEditor::selectBand (int b)
{
    band = b;
    bandBtn[b].setToggleState (true, dontSendNotification);
    for (int k = 0; k < 4; ++k)
        for (auto* s : { &bandThr[k], &bandForce[k], &bandAtt[k], &bandRel[k] }) s->setVisible (page == PDyn && k == b);
    repaint();
}

void MasterEditor::setPalette (int i)
{
    uiSettings().setValue ("palette", i);
    applyPalette (i);
    look.refresh();
    sendLookAndFeelChange();
    repaint();
}

// Presets maison : uniquement les réglages fins (l'Assistant garde l'équilibre et le volume)
void MasterEditor::applyPreset (int idx)
{
    static const char* fine[] = { "xover1", "xover2", "xover3", "dynMix", "widthLow", "widthMid", "widthHigh", "satType", "satLow", "satMid", "satHigh",
                                  "limMode", "autoRel", "deq0On", "deq0Freq", "deq0Gain", "deq0Thr", "deq0Q", "deq0Zone",
                                  "deq1On", "deq1Freq", "deq1Gain", "deq1Thr", "deq1Q", "deq1Zone" };
    auto set = [this] (const String& id, float v) { if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->convertTo0to1 (v)); };
    for (auto* id : fine) if (auto* p = proc.apvts.getParameter (id)) p->setValueNotifyingHost (p->getDefaultValue());
    for (int b = 0; b < 4; ++b)
        for (auto* pre : { "thr", "force", "att", "rel" })
            if (auto* p = proc.apvts.getParameter (pre + String (b))) p->setValueNotifyingHost (p->getDefaultValue());

    switch (idx)
    {
        case 1: set ("limMode", 1); set ("force0", 1.3f); set ("att0", 25); set ("widthHigh", 1.15f); set ("satMid", 1.2f); break;           // Punch & Clarté
        case 2: set ("satType", 2); set ("limMode", 2); set ("satHigh", 0.6f); set ("satLow", 1.3f); set ("autoRel", 1); break;            // Chaleur analogique
        case 3: set ("widthMid", 1.15f); set ("widthHigh", 1.3f); set ("widthLow", 0.8f); break;                                           // Large & aéré
        case 4: set ("force0", 1.6f); set ("att0", 15); set ("deq0On", 1); set ("deq0Freq", 90); set ("deq0Gain", -3); set ("deq0Zone", 1); break; // Basses contrôlées
        case 5: set ("deq1On", 1); set ("deq1Freq", 6500); set ("deq1Gain", -3); set ("deq1Thr", -35); set ("deq1Q", 2.5f); set ("deq1Zone", 1);
                set ("deq0On", 1); set ("deq0Freq", 300); set ("deq0Gain", -2); set ("deq0Zone", 2); break;                                // Voix en avant
        case 6: set ("dynMix", 0.6f); set ("autoRel", 1); set ("satType", 1); set ("force3", 0.7f); break;                                 // Douceur acoustique
        default: break;                                                                                                                       // Neutre
    }
}

void MasterEditor::chooseReferenceFile()
{
    chooser = std::make_unique<FileChooser> (u ("Choisis un morceau de référence"), File::getSpecialLocation (File::userMusicDirectory),
                                             "*.wav;*.aif;*.aiff;*.flac;*.mp3;*.m4a;*.ogg");
    chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles,
                          [this] (const FileChooser& fc)
                          {
                              const auto f = fc.getResult();
                              if (f.existsAsFile()) proc.loadReference (f);
                          });
}

bool MasterEditor::isInterestedInFileDrag (const StringArray& files)
{
    for (auto& f : files)
        if (File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;m4a;ogg")) return true;
    return false;
}

void MasterEditor::filesDropped (const StringArray& files, int, int)
{
    waveform.dragHover = false;
    for (auto& f : files)
        if (File (f).hasFileExtension ("wav;aif;aiff;flac;mp3;m4a;ogg")) { proc.loadReference (File (f)); break; }
    repaint();
}

//==============================================================================
void MasterEditor::timerCallback()
{
    auto ref = proc.getReference();
    if (page == PEq)
    {
        spectrum.specIn  = proc.inAnalyzer.getDisplayDb();
        spectrum.specOut = proc.outAnalyzer.getDisplayDb();
        spectrum.sampleRate = proc.getCurrentSampleRate();
        spectrum.showRef = ref != nullptr;
        if (ref != nullptr) spectrum.refBands = ref->learn.bandsDb;
        spectrum.target = proc.referenceIsTarget() ? ref->learn.bandsDb
                                                   : mp::genreProfile ((int) proc.apvts.getRawParameterValue ("genre")->load()).masterCurve;
        spectrum.repaint();
    }

    shortTerm  = proc.outMeter.getShortTerm();
    integrated = proc.outMeter.getIntegrated();
    const float tp = proc.truePeak.takeDb();
    truePeakDb = tp;
    tpHold = tp > tpHold ? tp : tpHold - 0.05f;
    glueGr = proc.glueGrDb.load();
    limGr  = jmax (proc.getLimiterGr(), limGr * 0.85f);
    tracks = proc.getTracks();
    tipsBar.setTips (proc.getTips());
    if (review->isVisible() && ++reviewTick % 15 == 0) review->setReview (proc.buildReview());   // mise à jour 2x/s

    auto pv = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
    auto pct = [] (float v) { return String (roundToInt (v * 100)) + " %"; };
    auto grTxt = [] (float gr) { return (gr >= 0.05f ? "-" : "") + String (gr, 1) + " dB"; };
    if (page == PDyn)
    {
        for (int b = 0; b < 4; ++b) { const float gr = proc.bandGrDb[b].load(); dynViz.setValue (b, gr / 8.0f, grTxt (gr)); }
        dynViz.tick();
    }
    if (page == PImg)
    {
        const float w = pv ("width");
        const float wb[] = { pv ("widthLow"), pv ("widthMid"), pv ("widthHigh") };
        for (int k = 0; k < 3; ++k) imgViz.setValue (k, w * wb[k] * 0.5f, pct (w * wb[k]));
        imgViz.tick();
    }
    if (page == PChar)
    {
        const float wm = pv ("warmth");
        const float sb[] = { pv ("satLow"), pv ("satMid"), pv ("satHigh") };
        for (int k = 0; k < 3; ++k) charViz.setValue (k, wm * sb[k], pct (wm * sb[k]));
        charViz.tick();
    }
    if (page == PMax)
    {
        maxViz.setValue (0, limGr / 6.0f, grTxt (limGr));
        maxViz.setValue (1, (shortTerm + 30.0f) / 30.0f, shortTerm > -69 ? String (shortTerm, 1) + " LUFS" : String ("--"));
        maxViz.tick();
    }

    const auto ph = proc.getPhase();
    const bool busy = ph == MasterProcessor::Phase::WaitTracks || ph == MasterProcessor::Phase::Listening || ph == MasterProcessor::Phase::Verifying || ph == MasterProcessor::Phase::Settling;
    assistantBtn.setButtonText (busy ? "STOP" : "ASSISTANT");
    assistantBtn.setToggleState (busy, dontSendNotification);
    if (compareBtn.getToggleState() != proc.isComparing()) compareBtn.setToggleState (proc.isComparing(), dontSendNotification);
    if (listenRefBtn.getToggleState() != proc.isReferenceListening()) listenRefBtn.setToggleState (proc.isReferenceListening(), dontSendNotification);

    // pastille du rail = module actif
    const char* onIds[] = { "eqOn", "dynOn", "imageOn", nullptr, "maxOn", nullptr };
    for (int i = 0; i < NumPages; ++i)
    {
        const bool active = onIds[i] == nullptr ? (i != PRef || ref != nullptr) : pv (onIds[i]) > 0.5f;
        if ((bool) rail[i].getProperties().getWithDefault ("active", true) != active) { rail[i].getProperties().set ("active", active); rail[i].repaint(); }
    }

    const bool hasRef = ref != nullptr;
    listenRefBtn.setEnabled (hasRef); matchRefBtn.setEnabled (hasRef); clearRefBtn.setEnabled (hasRef || proc.isLoadingReference());
    refLevelBtn.setEnabled (hasRef);

    repaint (statusArea); repaint (loudArea); repaint (tracksArea);
    if (page == PRef) { repaint (refArea); repaint (corrArea); waveform.repaint(); }
}

//==============================================================================
void MasterEditor::paint (Graphics& g)
{
    g.setGradientFill (ColourGradient (col::panel, 0, 0, col::bg, (float) getWidth() * 0.4f, (float) getHeight() * 0.6f, false));
    g.fillAll();

    // En-tête
    g.setColour (col::border);
    g.drawHorizontalLine (60, 0, (float) getWidth());
    g.setFont (font (21.0f, true));
    g.setColour (col::text);
    g.drawText ("MIX", 18, 14, 50, 32, Justification::centredLeft);
    g.setColour (col::accent.withAlpha (0.3f));
    g.drawText ("PILOT", 60, 15, 80, 32, Justification::centredLeft);
    g.setColour (col::accent);
    g.drawText ("PILOT", 59, 14, 80, 32, Justification::centredLeft);
    g.setFont (font (11.0f)); g.setColour (col::textDim);
    g.drawText ("MASTER", 134, 14, 60, 32, Justification::centredLeft);

    g.setFont (font (9.5f, true)); g.setColour (col::textDim);
    g.drawText ("STYLE",   genreBox.getX(),     3, 100, 12, Justification::left);
    g.drawText ("SORTIE",  outputBox.getX(),    3, 100, 12, Justification::left);
    g.drawText ("PRESET",  presetBox.getX(),    3, 100, 12, Justification::left);
    g.drawText (u ("INTENSITÉ"), amountSlider.getX(), 3, 100, 12, Justification::left);

    // Rail
    g.setFont (font (10.0f, true)); g.setColour (col::textDim);
    g.drawText (u ("CHAÎNE"), railArea.getX() + 6, railArea.getY(), 100, 14, Justification::left);
    g.drawText ("VISUALISATION", vizBox.getX(), vizBox.getY() - 16, 140, 14, Justification::left);
    g.drawText ("COULEURS", paletteBox.getX(), paletteBox.getY() - 16, 140, 14, Justification::left);
    g.setColour (col::border); g.drawVerticalLine (railArea.getRight() + 6, 68, (float) getHeight() - 14);

    // Barre d'état
    {
        auto r = statusArea;
        g.setColour (col::panel); g.fillRoundedRectangle (r.toFloat(), 6);
        const auto ph = proc.getPhase();
        const float prog = proc.getPhaseProgress();
        if (prog > 0 && prog < 1)
        {
            g.setColour (col::accent.withAlpha (0.18f));
            g.fillRoundedRectangle (r.toFloat().withWidth ((float) r.getWidth() * prog), 6);
        }
        const auto& op = mp::outputProfile ((int) proc.apvts.getRawParameterValue ("output")->load());
        g.setColour (ph == MasterProcessor::Phase::NoSignal ? col::warn : (ph == MasterProcessor::Phase::Done ? col::good : col::text));
        g.setFont (font (12.5f, true));
        g.drawText (proc.getStatusText(), r.reduced (12, 0), Justification::centredLeft);
        g.setColour (col::textDim); g.setFont (font (12.0f));
        const float defT = mp::outputLufs ((int) proc.apvts.getRawParameterValue ("output")->load(), (int) proc.apvts.getRawParameterValue ("genre")->load());
        g.drawText (u ("Cible : ") + String (proc.hasLearned() ? proc.getTargetLufs() : defT, 1) + " LUFS  |  " + String (op.ceilingDb, 1) + " dBTP"
                    + (op.monoBassHz > 0 ? u ("  |  basses mono < ") + String ((int) op.monoBassHz) + " Hz" : String()),
                    r.reduced (12, 0), Justification::centredRight);
    }

    // Titre de la page + panneau de réglages
    const char* pageTitle[] = { "ÉQUILIBRE", "DYNAMIQUE · 4 BANDES", "STÉRÉO", "CARACTÈRE", "VOLUME FINAL", "RÉFÉRENCE" };
    const char* pageSub[] = { "EQ du mix (réglé par l'Assistant) et 2 bandes dynamiques qui ne corrigent que lorsque c'est nécessaire.",
                              "Compression en 4 bandes. Glue = quantité globale, puis chaque bande s'affine.",
                              "Largeur globale et par zone, basses en mono.",
                              "Saturation par zone et qualité du suréchantillonnage.",
                              "Push, clip, limiteur true peak et dither.",
                              "Morceau de référence et répartition de la correction entre pistes et Master." };
    const int railRole[] = { 1, 2, 3, 4, 8, 7 };
    g.setFont (font (15.0f, true)); g.setColour (roleColour (railRole[page]));
    g.drawText (u (pageTitle[page]), topArea.getX(), topArea.getY() - 26, 300, 18, Justification::left);
    g.setFont (font (11.5f)); g.setColour (col::textDim);
    g.drawText (u (pageSub[page]), topArea.getX() + 230, topArea.getY() - 26, topArea.getWidth() - 230, 18, Justification::right);
    if (page != PRef) drawPanel (g, ctrlArea);

    if (page == PEq)
    {
        g.setFont (font (9.5f, true));
        for (int i = 0; i <= mp::kBands; ++i)
        {
            g.setColour (i == mp::kBands ? col::warn : col::textDim);
            auto sb = eqSliders[i].getBounds();
            g.drawText (eqLabels[i], sb.getX() - 6, sb.getBottom() + 2, sb.getWidth() + 12, 12, Justification::centred);
        }
        g.setColour (col::border); g.drawVerticalLine (eqSliders[mp::kBands].getRight() + 14, (float) ctrlArea.getY() + 12, (float) ctrlArea.getBottom() - 12);
    }
    if (page == PDyn)
    {
        g.setColour (col::border); g.drawVerticalLine (xover[2].getRight() + 10, (float) ctrlArea.getY() + 12, (float) ctrlArea.getBottom() - 12);
    }

    for (auto& [c, t] : titles)
        if (c->isVisible())
        {
            g.setColour (col::textDim); g.setFont (font (9.5f, true));
            g.drawText (t, c->getX() - 12, c->getY() - 14, c->getWidth() + 24, 12, Justification::centred);
        }

    drawLoudnessPanel (g, loudArea);
    drawTrackPanel (g, tracksArea);
    if (page == PRef) { drawReferencePanel (g, refArea); drawCorrectionPanel (g, corrArea); }
}

void MasterEditor::drawReferencePanel (Graphics& g, Rectangle<int> area)
{
    drawPanel (g, area);
    auto r = area.reduced (12, 8);
    auto info = r.removeFromLeft (190);
    drawSectionTitle (g, info.removeFromTop (16), u ("RÉFÉRENCE"));

    auto ref = proc.getReference();
    g.setFont (font (12.5f, true));
    if (ref != nullptr)
    {
        g.setColour (col::purple);
        g.drawText (ref->name, info.removeFromTop (20), Justification::centredLeft, true);
        g.setFont (font (11.0f)); g.setColour (col::textDim);
        const int mins = (int) (ref->durationSec / 60), secs = (int) ref->durationSec % 60;
        g.drawText (String (ref->lufs, 1) + " LUFS · " + String (ref->truePeakDb, 1) + " dBTP", info.removeFromTop (15), Justification::centredLeft);
        g.drawText ("LRA " + String (ref->lra, 1) + " LU · " + String (mins) + ":" + String (secs).paddedLeft ('0', 2), info.removeFromTop (15), Justification::centredLeft);
    }
    else
    {
        const auto err = proc.getReferenceError();
        g.setColour (err.isNotEmpty() ? col::warn : col::textDim);
        g.setFont (font (11.0f));
        g.drawFittedText (err.isNotEmpty() ? err : u ("Aucune. Charge un morceau qui sonne comme tu veux."), info.removeFromTop (34), Justification::topLeft, 2);
    }
}

void MasterEditor::drawCorrectionPanel (Graphics& g, Rectangle<int> area)
{
    drawPanel (g, area);
    auto r = area.reduced (12, 8);
    auto row1 = r.removeFromTop (24);
    g.setColour (col::textDim); g.setFont (font (10.5f, true));
    g.drawText ("CIBLE", row1.removeFromLeft (44), Justification::centredLeft);

    r.removeFromTop (6);
    auto lab = r.removeFromTop (14);
    const bool masterOnly = tracks.empty() || proc.getTrackShare() <= 0.0f;
    g.setFont (font (10.0f, true));
    g.setColour (col::purple);  g.drawText ("PISTES", lab, Justification::centredLeft);
    g.setColour (col::accent);  g.drawText ("MASTER", lab, Justification::centredRight);
    g.setColour (col::textDim);
    g.setFont (font (masterOnly ? 9.0f : 10.0f, ! masterOnly));
    g.drawText (masterOnly ? (tracks.empty() ? u ("sans piste : Master seul") : u ("Master seul")) : u ("RÉPARTITION"), lab, Justification::centred);
}

void MasterEditor::drawLoudnessPanel (Graphics& g, Rectangle<int> area)
{
    drawPanel (g, area);
    auto r = area.reduced (14, 10);
    drawSectionTitle (g, r.removeFromTop (18), "LOUDNESS");

    const auto& op = mp::outputProfile ((int) proc.apvts.getRawParameterValue ("output")->load());
    const float target = proc.hasLearned() ? proc.getTargetLufs()
                                           : mp::outputLufs ((int) proc.apvts.getRawParameterValue ("output")->load(), (int) proc.apvts.getRawParameterValue ("genre")->load());
    const bool hasInt = integrated > -69.0f;
    const float diff = integrated - target;
    const bool okL = hasInt && std::abs (diff) <= 1.0f;
    const bool okTP = tpHold <= op.ceilingDb + 0.05f;

    auto big = r.removeFromTop (56);
    g.setFont (font (38.0f, true));
    g.setColour (hasInt ? (okL ? col::good : col::text) : col::textDim);
    g.drawText (hasInt ? String (integrated, 1) : String ("--.-"), big.removeFromLeft (124), Justification::centredLeft);
    g.setFont (font (11.0f, true)); g.setColour (col::textDim);
    g.drawText (u ("LUFS INTÉGRÉ"), big.removeFromTop (28), Justification::bottomLeft);
    g.drawText (hasInt ? (diff >= 0 ? "+" : "") + String (diff, 1) + " vs cible" : u ("en attente…"), big, Justification::topLeft);

    r.removeFromTop (2);
    auto row = [&] (const String& k, const String& v, Colour c)
    {
        auto line = r.removeFromTop (20);
        g.setFont (font (12.0f)); g.setColour (col::textDim);
        g.drawText (k, line, Justification::centredLeft);
        g.setFont (font (12.5f, true)); g.setColour (c);
        g.drawText (v, line, Justification::centredRight);
    };
    row ("Court terme (3 s)", shortTerm > -69 ? String (shortTerm, 1) + " LUFS" : String ("--"), col::text);
    row ("True peak (max)",   tpHold > -99 ? String (tpHold, 1) + " dBTP" : String ("--"), okTP ? col::text : col::bad);
    if (auto ref = proc.getReference())
        row (u ("Référence"), String (ref->lufs, 1) + " LUFS", col::purple);
    else
        row (u ("Réduction glue"), String (glueGr, 1) + " dB", col::text);

    r.removeFromTop (8);
    auto bar = r.removeFromTop (14).toFloat();
    g.setColour (col::panelHi); g.fillRoundedRectangle (bar, 3);
    auto xOf = [&] (float l) { return bar.getX() + bar.getWidth() * jlimit (0.0f, 1.0f, (l + 30.0f) / 30.0f); };
    if (shortTerm > -69) { g.setColour (col::accent); g.fillRoundedRectangle (bar.withRight (xOf (shortTerm)), 3); }
    g.setColour (col::warn);
    g.fillRect (xOf (target) - 1.0f, bar.getY() - 3, 2.0f, bar.getHeight() + 6);
    g.setFont (font (9.5f)); g.setColour (col::textDim);
    auto lab = r.removeFromTop (13);
    g.drawText ("-30", lab, Justification::centredLeft);
    g.drawText ("0 LUFS", lab, Justification::centredRight);

    r.removeFromTop (4);
    auto chk = [&] (bool ok, const String& t)
    {
        auto line = r.removeFromTop (19);
        g.setColour (ok ? col::good : col::textDim);
        g.fillEllipse (line.getX() + 1.0f, line.getCentreY() - 4.0f, 8.0f, 8.0f);
        g.setFont (font (12.0f)); g.setColour (ok ? col::text : col::textDim);
        g.drawText (t, line.withTrimmedLeft (16), Justification::centredLeft);
    };
    chk (okL,  "Volume conforme (" + String (target, 1) + " LUFS)");
    chk (okTP && tpHold > -99, u ("Pas de saturation (≤ ") + String (op.ceilingDb, 1) + " dBTP)");
}

void MasterEditor::drawTrackPanel (Graphics& g, Rectangle<int> area)
{
    drawPanel (g, area);
    auto r = area.reduced (14, 10);
    auto head = r.removeFromTop (18);
    drawSectionTitle (g, head, u ("PISTES RELIÉES (") + String ((int) tracks.size()) + ")");
    r.removeFromTop (6);

    if (tracks.empty())
    {
        g.setColour (col::textDim); g.setFont (font (12.0f));
        g.drawFittedText (u ("Aucune piste.\nAjoute MixPilot Track sur chaque piste (après l'instrument ou les effets) : elles apparaîtront ici."),
                          r.removeFromTop (80), Justification::topLeft, 5);
        return;
    }

    static const char* phaseTxt[] = { "-", "écoute", "réglage", "OK" };
    const int maxRows = (r.getHeight() - 34) / 22;   // place pour le bouton RÉVISION
    for (int i = 0; i < (int) tracks.size() && i < maxRows; ++i)
    {
        const auto& t = tracks[(size_t) i];
        auto line = r.removeFromTop (22);
        if (i % 2 == 0) { g.setColour (col::panelHi.withAlpha (0.6f)); g.fillRect (line); }
        line.reduce (6, 0);
        const int ph = jlimit (0, 3, t.phase);
        g.setColour (ph == 3 ? col::good : (ph == 0 ? col::textDim : col::warn));
        g.fillEllipse ((float) line.getX(), line.getCentreY() - 3.0f, 6.0f, 6.0f);
        line.removeFromLeft (12);
        g.setFont (font (11.5f, true)); g.setColour (col::text);
        g.drawText (t.name.isEmpty() ? "Piste" : t.name, line.removeFromLeft (78), Justification::centredLeft, true);
        g.setFont (font (11.0f)); g.setColour (col::textDim);
        g.drawText (t.hasProfile ? instrumentName (t.instrument) : String ("?"), line.removeFromLeft (80), Justification::centredLeft, true);
        g.setColour (ph == 3 ? col::text : col::textDim);
        g.drawText (ph == 3 ? (t.trimDb >= 0 ? "+" : "") + String (t.trimDb, 1) + " dB" : u (phaseTxt[ph]), line, Justification::centredRight);
    }
}

//==============================================================================
void MasterEditor::resized()
{
    // En-tête
    genreBox.setBounds     (206, 18, 160, 28);
    outputBox.setBounds    (372, 18, 180, 28);
    presetBox.setBounds    (558, 18, 170, 28);
    amountSlider.setBounds (734, 18, 120, 28);
    compareBtn.setBounds   (862, 16, 48, 30);
    bypassBtn.setBounds    (916, 16, 74, 30);
    assistantBtn.setBounds (996, 16, 142, 30);
    helpBtn.setBounds      (1144, 16, 38, 30);

    // Rail
    railArea = { 16, 72, 170, getHeight() - 86 };
    for (int i = 0; i < NumPages; ++i) rail[i].setBounds (railArea.getX(), railArea.getY() + 22 + i * 46, railArea.getWidth(), 40);
    paletteBox.setBounds (railArea.getX(), railArea.getBottom() - 28, railArea.getWidth(), 28);
    vizBox.setBounds     (railArea.getX(), railArea.getBottom() - 80, railArea.getWidth(), 28);

    // Colonne de droite
    const int rx = getWidth() - 16 - 250, cx = railArea.getRight() + 18, cw = rx - 12 - cx;
    statusArea = { cx, 72, getWidth() - 16 - cx, 28 };
    statusZone.setBounds (statusArea);
    tipsArea = { cx, 106, getWidth() - 16 - cx, 28 };
    tipsBar.setBounds (tipsArea);
    loudArea   = { rx, 146, 250, 258 };
    loudZone.setBounds (loudArea);
    resetLufsBtn.setBounds (loudArea.getRight() - 64, loudArea.getY() + 8, 52, 20);
    tracksArea = { rx, loudArea.getBottom() + 10, 250, getHeight() - 14 - loudArea.getBottom() - 10 };
    tracksZone.setBounds (tracksArea);
    reviewBtn.setBounds (tracksArea.getX() + 12, tracksArea.getBottom() - 34, tracksArea.getWidth() - 24, 24);

    // Centre : grand graphique + réglages
    topArea  = { cx, 172, cw, 300 };
    ctrlArea = { cx, topArea.getBottom() + 10, cw, getHeight() - 14 - topArea.getBottom() - 10 };
    for (auto* v : std::initializer_list<Component*> { &spectrum, &dynViz, &imgViz, &charViz, &maxViz }) v->setBounds (topArea);

    auto r = ctrlArea.reduced (14, 12);
    const int kw = 74, kh = 80;   // taille d'un bouton rotatif
    auto knobRow = [&] (std::initializer_list<Component*> cs, int x, int y, int gap = 8)
    {
        for (auto* c : cs) { c->setBounds (x, y, dynamic_cast<ComboBox*> (c) ? 112 : kw, dynamic_cast<ComboBox*> (c) ? 26 : kh); x += c->getWidth() + gap; }
        return x;
    };

    // Équilibre : EQ statique à gauche, EQ dynamique à droite
    eqOn.setBounds (r.getX(), r.getY(), 110, 24);
    const int sw = 25;
    for (int i = 0; i <= mp::kBands; ++i) eqSliders[i].setBounds (r.getX() + i * sw, r.getY() + 34, sw, r.getHeight() - 34 - 14);
    {
        const int x0 = r.getX() + (mp::kBands + 1) * sw + 30;
        for (int k = 0; k < 2; ++k)
        {
            const int y = r.getY() + k * (r.getHeight() / 2) + 18;
            deqOn[k].setBounds (x0, y + 18, 64, 24);
            knobRow ({ &deqFreq[k], &deqGain[k], &deqThr[k], &deqQ[k] }, x0 + 74, y);
            deqZone[k].setBounds (x0 - 6, y + 56, 76, 24);
        }
    }

    // Dynamique : globaux à gauche, bande choisie à droite
    dynOn.setBounds (r.getX(), r.getY(), 150, 24);
    knobRow ({ &glue, &dynMix }, r.getX(), r.getY() + 46);
    knobRow ({ &xover[0], &xover[1], &xover[2] }, r.getX(), r.getY() + 46 + kh + 22);
    {
        const int x0 = xover[2].getRight() + 24;
        int bx = x0;
        for (auto& b : bandBtn) { b.setBounds (bx, r.getY(), 92, 26); bx += 98; }
        for (int b = 0; b < 4; ++b) knobRow ({ &bandThr[b], &bandForce[b], &bandAtt[b], &bandRel[b] }, x0, r.getY() + 62, 22);
    }

    // Stéréo
    imageOn.setBounds (r.getX(), r.getY(), 150, 24);
    knobRow ({ &width, &monoBass }, r.getX(), r.getY() + 62, 22);
    knobRow ({ &widthBand[0], &widthBand[1], &widthBand[2] }, r.getX() + 2 * (kw + 22) + 40, r.getY() + 62, 22);

    // Caractère
    knobRow ({ &warmth }, r.getX(), r.getY() + 62);
    satType.setBounds (r.getX() + kw + 20, r.getY() + 84, 112, 26);
    knobRow ({ &satBand[0], &satBand[1], &satBand[2] }, r.getX() + kw + 160, r.getY() + 62, 22);
    osQuality.setBounds (r.getRight() - 140, r.getY() + 84, 140, 26);

    // Volume final
    maxOn.setBounds (r.getX(), r.getY(), 180, 24);
    knobRow ({ &push, &clipKnob, &ceiling, &release }, r.getX(), r.getY() + 62, 16);
    {
        const int x0 = release.getRight() + 30;
        limMode.setBounds   (x0, r.getY() + 46, 130, 26);
        autoRel.setBounds   (x0, r.getY() + 84, 130, 26);
        ditherBox.setBounds (x0 + 146, r.getY() + 46, 130, 26);
        noiseShape.setBounds(x0 + 146, r.getY() + 84, 170, 26);
    }

    // Référence : panneau + répartition (dans la zone du graphique)
    refArea  = topArea.withHeight (150);
    corrArea = { topArea.getX(), refArea.getBottom() + 10, topArea.getWidth(), 92 };
    refInfoZone.setBounds (refArea.withWidth (200));
    corrZone.setBounds (corrArea);
    {
        auto rr = refArea.reduced (12, 10);
        rr.removeFromLeft (196);
        auto btns = rr.removeFromRight (196);
        auto b1 = btns.removeFromTop (28); btns.removeFromTop (6);
        loadRefBtn.setBounds (b1.removeFromLeft (150)); b1.removeFromLeft (6); clearRefBtn.setBounds (b1);
        auto b2 = btns.removeFromTop (28);
        listenRefBtn.setBounds (b2.removeFromLeft (110)); b2.removeFromLeft (6); matchRefBtn.setBounds (b2);
        rr.removeFromRight (10);
        waveform.setBounds (rr);
    }
    {
        auto rr = corrArea.reduced (12, 10);
        auto row1 = rr.removeFromTop (26);
        row1.removeFromLeft (50);
        targetBox.setBounds (row1.removeFromLeft (180));
        row1.removeFromLeft (8);
        refLevelBtn.setBounds (row1.removeFromLeft (100));
        rr.removeFromTop (24);
        shareSlider.setBounds (rr.removeFromTop (20));
    }

    help->setBounds (getLocalBounds());
    review->setBounds (getLocalBounds());
}
