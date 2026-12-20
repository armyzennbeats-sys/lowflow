#include "PluginEditor.h"
#include "BinaryData.h"

using namespace brand;
using namespace lowflow;

namespace
{
    constexpr int W = 980, H = 640;

    void setParam (juce::AudioProcessorValueTreeState& s, const char* id, float v)
    {
        if (auto* p = s.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (v));
    }

    juce::String genreList (uint32_t mask)
    {
        juce::StringArray g;
        const auto& names = genreNames();
        for (size_t i = 0; i < names.size(); ++i)
            if (mask & (1u << i)) g.add (juce::String (names[i]).toUpperCase());
        if (g.size() > 3) { g.removeRange (3, g.size()); g.add ("+"); }
        return g.joinIntoString (" / ");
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
    const auto r = plot();
    // grid
    g.setColour (juce::Colour (0xff232429));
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
    g.setGradientFill (juce::ColourGradient (ember.withAlpha (0.28f), 0, r.getY(), ember.withAlpha (0.02f), 0, r.getBottom(), false));
    g.fillPath (fill);
    g.setColour (ember.withAlpha (0.25f));
    g.strokePath (env, juce::PathStrokeType (6.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    g.setColour (ember);
    g.strokePath (env, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    auto handle = [&] (juce::Point<float> c, Handle h, bool small)
    {
        const float rad = (hover == h || dragging == h) ? 7.0f : (small ? 4.5f : 5.5f);
        g.setGradientFill (chromeGradient ({ c.x - rad, c.y - rad, rad * 2, rad * 2 }));
        g.fillEllipse (c.x - rad, c.y - rad, rad * 2, rad * 2);
        g.setColour (bg);
        g.fillEllipse (c.x - rad * 0.45f, c.y - rad * 0.45f, rad * 0.9f, rad * 0.9f);
    };
    handle (p.peak, AttackH, false);
    handle (p.decayEnd, DecayH, false);
    handle (p.releaseEnd, ReleaseH, false);
    handle (p.curveMid, CurveH, true);

    g.setFont (mono (9.0f, false, 0.2f));
    g.setColour (faint);
    g.drawText ("A", (int) p.peak.x - 10, (int) r.getBottom() + 2, 20, 12, juce::Justification::centred);
    g.drawText ("D/S", (int) p.decayEnd.x - 14, (int) r.getBottom() + 2, 28, 12, juce::Justification::centred);
    g.drawText ("R", (int) p.releaseEnd.x - 10, (int) r.getBottom() + 2, 20, 12, juce::Justification::centred);
}

//==============================================================================
// Sidechain view
void SidechainView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.setColour (bg.withAlpha (0.6f));
    g.fillRoundedRectangle (r, 6.0f);
    r = r.reduced (8.0f, 8.0f);
    const int shape = (int) proc.apvts.getRawParameterValue ("sc_shape")->load();
    const float depth = proc.apvts.getRawParameterValue ("sc_depth")->load();
    const auto custom = proc.getScCustom();

    for (int i = 1; i < 4; ++i)
    {
        g.setColour (juce::Colour (0xff26272c));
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
    g.setColour (ember.withAlpha (0.18f));
    g.fillPath (fill);
    g.setColour (ember);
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
    g.setColour (text.withAlpha (0.7f));
    g.fillRect (x, r.getY(), 1.5f, r.getHeight());
}

void SidechainView::drawAt (const juce::MouseEvent& e)
{
    auto r = getLocalBounds().toFloat().reduced (8.0f, 8.0f);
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
// FX cards
FxCard::FxCard (LowFlowEditor& o, LowFlowProcessor& p, int id) : fxId (id), owner (o)
{
    const auto pre = LowFlowProcessor::fxPrefix (id);
    addAndMakeVisible (onButton);
    onAttach = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (p.apvts, pre + "_on", onButton);
    static const char* names[NumFx][3] = { { "AMOUNT", "FREQ", "MIX" }, { "DRIVE", "TONE", "MIX" }, { "TIME", "FEEDBACK", "MIX" },
                                           { "SIZE", "DAMP", "MIX" }, { "RATE", "DEPTH", "MIX" }, { "RATE", "DEPTH", "MIX" } };
    const juce::String ids[3] = { pre + "_a", pre + "_b", pre + "_mix" };
    for (int i = 0; i < 3; ++i)
    {
        auto& k = knobs[(size_t) i];
        k.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        k.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 15);
        k.setColour (juce::Slider::rotarySliderFillColourId, i == 2 ? chromeHi : ember);
        k.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
        addAndMakeVisible (k);
        attach[(size_t) i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.apvts, ids[i], k);
        auto& l = labels[(size_t) i];
        l.setText (names[id][i], juce::dontSendNotification);
        l.setFont (mono (9.5f, false, 0.22f));
        l.setColour (juce::Label::textColourId, dim);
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
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = onButton.getToggleState();
    g.setColour (panel.withAlpha (draggingCard ? 1.0f : 0.95f));
    g.fillRoundedRectangle (r, 10.0f);
    g.setColour (draggingCard ? ember : (on ? ember.withAlpha (0.55f) : panelEdge));
    g.drawRoundedRectangle (r, 10.0f, draggingCard ? 1.6f : 1.0f);
    // header (drag handle)
    auto head = r.removeFromTop (44.0f);
    g.setFont (mono (9.5f, false, 0.25f));
    g.setColour (faint);
    g.drawText (juce::String::formatted ("%02d", slot + 1), head.withTrimmedLeft (12).withHeight (20).translated (0, 6).toNearestInt(), juce::Justification::centredLeft);
    g.setFont (mono (12.0f, true, 0.2f));
    g.setColour (on ? text : dim);
    g.drawText (fxName (fxId), head.withTrimmedLeft (12).withTrimmedTop (20).toNearestInt(), juce::Justification::centredLeft);
    // grip dots
    g.setColour (isMouseOver() ? ember.withAlpha (0.8f) : faint);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 2; ++j)
            g.fillEllipse (r.getRight() - 22.0f + (float) j * 6.0f, head.getY() + 12.0f + (float) i * 6.0f, 2.5f, 2.5f);
    g.setColour (panelEdge);
    g.drawHorizontalLine ((int) head.getBottom(), r.getX() + 10, r.getRight() - 10);
}

void FxCard::resized()
{
    auto r = getLocalBounds().reduced (8);
    r.removeFromTop (44);
    onButton.setBounds (r.removeFromTop (28).reduced (4, 2));
    r.removeFromTop (4);
    const int each = r.getHeight() / 3;
    for (int i = 0; i < 3; ++i)
    {
        auto cell = r.removeFromTop (each);
        labels[(size_t) i].setBounds (cell.removeFromTop (14));
        knobs[(size_t) i].setBounds (cell.reduced (10, 0));
    }
}

void FxCard::mouseDown (const juce::MouseEvent& e)
{
    if (e.y < 44)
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

    genreBox.addItem ("ALL GENRES", 1);
    int id = 2;
    for (auto& gname : genreNames()) genreBox.addItem (juce::String (gname).toUpperCase(), id++);
    genreBox.setSelectedId (1, juce::dontSendNotification);
    genreBox.onChange = [this] { refresh(); };
    addAndMakeVisible (genreBox);

    closeButton.onClick = [this] { closeFn(); };
    addAndMakeVisible (closeButton);

    list.setRowHeight (28);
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
}

void PresetBrowser::paint (juce::Graphics& g)
{
    g.fillAll (bg);
    auto r = getLocalBounds().toFloat().reduced (0.5f);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (r, 10.0f, 1.0f);
    g.setFont (mono (11.0f, true, 0.3f));
    g.setColour (text);
    g.drawText ("SOUNDS", 20, 14, 200, 16, juce::Justification::centredLeft);
    g.setFont (mono (10.0f, false, 0.2f));
    g.setColour (dim);
    g.drawText (juce::String ((int) visible.size()) + " SHOWN  -  CLICK A STAR TO SAVE A FAVOURITE", 200, 14, 420, 16, juce::Justification::centredLeft);
}

void PresetBrowser::resized()
{
    auto r = getLocalBounds().reduced (16);
    auto top = r.removeFromTop (30);
    closeButton.setBounds (top.removeFromRight (90).reduced (0, 2));
    top.removeFromRight (10);
    genreBox.setBounds (top.removeFromRight (220).reduced (0, 2));
    r.removeFromTop (10);
    auto left = r.removeFromLeft (150);
    for (auto* b : catButtons) { b->setBounds (left.removeFromTop (28).reduced (0, 2)); }
    r.removeFromLeft (14);
    list.setBounds (r);
}

void PresetBrowser::paintListBoxItem (int row, juce::Graphics& g, int w, int h, bool)
{
    if (row < 0 || row >= (int) visible.size()) return;
    const int idx = visible[(size_t) row];
    const auto& p = presets()[(size_t) idx];
    const bool current = idx == proc.getPresetIndex();
    if (current)
    {
        g.setColour (ember.withAlpha (0.16f));
        g.fillRoundedRectangle (0.0f, 1.0f, (float) w, (float) h - 2.0f, 5.0f);
    }
    const bool fav = proc.isFavourite (idx);
    g.setColour (fav ? ember : faint);
    g.setFont (juce::Font (juce::FontOptions (15.0f)));
    g.drawText (fav ? juce::String::fromUTF8 ("\xe2\x98\x85") : juce::String::fromUTF8 ("\xe2\x98\x86"), 6, 0, 22, h, juce::Justification::centred);
    g.setFont (mono (12.5f, current, 0.08f));
    g.setColour (current ? text : text.withAlpha (0.85f));
    g.drawText (juce::String (p.name).toUpperCase(), 36, 0, w / 2, h, juce::Justification::centredLeft);
    g.setFont (mono (9.5f, false, 0.18f));
    g.setColour (dim);
    g.drawText (juce::String (categoryNames()[(size_t) p.category]).toUpperCase() + "   " + genreList (p.genres),
                w / 2, 0, w / 2 - 8, h, juce::Justification::centredRight);
}

void PresetBrowser::listBoxItemClicked (int row, const juce::MouseEvent& e)
{
    if (row < 0 || row >= (int) visible.size()) return;
    const int idx = visible[(size_t) row];
    if (e.x < 32) { proc.toggleFavourite (idx); if (category == -2) refresh(); else list.repaintRow (row); return; }
    proc.setPresetIndex (idx);
    list.repaint();
}

void PresetBrowser::listBoxItemDoubleClicked (int row, const juce::MouseEvent& e)
{
    if (e.x >= 32 && row >= 0) closeFn();
}

//==============================================================================
// Editor
LowFlowEditor::LowFlowEditor (LowFlowProcessor& p)
    : AudioProcessorEditor (&p), proc (p), envelope (p), scView (p),
      keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&look);
    wordmark = juce::ImageCache::getFromMemory (BinaryData::wordmark_png, BinaryData::wordmark_pngSize);
    icon     = juce::ImageCache::getFromMemory (BinaryData::icon_png, BinaryData::icon_pngSize);

    caption (soundCaption, "Sound");
    presetName.setColour (juce::TextButton::buttonColourId, panel);
    presetName.setTooltip ("Click to browse sounds");
    presetName.onClick = [this] { browseButton.triggerClick(); };
    addAndMakeVisible (presetName);
    presetSub.setFont (mono (9.5f, false, 0.18f));
    presetSub.setColour (juce::Label::textColourId, dim);
    addAndMakeVisible (presetSub);
    prevButton.onClick = [this] { proc.setPresetIndex (proc.getPresetIndex() - 1); };
    nextButton.onClick = [this] { proc.setPresetIndex (proc.getPresetIndex() + 1); };
    starButton.setTooltip ("Save this sound as a favourite");
    starButton.onClick = [this] { proc.toggleFavourite (proc.getPresetIndex()); updatePresetLabels(); };
    browseButton.setColour (juce::TextButton::buttonColourId, ember);
    browseButton.setColour (juce::TextButton::textColourOffId, juce::Colours::white);
    browseButton.onClick = [this]
    {
        if (browser != nullptr) { browser.reset(); return; }
        browser = std::make_unique<PresetBrowser> (proc, [this] { browser.reset(); });
        addAndMakeVisible (*browser);
        browser->setBounds (24, 92, W - 48, 394);
    };
    for (auto* b : { &prevButton, &nextButton, &starButton, &browseButton, &mainTab, &fxTab })
        addAndMakeVisible (b);
    for (auto* t : { &mainTab, &fxTab }) { t->setClickingTogglesState (true); t->setRadioGroupId (5); }
    mainTab.setToggleState (true, juce::dontSendNotification);
    mainTab.onClick = [this] { showPage (0); };
    fxTab.onClick = [this] { showPage (1); };

    // main
    addAndMakeVisible (envelope);
    envReadout.setFont (mono (10.0f, false, 0.16f));
    envReadout.setColour (juce::Label::textColourId, dim);
    addAndMakeVisible (envReadout);
    addAndMakeVisible (scView);
    for (auto* t : { &scOn, &scBend }) addAndMakeVisible (t);
    scOnA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "sc_on", scOn);
    scBendA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "sc_bend", scBend);
    scBend.setTooltip ("Only the low end ducks; the top rings through");
    for (int i = 0; i <= numScShapes; ++i)
    {
        auto* b = shapeButtons.add (new juce::TextButton (i < numScShapes ? juce::String (i + 1) : juce::String ("DRAW")));
        b->setClickingTogglesState (true);
        b->setRadioGroupId (9);
        b->setTooltip (scShapeName (i));
        b->onClick = [this, i] { setParam (proc.apvts, "sc_shape", (float) i); };
        addAndMakeVisible (b);
    }
    scName.setFont (mono (10.0f, false, 0.2f));
    scName.setColour (juce::Label::textColourId, dim);
    addAndMakeVisible (scName);
    addKnob (scDepth, "sc_depth", "Depth", ember);
    addKnob (scShift, "sc_shift", "Shift", chromeHi);

    addKnob (cutoff, "cutoff", "Cutoff", ember);
    addKnob (reso, "reso", "Reso", ember);
    addKnob (contour, "contour", "Contour", ember);
    addKnob (glide, "glide", "Glide", chromeHi);
    addKnob (width, "width", "Width", chromeHi);
    addKnob (volume, "volume", "Volume", chromeHi);
    addKnob (brk, "break", "Break", ember);
    brk.slider.setTooltip ("Breakdown: sweeps in a high-pass and turns off the sidechain");
    for (auto* t : { &monoBtn, &legatoBtn, &lockBtn }) addAndMakeVisible (t);
    monoA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "mono", monoBtn);
    legatoA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "legato", legatoBtn);
    lockA = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (proc.apvts, "lock", lockBtn);
    lockBtn.setTooltip ("Keep your filter, envelope and glide when you change sounds");

    // fx
    const auto order = proc.getFxOrder();
    for (int slot = 0; slot < NumFx; ++slot)
    {
        auto* c = cards.add (new FxCard (*this, proc, order[(size_t) slot]));
        c->slot = slot;
        addChildComponent (c);
    }

    keyboard.setAvailableRange (24, 84);
    keyboard.setOctaveForMiddleC (4);
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffd9dbe0));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff17181b));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff8b8d96));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, ember);
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, ember.withAlpha (0.3f));
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::transparentBlack);
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonBackgroundColourId, panel);
    keyboard.setColour (juce::MidiKeyboardComponent::upDownButtonArrowColourId, ember);
    keyboard.setWantsKeyboardFocus (false);
    addAndMakeVisible (keyboard);

    setSize (W, H);
    showPage (0);
    startTimerHz (30);
}

LowFlowEditor::~LowFlowEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void LowFlowEditor::caption (juce::Label& l, const juce::String& t)
{
    l.setText (t.toUpperCase(), juce::dontSendNotification);
    l.setFont (mono (10.0f, false, 0.22f));
    l.setColour (juce::Label::textColourId, dim);
    addAndMakeVisible (l);
}

void LowFlowEditor::addKnob (Knob& k, const juce::String& id, const juce::String& name, juce::Colour accent)
{
    k.slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    k.slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 80, 15);
    k.slider.setColour (juce::Slider::rotarySliderFillColourId, accent);
    k.slider.setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    addAndMakeVisible (k.slider);
    k.attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (proc.apvts, id, k.slider);
    caption (k.label, name);
    k.label.setJustificationType (juce::Justification::centred);
}

void LowFlowEditor::showPage (int newPage)
{
    page = newPage;
    const bool main = page == 0;
    for (juce::Component* c : { (juce::Component*) &envelope, (juce::Component*) &envReadout, (juce::Component*) &scView,
                                (juce::Component*) &scOn, (juce::Component*) &scBend, (juce::Component*) &scName,
                                (juce::Component*) &monoBtn, (juce::Component*) &legatoBtn, (juce::Component*) &lockBtn })
        c->setVisible (main);
    for (auto* b : shapeButtons) b->setVisible (main);
    for (auto* k : { &scDepth, &scShift, &cutoff, &reso, &contour, &glide, &width, &volume, &brk })
    {
        k->slider.setVisible (main);
        k->label.setVisible (main);
    }
    for (auto* c : cards) c->setVisible (! main);
    if (! main) layoutCards();
    repaint();
}

void LowFlowEditor::layoutCards (FxCard* except)
{
    const auto a = fxArea();
    const int gap = 10;
    const int cw = (a.getWidth() - gap * (NumFx - 1)) / NumFx;
    for (auto* c : cards)
        if (c != except)
            c->setBounds (a.getX() + c->slot * (cw + gap), a.getY(), cw, a.getHeight());
}

void LowFlowEditor::cardDragged (FxCard& card)
{
    const auto a = fxArea();
    const int gap = 10;
    const int cw = (a.getWidth() - gap * (NumFx - 1)) / NumFx;
    const int target = juce::jlimit (0, NumFx - 1, (card.getBounds().getCentreX() - a.getX()) / (cw + gap));
    if (target == card.slot) return;
    // shift the others to make room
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

void LowFlowEditor::cardDropped (FxCard&)
{
    layoutCards();
}

void LowFlowEditor::updatePresetLabels()
{
    const int idx = proc.getPresetIndex();
    const auto& p = presets()[(size_t) idx];
    presetName.setButtonText (juce::String (p.name).toUpperCase());
    presetSub.setText (juce::String (categoryNames()[(size_t) p.category]).toUpperCase() + "   " + genreList (p.genres), juce::dontSendNotification);
    starButton.setButtonText (proc.isFavourite (idx) ? juce::String::fromUTF8 ("\xe2\x98\x85") : juce::String::fromUTF8 ("\xe2\x98\x86"));
    starButton.setColour (juce::TextButton::textColourOffId, proc.isFavourite (idx) ? ember : text);
}

void LowFlowEditor::timerCallback()
{
    if (proc.getPresetIndex() != lastPreset)
    {
        lastPreset = proc.getPresetIndex();
        updatePresetLabels();
        if (browser != nullptr) browser->repaint();
    }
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
    }
}

void LowFlowEditor::drawPanel (juce::Graphics& g, juce::Rectangle<int> r, const juce::String& title)
{
    auto f = r.toFloat();
    g.setColour (panel.withAlpha (0.92f));
    g.fillRoundedRectangle (f, 10.0f);
    g.setColour (panelEdge);
    g.drawRoundedRectangle (f.reduced (0.5f), 10.0f, 1.0f);
    g.setColour (text);
    g.setFont (mono (10.5f, true, 0.3f));
    g.drawText (title, r.getX() + 14, r.getY() + 8, 200, 14, juce::Justification::centredLeft);
}

void LowFlowEditor::paint (juce::Graphics& g)
{
    const auto bounds = getLocalBounds();
    g.fillAll (bg);
    juce::ColourGradient lift (bgLift, (float) bounds.getCentreX(), 40.0f, bg, (float) bounds.getCentreX(), (float) H * 0.9f, true);
    g.setGradientFill (lift);
    g.fillRect (bounds);
    drawHalftone (g, bounds.withTrimmedTop (bounds.getHeight() / 2), 9.0f);

    g.setOpacity (1.0f);
    g.drawImage (icon, juce::Rectangle<float> (22.0f, 18.0f, 46.0f, 46.0f), juce::RectanglePlacement::centred);
    const float wmH = 30.0f, wmW = wmH * (float) wordmark.getWidth() / (float) std::max (1, wordmark.getHeight());
    g.drawImage (wordmark, juce::Rectangle<float> (80.0f, 26.0f, wmW, wmH), juce::RectanglePlacement::centred);
    g.setColour (panelEdge);
    g.fillRect (80.0f + wmW + 16.0f, 20.0f, 1.0f, 44.0f);

    if (page == 0)
    {
        drawPanel (g, { 24, 92, 560, 248 }, "ENVELOPE");
        drawPanel (g, { 596, 92, 360, 248 }, "SIDECHAIN");
        drawPanel (g, { 24, 350, 932, 134 }, "SHAPE");
        g.setColour (ember.withAlpha (0.25f));
        g.fillRect (776, 362, 1, 110);
    }
    else
    {
        g.setColour (text);
        g.setFont (mono (10.5f, true, 0.3f));
        g.drawText ("FX RACK", 24, 92, 200, 14, juce::Justification::centredLeft);
        g.setFont (mono (9.5f, false, 0.2f));
        g.setColour (dim);
        g.drawText ("SIGNAL FLOWS LEFT TO RIGHT  -  DRAG A CARD BY ITS TOP TO REORDER", 130, 92, 520, 14, juce::Justification::centredLeft);
    }

    g.setFont (mono (9.5f, false, 0.28f));
    g.setColour (faint);
    g.drawText ("LF / 002", W - 324, 4, 300, 12, juce::Justification::centredRight);
    g.drawText ("DEEP SYNTH BASS  -  HOUSE / DANCE", W - 324, H - 18, 300, 12, juce::Justification::centredRight);
}

void LowFlowEditor::resized()
{
    // header
    soundCaption.setBounds (362, 12, 120, 14);
    presetName.setBounds (362, 28, 250, 32);
    presetSub.setBounds (362, 62, 420, 14);
    prevButton.setBounds (618, 28, 30, 32);
    nextButton.setBounds (650, 28, 30, 32);
    starButton.setBounds (684, 28, 32, 32);
    mainTab.setBounds (726, 28, 62, 32);
    fxTab.setBounds (792, 28, 50, 32);
    browseButton.setBounds (W - 24 - 104, 24, 104, 40);

    // envelope + sidechain
    envelope.setBounds (24, 112, 560, 200);
    envReadout.setBounds (38, 316, 540, 16);
    scOn.setBounds (720, 96, 120, 22);
    scBend.setBounds (846, 96, 100, 22);
    scView.setBounds (610, 124, 236, 120);
    scDepth.label.setBounds (854, 120, 96, 12);
    scDepth.slider.setBounds (854, 132, 96, 56);
    scShift.label.setBounds (854, 190, 96, 12);
    scShift.slider.setBounds (854, 202, 96, 56);
    scName.setBounds (610, 264, 340, 14);
    const int bw = 34;
    for (int i = 0; i < shapeButtons.size(); ++i)
        shapeButtons[i]->setBounds (610 + i * (bw + 2), 290, i == numScShapes ? 52 : bw, 28);

    // shape row
    int x = 36;
    for (auto* k : { &cutoff, &reso, &contour, &glide, &width, &volume })
    {
        k->label.setBounds (x, 372, 88, 12);
        k->slider.setBounds (x, 386, 88, 90);
        x += 92;
    }
    monoBtn.setBounds (600, 380, 160, 24);
    legatoBtn.setBounds (600, 410, 160, 24);
    lockBtn.setBounds (600, 440, 170, 24);
    brk.label.setBounds (790, 366, 150, 14);
    brk.slider.setBounds (800, 380, 130, 100);

    keyboard.setBounds (24, 496, W - 48, 70);
    keyboard.setKeyWidth ((float) (W - 48) / 36.0f);
    if (page == 1) layoutCards();
}
