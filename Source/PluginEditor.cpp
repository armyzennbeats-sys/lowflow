#include "PluginEditor.h"
#include "BinaryData.h"

using namespace lowflow;

namespace
{
    void setParam (juce::AudioProcessorValueTreeState& s, const char* id, float v)
    {
        if (auto* p = s.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
    }

    juce::String genreList (uint32_t mask, int maxShown = 3)
    {
        juce::StringArray g;
        const auto& names = genreNames();
        for (size_t i = 0; i < names.size(); ++i)
            if (mask & (1u << i)) g.add (juce::String (names[i]).toUpperCase());
        if (g.size() > maxShown) { g.removeRange (maxShown, g.size()); g.add ("+"); }
        return g.joinIntoString (" / ");
    }

    juce::String noteName (int n)
    {
        static const char* names[] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
        return n < 0 ? juce::String() : juce::String (names[n % 12]) + juce::String (n / 12 - 1);
    }
}

//==============================================================================
// Envelope
float EnvelopeGraph::get (const char* id) const { return proc.apvts.getRawParameterValue (id)->load(); }
void  EnvelopeGraph::set (const char* id, float v) { setParam (proc.apvts, id, v); }

void EnvelopeGraph::gesture (bool begin)
{
    for (auto* id : { "attack", "decay", "sustain", "release", "curve" })
        if (auto* p = proc.apvts.getParameter (id))
            begin ? p->beginChangeGesture() : p->endChangeGesture();
}

EnvelopeGraph::Pts EnvelopeGraph::points() const
{
    const auto r = plot();
    const float w = r.getWidth();
    Pts p;
    p.start = { r.getX(), r.getBottom() };
    const float xA = r.getX() + 0.22f * w * std::sqrt (juce::jlimit (0.0f, 1.0f, get ("attack") / 1.0f));
    p.peak = { std::max (xA, r.getX() + 3.0f), r.getY() };
    const float xD = p.peak.x + 0.40f * w * std::sqrt (juce::jlimit (0.0f, 1.0f, get ("decay") / 3.0f));
    const float sy = r.getBottom() - get ("sustain") * r.getHeight();
    p.decayEnd = { std::max (xD, p.peak.x + 3.0f), sy };
    p.sustainEnd = { p.decayEnd.x + 0.12f * w, sy };
    p.releaseEnd = { p.sustainEnd.x + 0.26f * w * std::sqrt (juce::jlimit (0.0f, 1.0f, get ("release") / 2.0f)) + 3.0f, r.getBottom() };
    const float pw = std::pow (2.0f, get ("curve") * 2.5f);
    const float s = get ("sustain");
    const float mid = s + (1.0f - s) * std::pow (0.5f, pw);
    p.curveMid = { (p.peak.x + p.decayEnd.x) * 0.5f, r.getBottom() - mid * r.getHeight() };
    return p;
}

EnvelopeGraph::Handle EnvelopeGraph::hit (juce::Point<float> m) const
{
    const auto p = points();
    const float rad = 11.0f;
    if (m.getDistanceFrom (p.decayEnd) < rad) return DecayH;
    if (m.getDistanceFrom (p.peak) < rad) return AttackH;
    if (m.getDistanceFrom (p.releaseEnd) < rad) return ReleaseH;
    if (m.getDistanceFrom (p.curveMid) < rad + 4.0f) return CurveH;
    return None;
}

void EnvelopeGraph::mouseMove (const juce::MouseEvent& e)
{
    const auto h = hit (e.position);
    if (h != hover) { hover = h; repaint(); }
    setMouseCursor (h == CurveH ? juce::MouseCursor::UpDownResizeCursor
                    : h != None ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::NormalCursor);
}

void EnvelopeGraph::mouseDown (const juce::MouseEvent& e)
{
    dragging = hit (e.position);
    curveAtDown = get ("curve");
    if (dragging != None) gesture (true);
}

void EnvelopeGraph::mouseUp (const juce::MouseEvent&)
{
    if (dragging != None) gesture (false);
    dragging = None;
}

void EnvelopeGraph::mouseDrag (const juce::MouseEvent& e)
{
    const auto r = plot();
    const float w = r.getWidth();
    const auto p = points();
    const float mx = e.position.x, my = e.position.y;
    auto sq = [] (float x) { x = juce::jlimit (0.0f, 1.0f, x); return x * x; };
    switch (dragging)
    {
        case AttackH:  set ("attack", juce::jmax (0.0005f, sq ((mx - r.getX()) / (0.22f * w)) * 1.0f)); break;
        case DecayH:
            set ("decay", juce::jmax (0.02f, sq ((mx - p.peak.x) / (0.40f * w)) * 3.0f));
            set ("sustain", juce::jlimit (0.0f, 1.0f, (r.getBottom() - my) / r.getHeight()));
            break;
        case ReleaseH: set ("release", juce::jmax (0.005f, sq ((mx - p.sustainEnd.x) / (0.26f * w)) * 2.0f)); break;
        case CurveH:   set ("curve", juce::jlimit (-1.0f, 1.0f, curveAtDown + (float) e.getDistanceFromDragStartY() / 70.0f)); break;
        case None:     break;
    }
    repaint();
}

void EnvelopeGraph::paint (juce::Graphics& g)
{
    using namespace lf;
    auto bg = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0b0b0d));
    g.fillRoundedRectangle (bg, 8.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (bg.reduced (0.5f), 8.0f, 1.0f);
    const auto r = plot();
    g.setColour (juce::Colour (0xff1e1f23));
    for (int i = 1; i < 4; ++i)
        g.drawHorizontalLine ((int) (r.getY() + r.getHeight() * (float) i / 4.0f), r.getX(), r.getRight());
    const auto p = points();
    const float s = get ("sustain"), pw = std::pow (2.0f, get ("curve") * 2.5f);

    juce::Path env;
    env.startNewSubPath (p.start);
    env.lineTo (p.peak);
    for (int i = 1; i <= 40; ++i)
    {
        const float x = (float) i / 40.0f;
        const float lvl = s + (1.0f - s) * std::pow (1.0f - x, pw);
        env.lineTo (p.peak.x + (p.decayEnd.x - p.peak.x) * x, r.getBottom() - lvl * r.getHeight());
    }
    env.lineTo (p.sustainEnd);
    for (int i = 1; i <= 24; ++i)
    {
        const float x = (float) i / 24.0f;
        const float lvl = s * std::pow (0.001f, x);
        env.lineTo (p.sustainEnd.x + (p.releaseEnd.x - p.sustainEnd.x) * x, r.getBottom() - lvl * r.getHeight());
    }
    juce::Path fill (env);
    fill.lineTo (p.releaseEnd.x, r.getBottom());
    fill.closeSubPath();
    g.setGradientFill (juce::ColourGradient (ember.withAlpha (0.26f), 0, r.getY(), ember.withAlpha (0.02f), 0, r.getBottom(), false));
    g.fillPath (fill);
    g.setColour (ember.withAlpha (0.25f));
    g.strokePath (env, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (ember);
    g.strokePath (env, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    auto handle = [&] (juce::Point<float> c, Handle h, bool small)
    {
        const float rad = (hover == h || dragging == h) ? 7.0f : (small ? 4.5f : 5.5f);
        g.setGradientFill (chrome ({ c.x - rad, c.y - rad, rad * 2, rad * 2 }));
        g.fillEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2);
        g.setColour (black);
        g.fillEllipse (c.x - rad * 0.45f, c.y - rad * 0.45f, rad * 0.9f, rad * 0.9f);
    };
    handle (p.peak, AttackH, false);
    handle (p.decayEnd, DecayH, false);
    handle (p.releaseEnd, ReleaseH, false);
    handle (p.curveMid, CurveH, true);

    g.setFont (mono (9.0f, false, 0.2f));
    g.setColour (faint);
    g.drawText ("A", (int) p.peak.x - 10, (int) r.getBottom() + 1, 20, 12, juce::Justification::centred);
    g.drawText ("D/S", (int) p.decayEnd.x - 14, (int) r.getBottom() + 1, 28, 12, juce::Justification::centred);
    g.drawText ("R", (int) p.releaseEnd.x - 10, (int) r.getBottom() + 1, 20, 12, juce::Justification::centred);
}

//==============================================================================
// Sidechain view
void SidechainView::paint (juce::Graphics& g)
{
    using namespace lf;
    auto r = getLocalBounds().toFloat();
    g.setColour (juce::Colour (0xff0b0b0d));
    g.fillRoundedRectangle (r, 8.0f);
    g.setColour (juce::Colours::black.withAlpha (0.6f));
    g.drawRoundedRectangle (r.reduced (0.5f), 8.0f, 1.0f);
    r = r.reduced (10.0f, 10.0f);
    const int shape = (int) proc.apvts.getRawParameterValue ("sc_shape")->load();
    const float depth = proc.apvts.getRawParameterValue ("sc_depth")->load();
    const bool on = proc.apvts.getRawParameterValue ("sc_on")->load() > 0.5f;
    const auto custom = proc.getScCustom();

    for (int i = 1; i < 4; ++i)
    {
        g.setColour (juce::Colour (0xff1e1f23));
        g.drawVerticalLine ((int) (r.getX() + r.getWidth() * (float) i / 4.0f), r.getY(), r.getBottom());
    }
    juce::Path curve;
    for (int i = 0; i <= 120; ++i)
    {
        const float ph = (float) i / 120.0f;
        const float gain = 1.0f - depth * (1.0f - scShape (shape, ph, custom));
        const juce::Point<float> pt (r.getX() + ph * r.getWidth(), r.getBottom() - gain * r.getHeight());
        i == 0 ? curve.startNewSubPath (pt) : curve.lineTo (pt);
    }
    juce::Path fill (curve);
    fill.lineTo (r.getRight(), r.getBottom());
    fill.lineTo (r.getX(), r.getBottom());
    fill.closeSubPath();
    const auto col = on ? ember : dim;
    g.setColour (col.withAlpha (0.16f));
    g.fillPath (fill);
    g.setColour (col);
    g.strokePath (curve, juce::PathStrokeType (2.0f));

    if (shape == numScShapes)
        for (int i = 0; i < 16; ++i)
        {
            const float x = r.getX() + r.getWidth() * ((float) i + 0.5f) / 16.0f;
            const float y = r.getBottom() - custom[(size_t) i] * r.getHeight();
            g.setColour (chromeHi);
            g.fillEllipse (x - 2.5f, y - 2.5f, 5.0f, 5.0f);
        }

    const float x = r.getX() + proc.scPhase.load() * r.getWidth();
    g.setColour (text.withAlpha (0.6f));
    g.fillRect (x, r.getY(), 1.5f, r.getHeight());
}

void SidechainView::drawAt (const juce::MouseEvent& e)
{
    auto r = getLocalBounds().toFloat().reduced (10.0f, 10.0f);
    auto pts = proc.getScCustom();
    const int shape = (int) proc.apvts.getRawParameterValue ("sc_shape")->load();
    if (shape != numScShapes)
    {
        // start the drawing from the current shape, then switch to DRAWN
        for (int i = 0; i < 16; ++i) pts[(size_t) i] = scShape (shape, ((float) i + 0.5f) / 16.0f, pts);
        setParam (proc.apvts, "sc_shape", (float) numScShapes);
    }
    const int i = juce::jlimit (0, 15, (int) ((e.position.x - r.getX()) / r.getWidth() * 16.0f));
    const float depth = std::max (0.05f, proc.apvts.getRawParameterValue ("sc_depth")->load());
    const float gain = juce::jlimit (0.0f, 1.0f, (r.getBottom() - e.position.y) / r.getHeight());
    pts[(size_t) i] = juce::jlimit (0.0f, 1.0f, 1.0f - (1.0f - gain) / depth);
    proc.setScCustom (pts);
    repaint();
}

//==============================================================================
// Sound plate
void SoundPlate::paint (juce::Graphics& g)
{
    using namespace lf;
    auto r = getLocalBounds().toFloat().reduced (1.0f);
    g.setColour (juce::Colours::black.withAlpha (0.55f));
    g.fillRoundedRectangle (r.translated (0, 4), 12);
    juce::ColourGradient face (juce::Colour (0xff17171a), r.getX(), r.getY(), juce::Colour (0xff0a0a0b), r.getX(), r.getBottom(), false);
    g.setGradientFill (face);
    g.fillRoundedRectangle (r, 12);

    // live waveform, triggered on a rising zero crossing
    {
        const int n = LowFlowProcessor::scopeSize, end = proc.scopePos.load();
        std::vector<float> buf ((size_t) n);
        for (int i = 0; i < n; ++i) buf[(size_t) i] = proc.scopeBuf[(size_t) ((end + i) % n)].load (std::memory_order_relaxed);
        const int show = 900;
        int start = n - show - 1;
        for (int i = n - show - 2; i > n / 4; --i)
            if (buf[(size_t) i - 1] <= 0.0f && buf[(size_t) i] > 0.0f) { start = i; break; }
        float peak = 0.02f;
        for (int i = start; i < start + show; ++i) peak = std::max (peak, std::abs (buf[(size_t) i]));
        auto area = r.reduced (16.0f, 12.0f);
        juce::Path wave;
        for (int i = 0; i < show; i += 2)
        {
            const float x = area.getX() + area.getWidth() * (float) i / (float) show;
            const float y = area.getCentreY() - buf[(size_t) (start + i)] / peak * area.getHeight() * 0.42f;
            i == 0 ? wave.startNewSubPath (x, y) : wave.lineTo (x, y);
        }
        const float alpha = juce::jlimit (0.0f, 1.0f, proc.outPeak.load() * 6.0f);
        g.setColour (ember.withAlpha (0.10f * alpha));
        g.strokePath (wave, juce::PathStrokeType (5.0f));
        g.setColour (ember.withAlpha (0.38f * alpha));
        g.strokePath (wave, juce::PathStrokeType (1.4f));
    }

    drawChromeFrame (g, r, 12, 2.0f);
    g.setColour (cream.withAlpha (0.08f));
    g.drawRoundedRectangle (r.reduced (6.0f), 8, 0.8f);

    const int idx = proc.getPresetIndex();
    const auto& p = presets()[(size_t) idx];
    g.setColour (dim);
    g.setFont (mono (9.5f, false, 0.3f));
    g.drawText (juce::String::formatted ("%02d", idx + 1) + "  " + juce::String (categoryNames()[(size_t) p.category]).toUpperCase(),
                r.reduced (16, 8).toNearestInt(), juce::Justification::topLeft);
    g.setColour (text);
    g.setFont (sans (25.0f, true));
    g.drawText (juce::String (p.name), r.withTrimmedTop (8).withTrimmedBottom (14).toNearestInt(), juce::Justification::centred);
    g.setColour (dim);
    g.setFont (mono (9.0f, false, 0.16f));
    g.drawText (genreList (p.genres), r.reduced (16, 8).toNearestInt(), juce::Justification::centredBottom);

    const bool fav = proc.isFavourite (idx);
    g.setColour (fav ? ember : faint);
    g.setFont (juce::Font (juce::FontOptions (17.0f)));
    g.drawText (fav ? juce::String::fromUTF8 ("\xe2\x98\x85") : juce::String::fromUTF8 ("\xe2\x98\x86"), starArea().toNearestInt(), juce::Justification::centred);
}

void SoundPlate::mouseUp (const juce::MouseEvent& e)
{
    if (starArea().expanded (4).contains (e.position)) { proc.toggleFavourite (proc.getPresetIndex()); repaint(); return; }
    if (browse) browse();
}

//==============================================================================
// Canvas: everything at the 1200 x 800 design size; the editor scales it
class LowFlowCanvas : public juce::Component, private juce::Timer
{
public:
    LowFlowCanvas (LowFlowProcessor& p, LowFlowEditor& e)
        : proc (p), editor (e), envelope (p), scView (p),
          plate (p, [this] { toggleBrowser(); }),
          keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        paint_ = lf::makePaint (LowFlowEditor::designW, LowFlowEditor::designH);
        wordmark = juce::ImageCache::getFromMemory (BinaryData::wordmark_png, BinaryData::wordmark_pngSize);
        icon     = juce::ImageCache::getFromMemory (BinaryData::icon_png, BinaryData::icon_pngSize);

        // header
        addAndMakeVisible (plate);
        plate.setBounds (446, 18, 392, 82);
        plate.setTooltip ("Click to browse the sounds. The star saves a favourite.");
        plate.setMouseCursor (juce::MouseCursor::PointingHandCursor);
        prevButton.onClick = [this] { proc.setPresetIndex (proc.getPresetIndex() - 1); };
        nextButton.onClick = [this] { proc.setPresetIndex (proc.getPresetIndex() + 1); };
        prevButton.setBounds (404, 38, 36, 42);
        nextButton.setBounds (844, 38, 36, 42);
        browseButton.getProperties().set ("candy", true);
        browseButton.onClick = [this] { toggleBrowser(); };
        browseButton.setBounds (896, 18, 134, 40);
        for (auto* t : { &mainTab, &fxTab }) { t->setClickingTogglesState (true); t->setRadioGroupId (5); }
        mainTab.setToggleState (true, juce::dontSendNotification);
        mainTab.onClick = [this] { showPage (0); };
        fxTab.onClick = [this] { showPage (1); };
        mainTab.setBounds (896, 64, 66, 34);
        fxTab.setBounds (966, 64, 64, 34);
        for (auto* b : { &prevButton, &nextButton, &browseButton, &mainTab, &fxTab })
            addAndMakeVisible (b);

        // envelope
        addAndMakeVisible (envelope);
        envelope.setBounds (40, 152, 608, 188);
        label (envReadout, "", { 40, 346, 608, 18 }, juce::Justification::centredLeft);

        // pump (sidechain)
        addAndMakeVisible (scView);
        scView.setBounds (696, 152, 300, 136);
        scView.setTooltip ("One beat of the sidechain. Drag on it to draw your own shape.");
        for (auto* t : { &scOn, &scBend }) addAndMakeVisible (t);
        scOnA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "sc_on", scOn);
        scBendA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "sc_bend", scBend);
        scOn.setBounds (936, 130, 100, 24);
        scBend.setBounds (1050, 130, 110, 24);
        scOn.setTooltip ("Built-in sidechain, locked to the beat");
        scBend.setTooltip ("Duck only the low end; the top rings through");
        for (int i = 0; i <= numScShapes; ++i)
        {
            auto* b = shapeButtons.add (new juce::TextButton (i < numScShapes ? juce::String (i + 1) : juce::String ("DRAW")));
            b->setClickingTogglesState (true);
            b->setRadioGroupId (9);
            b->setTooltip (scShapeName (i));
            b->onClick = [this, i] { setParam (proc.apvts, "sc_shape", (float) i); };
            addAndMakeVisible (b);
            const int bw = 44;
            b->setBounds (696 + i * (bw + 4), 326, i == numScShapes ? 72 : bw, 32);
        }
        label (scName, "", { 696, 296, 470, 18 }, juce::Justification::centredLeft);
        knob (scDepth, "sc_depth", "DEPTH", { 1072, 150, 92, 84 }, false);
        knob (scShift, "sc_shift", "SHIFT", { 1072, 236, 92, 84 }, true);

        // shape
        const char* ids[]   = { "cutoff", "reso", "contour", "drive", "accent", "glide", "width", "volume" };
        const char* names[] = { "CUTOFF", "RESO", "CONTOUR", "DRIVE", "ACCENT", "GLIDE", "WIDTH", "VOLUME" };
        const char* tips[]  = { "Filter cutoff", "Filter resonance", "How far the filter envelope opens the filter",
                                "Saturation before the filter, added to the sound's own drive",
                                "303-style accent: notes at velocity 100 or more get a shorter, brighter filter snap and a level lift",
                                "Glide time between overlapping notes", "Stereo width above the mono-low crossover", "Output level" };
        for (int i = 0; i < 8; ++i)
        {
            knob (shapeKnobs[(size_t) i], ids[i], names[i], { 40 + i * 106, 428, 100, 100 }, i >= 5);
            shapeKnobs[(size_t) i].slider.setTooltip (tips[i]);
        }
        knob (brk, "break", "", { 960, 430, 164, 140 }, false);
        brk.slider.setTooltip ("Breakdown: sweeps a high-pass up and fades the sidechain out");

        // switch box + setup
        for (auto* t : { &monoBtn, &legatoBtn, &lockBtn, &analogBtn }) addAndMakeVisible (t);
        monoA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "mono", monoBtn);
        legatoA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "legato", legatoBtn);
        lockA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "lock", lockBtn);
        analogA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "analog", analogBtn);
        monoBtn.setTooltip ("One note at a time; overlapping notes glide");
        legatoBtn.setTooltip ("Overlapping notes slide without retriggering the envelopes, like a 303 slide");
        lockBtn.setTooltip ("Keep your knobs when you change sounds");
        analogBtn.setTooltip ("Off: every note starts its oscillators at the same point, so the low end hits the same every time. On: free-running, like an analog synth");
        int x = 52;
        for (auto* t : { &monoBtn, &legatoBtn, &lockBtn, &analogBtn }) { t->setBounds (x, 622, 128, 28); x += 134; }
        combo (floorBox, floorA, "floor", "FLOOR", { 620, 622, 104, 30 }, "Fold notes below this pitch up an octave, so the bass never drops out of the system's range");
        combo (monoLowBox, monoLowA, "monolow", "MONO LOW", { 738, 622, 108, 30 }, "Everything below this frequency is mono, so the sub stays solid on any system");
        combo (bendBox, bendA, "bendrange", "BEND", { 860, 622, 96, 30 }, "Pitch-bend range");
        knob (velKnob, "velsens", "VELOCITY", { 1060, 604, 104, 58 }, true);
        velKnob.slider.setTooltip ("How much velocity changes the level");
        velKnob.slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
        velKnob.label.setBounds (972, 626, 92, 16);
        velKnob.label.setJustificationType (juce::Justification::centredRight);

        // fx
        const auto order = proc.getFxOrder();
        for (int slot = 0; slot < NumFx; ++slot)
        {
            auto* c = cards.add (new FxCard (*this, proc, order[(size_t) slot]));
            c->slot = slot;
            addChildComponent (c);
        }

        // keyboard
        keyboard.setAvailableRange (24, 84);
        keyboard.setOctaveForMiddleC (4);
        keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffd8d9dd));
        keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff141416));
        keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff7c7f88));
        keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, lf::ember);
        keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, lf::ember.withAlpha (0.3f));
        keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
        keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, lf::panel);
        keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, lf::ember);
        keyboard.setWantsKeyboardFocus (false);
        keyboard.setBounds (30, 680, 1140, 84);
        keyboard.setKeyWidth (1140.0f / 36.0f);
        addAndMakeVisible (keyboard);

        sizeButton.getProperties().set ("flat", true);
        sizeButton.setBounds (1096, 770, 80, 26);
        sizeButton.setTooltip ("Window size");
        sizeButton.onClick = [this]
        {
            juce::PopupMenu m;
            for (int s : { 70, 80, 100, 120 }) m.addItem (s, juce::String (s) + "%", true, std::abs (editor.getUiScale() * 100.0f - (float) s) < 1.0f);
            m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&sizeButton), [this] (int r) { if (r > 0) editor.setUiScale ((float) r / 100.0f); });
        };
        addAndMakeVisible (sizeButton);

        showPage (0);
        startTimerHz (30);
    }

    ~LowFlowCanvas() override { stopTimer(); }

    // FX card reordering
    juce::Rectangle<int> fxArea() const { return { 24, 142, 1152, 520 }; }
    int cardWidth() const { return (fxArea().getWidth() - gap * (NumFx - 1)) / NumFx; }
    void layoutCards (FxCard* except = nullptr)
    {
        const auto a = fxArea();
        for (auto* c : cards)
            if (c != except)
                c->setBounds (a.getX() + c->slot * (cardWidth() + gap), a.getY(), cardWidth(), a.getHeight());
        repaint();
    }
    void cardDragged (FxCard& card)
    {
        const auto a = fxArea();
        const int target = juce::jlimit (0, NumFx - 1, (card.getBounds().getCentreX() - a.getX()) / (cardWidth() + gap));
        if (target == card.slot) return;
        for (auto* c : cards)
        {
            if (c == &card) continue;
            if (card.slot < target && c->slot > card.slot && c->slot <= target) --c->slot;
            else if (card.slot > target && c->slot >= target && c->slot < card.slot) ++c->slot;
        }
        card.slot = target;
        std::array<int, NumFx> order {};
        for (auto* c : cards) order[(size_t) c->slot] = c->fxId;
        proc.setFxOrder (order);
        layoutCards (&card);
        for (auto* c : cards) c->repaint();
    }
    void cardDropped (FxCard&) { layoutCards(); }

    void paint (juce::Graphics& g) override
    {
        using namespace lf;
        g.drawImageAt (paint_, 0, 0);

        // logo, wordmark, tagline
        g.drawImage (icon, juce::Rectangle<float> (24.0f, 22.0f, 62.0f, 62.0f), juce::RectanglePlacement::centred);
        const float wmH = 34.0f, wmW = wmH * (float) wordmark.getWidth() / (float) juce::jmax (1, wordmark.getHeight());
        g.drawImage (wordmark, juce::Rectangle<float> (98.0f, 26.0f, wmW, wmH), juce::RectanglePlacement::centred);
        g.setColour (ember);
        g.setFont (script (21.0f));
        g.drawText ("low & slow synth bass", 104, 62, 300, 28, juce::Justification::centredLeft);
        drawFlourish (g, { 582.0f, 104.0f, 120.0f, 9.0f }, 0.45f);

        // pressure gauge
        const float pk = proc.outPeak.load();
        drawGauge (g, { 1066.0f, 10.0f, 98.0f, 98.0f }, pk > 1.0e-5f ? juce::Decibels::gainToDecibels (pk) : -60.0f, accentGlow);

        if (page == 0)
        {
            drawPanel (g, { 24, 118, 640, 262 }, "Envelope", "DRAG THE HANDLES");
            drawPanel (g, { 680, 118, 496, 262 }, "Pump", "SIDECHAIN");
            drawPanel (g, { 24, 392, 870, 196 }, "Shape");
            drawPanel (g, { 908, 392, 268, 196 }, "Break", "BREAKDOWN");
            drawPiston (g, { 1012.0f, 150.0f, 44.0f, 142.0f }, proc.scGainNow.load());
            {
                const auto& e = presets()[(size_t) proc.getPresetIndex()].engine;
                static const char* filt[] = { "12 dB LOW-PASS", "24 dB LOW-PASS", "BAND-PASS", "HIGH-PASS", "LADDER (TRANSISTOR)", "DIODE (303-STYLE)" };
                static const char* wav[]  = { "-", "SINE", "TRIANGLE", "SAW", "SQUARE", "PULSE", "ORGAN" };
                juce::String src = e.osc1 == Sine && e.fmRatio > 0 ? juce::String ("FM ") + juce::String (e.fmRatio, 2).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + ":1"
                                                                    : juce::String (wav[juce::jlimit (0, 6, e.osc1)]);
                if (e.unison > 1) src << " x" << e.unison;
                if (e.osc2 != Off) src << " + " << wav[juce::jlimit (0, 6, e.osc2)];
                if (e.sub > 0.0f) src << " + SUB";
                g.setColour (faint);
                g.fillRect (48.0f, 548.0f, 822.0f, 1.0f);
                g.setFont (mono (9.5f, false, 0.2f));
                g.setColour (dim);
                g.drawText ("SOURCE  " + src + "      FILTER  " + filt[juce::jlimit (0, 5, e.filterType)]
                                + "      VELOCITY 100+ = ACCENT", 48, 554, 822, 18, juce::Justification::centredLeft);
            }
            g.setColour (dim);
            g.setFont (mono (9.0f, true, 0.3f));
            g.drawText ("PUMP", 1006, 296, 56, 12, juce::Justification::centred);

            // the switch box: a chrome-edged plate under the toggles
            auto box = juce::Rectangle<float> (24, 602, 1152, 64);
            g.setColour (juce::Colours::black.withAlpha (0.5f));
            g.fillRoundedRectangle (box.translated (0, 4), 10);
            juce::ColourGradient plateFill (juce::Colour (0xff1b1c20), box.getX(), box.getY(), juce::Colour (0xff0e0e10), box.getX(), box.getBottom(), false);
            g.setGradientFill (plateFill);
            g.fillRoundedRectangle (box, 10);
            drawChromeFrame (g, box, 10, 1.6f);
            for (auto pt : { juce::Point<float> (36, 614), juce::Point<float> (36, 654), juce::Point<float> (1164, 614), juce::Point<float> (1164, 654),
                             juce::Point<float> (596, 614), juce::Point<float> (596, 654) })
            {
                g.setGradientFill (chrome ({ pt.x - 3, pt.y - 3, 6, 6 }));
                g.fillEllipse (pt.x - 3, pt.y - 3, 6, 6);
            }
            g.setColour (ember.withAlpha (0.3f));
            g.fillRect (596.0f, 622.0f, 1.0f, 28.0f);
            g.setColour (dim);
            g.setFont (mono (8.5f, true, 0.3f));
            g.drawText ("FLOOR", 620, 606, 104, 14, juce::Justification::centredLeft);
            g.drawText ("MONO LOW", 738, 606, 108, 14, juce::Justification::centredLeft);
            g.drawText ("BEND", 860, 606, 96, 14, juce::Justification::centredLeft);
        }
        else
        {
            g.setColour (text);
            g.setFont (mono (12.0f, true, 0.28f));
            g.drawText ("FX RACK", 30, 116, 200, 20, juce::Justification::centredLeft);
            g.setColour (dim);
            g.setFont (mono (9.5f, false, 0.2f));
            g.drawText ("THE SIGNAL RUNS DOWN THE LINES, LEFT TO RIGHT. DRAG A CARD BY ITS TOP TO REORDER.", 136, 116, 760, 20, juce::Justification::centredLeft);
        }

        // footer
        const auto& p = presets()[(size_t) proc.getPresetIndex()];
        g.setColour (faint);
        g.setFont (mono (9.5f, false, 0.2f));
        g.drawText ("LF / 2.0", 30, 772, 80, 22, juce::Justification::centredLeft);
        g.setColour (dim);
        g.setFont (mono (10.0f, false, 0.06f));
        const int n = proc.soundingNote.load();
        g.drawText ((n >= 0 ? noteName (n) + "   " : juce::String()) + juce::String (p.note), 104, 772, 980, 22, juce::Justification::centredLeft);
    }

    void paintOverChildren (juce::Graphics& g) override
    {
        if (page != 1 || browser != nullptr) return;
        // braided lines between the effects, in signal order
        std::array<FxCard*, NumFx> bySlot {};
        for (auto* c : cards) bySlot[(size_t) juce::jlimit (0, NumFx - 1, c->slot)] = c;
        for (int i = 0; i + 1 < NumFx; ++i)
        {
            auto* a = bySlot[(size_t) i];
            auto* b = bySlot[(size_t) i + 1];
            if (a == nullptr || b == nullptr) continue;
            const float y = (float) fxArea().getY() + 34.0f;
            lf::drawHose (g, { (float) a->getRight() - 4.0f, y }, { (float) b->getX() + 4.0f, y }, 7.0f, a->isOn() || b->isOn());
        }
    }

private:
    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };

    void label (juce::Label& l, const juce::String& t, juce::Rectangle<int> b, juce::Justification j)
    {
        l.setText (t, juce::dontSendNotification);
        l.setFont (lf::mono (10.0f, false, 0.14f));
        l.setColour (juce::Label::textColourId, lf::dim);
        l.setJustificationType (j);
        l.setBounds (b);
        addAndMakeVisible (l);
    }

    void knob (Knob& k, const juce::String& id, const juce::String& name, juce::Rectangle<int> b, bool chromeAccent)
    {
        k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 90, 16);
        k.slider.getProperties().set ("chrome", chromeAccent);
        addAndMakeVisible (k.slider);
        k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
        k.label.setText (name, juce::dontSendNotification);
        k.label.setFont (lf::mono (10.5f, true, 0.22f));
        k.label.setColour (juce::Label::textColourId, lf::text);
        k.label.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (k.label);
        k.label.setBounds (b.removeFromTop (16));
        k.slider.setBounds (b);
    }

    void combo (juce::ComboBox& box, std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment>& att,
                const juce::String& id, const juce::String&, juce::Rectangle<int> b, const juce::String& tip)
    {
        if (auto* p = dynamic_cast<juce::AudioParameterChoice*> (proc.apvts.getParameter (id)))
            box.addItemList (p->choices, 1);
        box.setTooltip (tip);
        box.setBounds (b);
        addAndMakeVisible (box);
        att = std::make_unique<juce::AudioProcessorValueTreeState::ComboBoxAttachment> (proc.apvts, id, box);
    }

    void toggleBrowser()
    {
        if (browser != nullptr) { browser.reset(); repaint(); return; }
        browser = std::make_unique<PresetBrowser> (proc, [this] { juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<LowFlowCanvas> (this)] { if (sp) { sp->browser.reset(); sp->repaint(); } }); });
        addAndMakeVisible (*browser);
        browser->setBounds (24, 118, 1152, 548);
        repaint();
    }

    void showPage (int newPage)
    {
        page = newPage;
        const bool main = page == 0;
        for (juce::Component* c : { (juce::Component*) &envelope, (juce::Component*) &envReadout, (juce::Component*) &scView,
                                    (juce::Component*) &scOn, (juce::Component*) &scBend, (juce::Component*) &scName,
                                    (juce::Component*) &monoBtn, (juce::Component*) &legatoBtn, (juce::Component*) &lockBtn,
                                    (juce::Component*) &analogBtn, (juce::Component*) &floorBox, (juce::Component*) &monoLowBox,
                                    (juce::Component*) &bendBox })
            c->setVisible (main);
        for (auto* b : shapeButtons) b->setVisible (main);
        std::vector<Knob*> knobs { &scDepth, &scShift, &brk, &velKnob };
        for (auto& k : shapeKnobs) knobs.push_back (&k);
        for (auto* k : knobs) { k->slider.setVisible (main); k->label.setVisible (main); }
        for (auto* c : cards) c->setVisible (! main);
        if (! main) layoutCards();
        if (browser != nullptr) browser->toFront (false);
        repaint();
    }

    void timerCallback() override
    {
        if (proc.getPresetIndex() != lastPreset)
        {
            lastPreset = proc.getPresetIndex();
            if (browser != nullptr) browser->repaint();
            repaint();
        }
        if (proc.accentFlash.exchange (0.0f) > 0.5f) accentGlow = 1.0f;
        else accentGlow *= 0.86f;
        plate.repaint();
        repaint (1060, 6, 110, 106);         // gauge
        repaint (100, 770, 990, 26);          // footer note
        if (page == 0)
        {
            const int shape = (int) proc.apvts.getRawParameterValue ("sc_shape")->load();
            if (shape >= 0 && shape < shapeButtons.size() && ! shapeButtons[shape]->getToggleState())
                shapeButtons[shape]->setToggleState (true, juce::dontSendNotification);
            scName.setText ("SHAPE  " + juce::String (scShapeName (shape)) + "   -   DRAG ON THE GRAPH TO DRAW", juce::dontSendNotification);
            auto val = [this] (const char* id) { return proc.apvts.getParameter (id)->getCurrentValueAsText(); };
            const float curve = proc.apvts.getRawParameterValue ("curve")->load();
            envReadout.setText ("ATTACK " + val ("attack") + "    DECAY " + val ("decay") + "    SUSTAIN " + val ("sustain")
                                    + "    RELEASE " + val ("release") + "    BEND " + juce::String (curve >= 0 ? "+" : "") + juce::String (curve, 2),
                                juce::dontSendNotification);
            envelope.repaint();
            scView.repaint();
            repaint (1004, 146, 60, 166);    // piston
        }
    }

    static constexpr int gap = 24;
    LowFlowProcessor& proc;
    LowFlowEditor& editor;
    juce::Image paint_, wordmark, icon;

    EnvelopeGraph envelope;
    SidechainView scView;
    SoundPlate plate;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, browseButton { "BROWSE" }, mainTab { "MAIN" }, fxTab { "FX" }, sizeButton { "SIZE" };
    juce::Label envReadout, scName;
    juce::ToggleButton scOn { "ON" }, scBend { "BEND" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> scOnA, scBendA;
    juce::OwnedArray<juce::TextButton> shapeButtons;
    Knob scDepth, scShift, brk, velKnob;
    std::array<Knob, 8> shapeKnobs;
    juce::ToggleButton monoBtn { "MONO" }, legatoBtn { "LEGATO" }, lockBtn { "LOCK" }, analogBtn { "ANALOG" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoA, legatoA, lockA, analogA;
    juce::ComboBox floorBox, monoLowBox, bendBox;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> floorA, monoLowA, bendA;
    juce::OwnedArray<FxCard> cards;
    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<PresetBrowser> browser;
    int page = 0, lastPreset = -1;
    float accentGlow = 0.0f;
};

//==============================================================================
// FX cards
FxCard::FxCard (LowFlowCanvas& o, LowFlowProcessor& p, int id) : fxId (id), owner (o)
{
    const auto pre = LowFlowProcessor::fxPrefix (id);
    addAndMakeVisible (onButton);
    onAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, pre + "_on", onButton);
    onButton.onStateChange = [this] { repaint(); owner.repaint(); };
    static const char* names[NumFx][3] = { { "AMOUNT", "FREQ", "MIX" }, { "DRIVE", "TONE", "MIX" }, { "TIME", "FEEDBACK", "MIX" },
                                           { "SIZE", "DAMP", "MIX" }, { "RATE", "DEPTH", "MIX" }, { "RATE", "DEPTH", "MIX" } };
    const juce::String ids[3] = { pre + "_a", pre + "_b", pre + "_mix" };
    for (int i = 0; i < 3; ++i)
    {
        auto& k = knobs[(size_t) i];
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 16);
        k.getProperties().set ("chrome", i == 2);
        addAndMakeVisible (k);
        attach[(size_t) i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, ids[i], k);
        auto& l = labels[(size_t) i];
        l.setText (names[id][i], juce::dontSendNotification);
        l.setFont (lf::mono (10.0f, true, 0.22f));
        l.setColour (juce::Label::textColourId, lf::text);
        l.setJustificationType (juce::Justification::centred);
        addAndMakeVisible (l);
    }
    if (id == Delay)
    {
        knobs[0].textFromValueFunction = [] (double v)
        {
            static const char* d[] = { "1/16", "1/8", "3/16", "1/4", "3/8" };
            return juce::String (d[juce::jlimit (0, 4, (int) std::lround (v * 4.0))]);
        };
        knobs[0].updateText();
    }
    setRepaintsOnMouseActivity (true);
}

void FxCard::paint (juce::Graphics& g)
{
    using namespace lf;
    auto r = getLocalBounds().toFloat().reduced (1.0f, 2.0f);
    const bool on = onButton.getToggleState();
    g.setColour (juce::Colours::black.withAlpha (0.5f));
    g.fillRoundedRectangle (r.translated (0, 4), 12);
    g.setColour (panel.withAlpha (draggingCard ? 1.0f : 0.92f));
    g.fillRoundedRectangle (r, 12);
    drawChromeFrame (g, r, 12, draggingCard ? 2.2f : 1.4f);
    if (on)
    {
        g.setColour (ember.withAlpha (0.25f));
        g.drawRoundedRectangle (r.reduced (5.0f), 8, 1.0f);
    }
    auto head = r.removeFromTop (60.0f);
    g.setFont (mono (9.5f, false, 0.25f));
    g.setColour (dim);
    g.drawText (juce::String::formatted ("%02d", slot + 1), (int) head.getX() + 18, (int) head.getY() + 44, 40, 14, juce::Justification::centredLeft);
    g.setFont (mono (13.0f, true, 0.2f));
    g.setColour (on ? text : dim);
    g.drawText (fxName (fxId), (int) head.getX() + 18, (int) head.getY() + 58, (int) head.getWidth() - 50, 18, juce::Justification::centredLeft);
    // grip
    g.setColour (isMouseOver() ? ember.withAlpha (0.9f) : faint);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 2; ++j)
            g.fillEllipse (r.getRight() - 26.0f + (float) j * 6.0f, head.getY() + 50.0f + (float) i * 6.0f, 2.5f, 2.5f);
    g.setColour (juce::Colour (0xff26272c));
    g.drawHorizontalLine ((int) head.getBottom() + 24, r.getX() + 12, r.getRight() - 12);
}

void FxCard::resized()
{
    auto r = getLocalBounds().reduced (12, 10);
    r.removeFromTop (78);
    onButton.setBounds (r.removeFromTop (30).reduced (6, 2));
    r.removeFromTop (16);
    const int each = r.getHeight() / 3;
    for (int i = 0; i < 3; ++i)
    {
        auto cell = r.removeFromTop (each);
        labels[(size_t) i].setBounds (cell.removeFromTop (16));
        knobs[(size_t) i].setBounds (cell.reduced (14, 0));
    }
}

void FxCard::mouseDown (const juce::MouseEvent& e)
{
    if (e.y < 78)
    {
        draggingCard = true;
        toFront (false);
        dragger.startDraggingComponent (this, e);
        repaint();
    }
}

void FxCard::mouseDrag (const juce::MouseEvent& e)
{
    if (! draggingCard) return;
    dragger.dragComponent (this, e, nullptr);
    setTopLeftPosition (getX(), owner.fxArea().getY());
    owner.cardDragged (*this);
}

void FxCard::mouseUp (const juce::MouseEvent&)
{
    if (! draggingCard) return;
    draggingCard = false;
    owner.cardDropped (*this);
    repaint();
}

//==============================================================================
// Browser
PresetBrowser::PresetBrowser (LowFlowProcessor& p, std::function<void()> onClose) : proc (p), closeFn (std::move (onClose))
{
    juce::StringArray cats { "ALL", "FAVOURITES" };
    for (auto& c : categoryNames()) cats.add (juce::String (c).toUpperCase());
    for (int i = 0; i < cats.size(); ++i)
    {
        auto* b = catButtons.add (new juce::TextButton (cats[i]));
        b->setClickingTogglesState (true);
        b->setRadioGroupId (77);
        b->onClick = [this, i] { category = i == 0 ? -1 : i == 1 ? -2 : i - 2; refresh(); };
        addAndMakeVisible (b);
    }
    catButtons[0]->setToggleState (true, juce::dontSendNotification);

    genreBox.addItem ("All genres", 1);
    int id = 2;
    for (auto& gname : genreNames()) genreBox.addItem (juce::String (gname), id++);
    genreBox.setSelectedId (1, juce::dontSendNotification);
    genreBox.onChange = [this] { refresh(); };
    addAndMakeVisible (genreBox);

    closeButton.getProperties().set ("candy", true);
    closeButton.onClick = [this] { closeFn(); };
    addAndMakeVisible (closeButton);

    list.setRowHeight (30);
    list.setColour (juce::ListBox::backgroundColourId, juce::Colours::transparentBlack);
    list.setColour (juce::ListBox::outlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (list);
    refresh();
}

void PresetBrowser::refresh()
{
    visible.clear();
    const int genre = genreBox.getSelectedId() - 2;
    const auto& all = presets();
    for (int i = 0; i < (int) all.size(); ++i)
    {
        const auto& p = all[(size_t) i];
        if (category >= 0 && p.category != category) continue;
        if (category == -2 && ! proc.isFavourite (i)) continue;
        if (genre >= 0 && ! (p.genres & (1u << genre))) continue;
        visible.push_back (i);
    }
    list.updateContent();
    list.repaint();
    repaint();
}

void PresetBrowser::paint (juce::Graphics& g)
{
    using namespace lf;
    g.setColour (black);
    g.fillRoundedRectangle (getLocalBounds().toFloat().reduced (1.0f), 14.0f);
    drawPanel (g, getLocalBounds().toFloat().reduced (1.0f), "Sounds", juce::String ((int) visible.size()) + " SHOWN   -   STAR = FAVOURITE");
    const auto& p = presets()[(size_t) proc.getPresetIndex()];
    auto foot = getLocalBounds().reduced (24, 14).removeFromBottom (20);
    g.setColour (ember);
    g.setFont (mono (10.0f, true, 0.2f));
    g.drawText (juce::String (p.name).toUpperCase(), foot.removeFromLeft (180), juce::Justification::centredLeft);
    g.setColour (dim);
    g.setFont (mono (10.0f, false, 0.06f));
    g.drawText (juce::String (p.note), foot, juce::Justification::centredLeft);
}

void PresetBrowser::resized()
{
    auto r = getLocalBounds().reduced (22, 14);
    auto top = r.removeFromTop (30);
    closeButton.setBounds (top.removeFromRight (100).reduced (0, 0));
    top.removeFromRight (12);
    genreBox.setBounds (top.removeFromRight (230).reduced (0, 1));
    r.removeFromTop (14);
    r.removeFromBottom (26);
    auto left = r.removeFromLeft (156);
    for (auto* b : catButtons) b->setBounds (left.removeFromTop (34).reduced (0, 2));
    r.removeFromLeft (16);
    list.setBounds (r);
}

void PresetBrowser::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool)
{
    using namespace lf;
    if (row < 0 || row >= (int) visible.size()) return;
    const int idx = visible[(size_t) row];
    const auto& p = presets()[(size_t) idx];
    const bool current = idx == proc.getPresetIndex();
    if (current)
    {
        g.setColour (ember.withAlpha (0.16f));
        g.fillRoundedRectangle (0.0f, 1.0f, (float) w, (float) h - 2.0f, 6.0f);
        g.setColour (ember);
        g.fillRoundedRectangle (0.0f, 6.0f, 3.0f, (float) h - 12.0f, 1.5f);
    }
    const bool fav = proc.isFavourite (idx);
    g.setColour (fav ? ember : faint);
    g.setFont (juce::Font (juce::FontOptions (16.0f)));
    g.drawText (fav ? juce::String::fromUTF8 ("\xe2\x98\x85") : juce::String::fromUTF8 ("\xe2\x98\x86"), 6, 0, 24, h, juce::Justification::centred);
    g.setFont (sans (15.0f, current));
    g.setColour (current ? text : text.withAlpha (0.86f));
    g.drawText (juce::String (p.name), 38, 0, 200, h, juce::Justification::centredLeft);
    g.setFont (mono (9.5f, false, 0.16f));
    g.setColour (dim);
    g.drawText (juce::String (categoryNames()[(size_t) p.category]).toUpperCase(), 240, 0, 90, h, juce::Justification::centredLeft);
    g.drawText (genreList (p.genres, 4), 330, 0, w - 338, h, juce::Justification::centredRight);
}

void PresetBrowser::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= (int) visible.size()) return;
    const int idx = visible[(size_t) row];
    if (e.x < 34) { proc.toggleFavourite (idx); if (category == -2) refresh(); else list.repaintRow (row); return; }
    proc.setPresetIndex (idx);
    list.repaint();
    repaint();
}

void PresetBrowser::listBoxItemDoubleClicked (int row, const juce::MouseEvent& e)
{
    if (e.x >= 34 && row >= 0) closeFn();
}

//==============================================================================
LowFlowEditor::LowFlowEditor (LowFlowProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    juce::PropertiesFile::Options o;
    o.applicationName = "LowFlowUI"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; o.folderName = "LowFlow";
    props = std::make_unique<juce::PropertiesFile> (o);
    setLookAndFeel (&look);
    canvas = std::make_unique<LowFlowCanvas> (p, *this);
    canvas->setBounds (0, 0, designW, designH);
    addAndMakeVisible (*canvas);
    canvas->sendLookAndFeelChange();   // children were built before the canvas had a parent
    setUiScale ((float) props->getDoubleValue ("scale", 0.8));
}

LowFlowEditor::~LowFlowEditor()
{
    canvas.reset();
    setLookAndFeel (nullptr);
}

void LowFlowEditor::setUiScale (float s)
{
    uiScale = s;
    props->setValue ("scale", (double) s);
    props->saveIfNeeded();
    canvas->setTransform (juce::AffineTransform::scale (s));
    setSize (juce::roundToInt (designW * s), juce::roundToInt (designH * s));
}

void LowFlowEditor::paint (juce::Graphics& g) { g.fillAll (lf::black); }
