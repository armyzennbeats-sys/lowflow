#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace lowflow;

namespace
{
    juce::AudioParameterFloatAttributes pct()
    {
        return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; });
    }
    juce::AudioParameterFloatAttributes ms()
    {
        return juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        {
            return v < 1.0f ? juce::String (juce::roundToInt (v * 1000.0f)) + " ms" : juce::String (v, 2) + " s";
        });
    }
}

juce::String LowFlowProcessor::fxPrefix (int id)
{
    static const char* p[] = { "ero", "dist", "dly", "rev", "cho", "pha" };
    return p[juce::jlimit (0, NumFx - 1, id)];
}

LowFlowProcessor::LowFlowProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "LowFlow", createLayout())
{
    for (int i = 0; i < NumFx; ++i) fxOrder[(size_t) i] = i;
    for (int i = 0; i < 16; ++i) scCustom[(size_t) i] = i < 2 ? 0.0f : std::min (1.0f, (float) (i - 1) / 6.0f);

    juce::PropertiesFile::Options o;
    o.applicationName = "LowFlow";
    o.filenameSuffix = ".settings";
    o.folderName = "LowFlow";
    o.osxLibrarySubFolder = "Application Support";
    settingsFile = std::make_unique<juce::PropertiesFile> (o);
    loadFavourites();

    lastPresetSeen = getPresetIndex();
    startTimerHz (15);
}

LowFlowProcessor::~LowFlowProcessor() { stopTimer(); }

juce::AudioProcessorValueTreeState::ParameterLayout LowFlowProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;
    const auto& first = presets().front().shape;

    l.add (std::make_unique<AudioParameterInt>   (ParameterID { "preset", 1 }, "Sound", 0, (int) presets().size() - 1, 0));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "cutoff", 1 }, "Cutoff", NormalisableRange<float> (30.f, 12000.f, 0.f, 0.25f), first.cutoff,
               AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return v >= 1000.f ? String (v / 1000.f, 1) + " kHz" : String (roundToInt (v)) + " Hz"; })));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "reso", 1 }, "Resonance", NormalisableRange<float> (0.f, 1.f), first.reso, pct()));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "contour", 1 }, "Contour", NormalisableRange<float> (0.f, 2.f), first.contour, pct()));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "attack", 1 }, "Attack", NormalisableRange<float> (0.0005f, 1.0f, 0.f, 0.3f), first.attack, ms()));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "decay", 1 }, "Decay", NormalisableRange<float> (0.02f, 3.0f, 0.f, 0.4f), first.decay, ms()));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "sustain", 1 }, "Sustain", NormalisableRange<float> (0.f, 1.f), first.sustain, pct()));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "release", 1 }, "Release", NormalisableRange<float> (0.005f, 2.0f, 0.f, 0.35f), first.release, ms()));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "curve", 1 }, "Decay bend", NormalisableRange<float> (-1.f, 1.f), first.curve));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "glide", 1 }, "Glide", NormalisableRange<float> (1.f, 400.f, 0.f, 0.5f), first.glide,
               AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " ms"; })));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "width", 1 }, "Width", NormalisableRange<float> (0.f, 1.f), first.width, pct()));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "mono", 1 }, "Mono", first.mono));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "legato", 1 }, "Legato", first.legato));
    l.add (std::make_unique<AudioParameterBool>  (ParameterID { "lock", 1 }, "Lock settings", false));
    l.add (std::make_unique<AudioParameterFloat> (ParameterID { "volume", 1 }, "Volume", NormalisableRange<float> (-36.f, 6.f), 0.f,
               AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " dB"; })));

    StringArray shapes;
    for (int i = 0; i <= numScShapes; ++i) shapes.add (scShapeName (i));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "sc_on", 1 }, "Sidechain", true));
    l.add (std::make_unique<AudioParameterChoice> (ParameterID { "sc_shape", 1 }, "Sidechain shape", shapes, 0));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "sc_depth", 1 }, "Sidechain depth", NormalisableRange<float> (0.f, 1.f), 0.6f, pct()));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "sc_shift", 1 }, "Sidechain shift", NormalisableRange<float> (0.f, 1.f), 0.0f, pct()));
    l.add (std::make_unique<AudioParameterBool>   (ParameterID { "sc_bend", 1 }, "Bend (lows only)", true));
    l.add (std::make_unique<AudioParameterFloat>  (ParameterID { "break", 1 }, "Break", NormalisableRange<float> (0.f, 1.f), 0.0f, pct()));

    for (int i = 0; i < NumFx; ++i)
    {
        const auto p = fxPrefix (i);
        const String name = String (fxName (i)).toLowerCase();
        l.add (std::make_unique<AudioParameterBool>  (ParameterID { p + "_on", 1 }, name + " on", false));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { p + "_a", 1 }, name + " A", NormalisableRange<float> (0.f, 1.f), i == Delay ? 0.25f : 0.5f, pct()));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { p + "_b", 1 }, name + " B", NormalisableRange<float> (0.f, 1.f), 0.4f, pct()));
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { p + "_mix", 1 }, name + " mix", NormalisableRange<float> (0.f, 1.f), i == Distortion || i == Erosion ? 0.5f : 0.25f, pct()));
    }
    return l;
}

//==============================================================================
int LowFlowProcessor::getPresetIndex() const
{
    return juce::jlimit (0, (int) presets().size() - 1, (int) apvts.getRawParameterValue ("preset")->load());
}

void LowFlowProcessor::setPresetIndex (int index)
{
    const int n = (int) presets().size();
    index = ((index % n) + n) % n;
    if (auto* p = apvts.getParameter ("preset"))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) index));
        p->endChangeGesture();
    }
}

void LowFlowProcessor::applyPresetShape (int index)
{
    const auto& s = presets()[(size_t) index].shape;
    auto set = [this] (const char* id, float v)
    {
        if (auto* p = apvts.getParameter (id))
        {
            p->beginChangeGesture();
            p->setValueNotifyingHost (p->convertTo0to1 (v));
            p->endChangeGesture();
        }
    };
    set ("cutoff", s.cutoff); set ("reso", s.reso); set ("contour", s.contour);
    set ("attack", s.attack); set ("decay", s.decay); set ("sustain", s.sustain);
    set ("release", s.release); set ("curve", s.curve); set ("glide", s.glide);
    set ("width", s.width); set ("mono", s.mono ? 1.0f : 0.0f); set ("legato", s.legato ? 1.0f : 0.0f);
}

void LowFlowProcessor::timerCallback()
{
    const int idx = getPresetIndex();
    if (idx != lastPresetSeen)
    {
        lastPresetSeen = idx;
        const bool locked = apvts.getRawParameterValue ("lock")->load() > 0.5f;
        if (suppressShapeOnce) suppressShapeOnce = false;
        else if (! locked) applyPresetShape (idx);
    }
}

bool LowFlowProcessor::isFavourite (int index) const
{
    return favourites.contains (juce::String (presets()[(size_t) index].name));
}

void LowFlowProcessor::toggleFavourite (int index)
{
    const juce::String name (presets()[(size_t) index].name);
    if (favourites.contains (name)) favourites.removeString (name);
    else favourites.add (name);
    saveFavourites();
}

void LowFlowProcessor::loadFavourites()
{
    favourites = juce::StringArray::fromTokens (settingsFile->getValue ("favourites"), "|", "");
    favourites.removeEmptyStrings();
}

void LowFlowProcessor::saveFavourites()
{
    settingsFile->setValue ("favourites", favourites.joinIntoString ("|"));
    settingsFile->saveIfNeeded();
}

std::array<int, NumFx> LowFlowProcessor::getFxOrder() const
{
    std::array<int, NumFx> o {};
    for (int i = 0; i < NumFx; ++i) o[(size_t) i] = fxOrder[(size_t) i].load();
    return o;
}

void LowFlowProcessor::setFxOrder (const std::array<int, NumFx>& order)
{
    for (int i = 0; i < NumFx; ++i) fxOrder[(size_t) i] = order[(size_t) i];
}

std::array<float, 16> LowFlowProcessor::getScCustom() const
{
    std::array<float, 16> o {};
    for (int i = 0; i < 16; ++i) o[(size_t) i] = scCustom[(size_t) i].load();
    return o;
}

void LowFlowProcessor::setScCustom (const std::array<float, 16>& pts)
{
    for (int i = 0; i < 16; ++i) scCustom[(size_t) i] = juce::jlimit (0.0f, 1.0f, pts[(size_t) i]);
}

//==============================================================================
Controls LowFlowProcessor::readControls() const
{
    auto get = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    Controls c;
    c.cutoff = get ("cutoff"); c.reso = get ("reso"); c.contour = get ("contour");
    c.attack = get ("attack"); c.decay = get ("decay"); c.sustain = get ("sustain");
    c.release = get ("release"); c.curve = get ("curve"); c.glideMs = get ("glide");
    c.width = get ("width"); c.mono = get ("mono") > 0.5f; c.legato = get ("legato") > 0.5f;
    return c;
}

FxParams LowFlowProcessor::readFx (int id) const
{
    const auto p = fxPrefix (id);
    FxParams f;
    f.on  = apvts.getRawParameterValue (p + "_on")->load() > 0.5f;
    f.a   = apvts.getRawParameterValue (p + "_a")->load();
    f.b   = apvts.getRawParameterValue (p + "_b")->load();
    f.mix = apvts.getRawParameterValue (p + "_mix")->load();
    return f;
}

void LowFlowProcessor::prepareToPlay (double sr, int maxBlock)
{
    sampleRate = sr;
    synth.prepare (sr);
    juce::dsp::ProcessSpec spec { sr, (juce::uint32) std::max (1, maxBlock), 2 };
    erosion.prepare (sr); distortion.prepare (sr); delay.prepare (sr); reverb.prepare (sr);
    chorus.prepare (spec); phaser.prepare (spec);
    bendLow.prepare (spec); bendHigh.prepare (spec);
    bendLow.setType (juce::dsp::LinkwitzRileyFilterType::lowpass);
    bendHigh.setType (juce::dsp::LinkwitzRileyFilterType::highpass);
    bendLow.setCutoffFrequency (160.0f); bendHigh.setCutoffFrequency (160.0f);
    breakHp.prepare (spec);
    breakHp.setType (juce::dsp::StateVariableTPTFilterType::highpass);
    breakHp.setResonance (0.9f);
    scGainSmoothed = 1.0f;
}

bool LowFlowProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

void LowFlowProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    buffer.clear();
    keyboardState.processNextMidiBuffer (midi, 0, n, true);

    auto controls = readControls();
    const auto& engine = presets()[(size_t) getPresetIndex()].engine;
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getWritePointer (1);

    // --- synth, split at each MIDI event
    int pos = 0;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int at = juce::jlimit (0, n, meta.samplePosition);
        if (at > pos) { synth.render (L + pos, R + pos, at - pos, engine, controls); pos = at; }
        if (m.isNoteOn()) synth.noteOn (m.getNoteNumber(), m.getFloatVelocity(), controls);
        else if (m.isNoteOff()) synth.noteOff (m.getNoteNumber(), controls);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) synth.allNotesOff();
        else if (m.isPitchWheel()) controls.pitchBend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
    }
    if (pos < n) synth.render (L + pos, R + pos, n - pos, engine, controls);
    midi.clear();

    // --- where are we in the bar?
    double bpm = 124.0, ppq = 0.0;
    bool playing = false;
    if (auto* ph = getPlayHead())
        if (auto p = ph->getPosition())
        {
            if (auto b = p->getBpm()) bpm = *b;
            if (p->getIsPlaying()) if (auto q = p->getPpqPosition()) { ppq = *q; playing = true; }
        }
    bpm = juce::jlimit (20.0, 400.0, bpm);
    const double ppqPerSample = bpm / 60.0 / sampleRate;
    if (! playing) { ppq = freePpq; freePpq += n * ppqPerSample; } // free-running pump while stopped
    else freePpq = ppq;

    // --- FX rack in the chosen order
    for (int slot = 0; slot < NumFx; ++slot)
    {
        const int id = fxOrder[(size_t) slot].load();
        const auto f = readFx (id);
        if (! f.on) continue;
        switch (id)
        {
            case Erosion:    erosion.process (buffer, f); break;
            case Distortion: distortion.process (buffer, f); break;
            case Delay:      delay.process (buffer, f, bpm); break;
            case Reverb:     reverb.process (buffer, f); break;
            case Chorus:     chorus.process (buffer, f); break;
            case Phaser:     phaser.process (buffer, f); break;
            default: break;
        }
    }

    // --- BREAK: high-pass sweep, and the sidechain fades out at the same time
    const float brk = apvts.getRawParameterValue ("break")->load();
    if (brk > 0.002f)
    {
        breakHp.setCutoffFrequency (20.0f * std::pow (45.0f, brk));
        juce::dsp::AudioBlock<float> block (buffer);
        breakHp.process (juce::dsp::ProcessContextReplacing<float> (block));
    }

    // --- built-in sidechain, locked to the quarter note
    const bool scOn = apvts.getRawParameterValue ("sc_on")->load() > 0.5f;
    const float depth = apvts.getRawParameterValue ("sc_depth")->load() * std::max (0.0f, 1.0f - brk * 4.0f);
    const int shape = (int) apvts.getRawParameterValue ("sc_shape")->load();
    const float shift = apvts.getRawParameterValue ("sc_shift")->load();
    const bool bend = apvts.getRawParameterValue ("sc_bend")->load() > 0.5f;
    const auto custom = getScCustom();
    const float smooth = 1.0f - std::exp (-1.0f / (0.0015f * (float) sampleRate));
    for (int i = 0; i < n; ++i)
    {
        const float ph = (float) (ppq + i * ppqPerSample) - shift;
        const float target = (scOn && depth > 0.0f) ? 1.0f - depth * (1.0f - scShape (shape, ph, custom)) : 1.0f;
        scGainSmoothed += smooth * (target - scGainSmoothed);
        for (int ch = 0; ch < 2; ++ch)
        {
            float x = buffer.getSample (ch, i);
            if (bend)
            {
                const float lo = bendLow.processSample (ch, x);
                const float hi = bendHigh.processSample (ch, x);
                x = lo * scGainSmoothed + hi;
            }
            else x *= scGainSmoothed;
            buffer.setSample (ch, i, x);
        }
    }
    scPhase = (float) ((ppq - shift) - std::floor (ppq - shift));
    scGainNow = scGainSmoothed;

    // --- width (mid/side) and volume
    const float width = apvts.getRawParameterValue ("width")->load() * 2.0f;
    const float vol = juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("volume")->load());
    for (int i = 0; i < n; ++i)
    {
        const float m = 0.5f * (L[i] + R[i]), s = 0.5f * (L[i] - R[i]) * width;
        L[i] = juce::jlimit (-2.0f, 2.0f, (m + s) * vol);
        R[i] = juce::jlimit (-2.0f, 2.0f, (m - s) * vol);
    }
}

//==============================================================================
void LowFlowProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    juce::StringArray order, pts;
    for (auto v : getFxOrder()) order.add (juce::String (v));
    for (auto v : getScCustom()) pts.add (juce::String (v, 3));
    state.setProperty ("fxOrder", order.joinIntoString (","), nullptr);
    state.setProperty ("scCustom", pts.joinIntoString (","), nullptr);
    if (auto xml = state.createXml())
        copyXmlToBinary (*xml, destData);
}

void LowFlowProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
    {
        if (! xml->hasTagName (apvts.state.getType())) return;
        auto tree = juce::ValueTree::fromXml (*xml);
        const auto order = juce::StringArray::fromTokens (tree.getProperty ("fxOrder").toString(), ",", "");
        if (order.size() == NumFx)
        {
            std::array<int, NumFx> o {};
            std::array<bool, NumFx> seen {};
            bool ok = true;
            for (int i = 0; i < NumFx; ++i)
            {
                o[(size_t) i] = order[i].getIntValue();
                if (o[(size_t) i] < 0 || o[(size_t) i] >= NumFx || seen[(size_t) o[(size_t) i]]) ok = false;
                else seen[(size_t) o[(size_t) i]] = true;
            }
            if (ok) setFxOrder (o);
        }
        const auto pts = juce::StringArray::fromTokens (tree.getProperty ("scCustom").toString(), ",", "");
        if (pts.size() == 16)
        {
            std::array<float, 16> c {};
            for (int i = 0; i < 16; ++i) c[(size_t) i] = pts[i].getFloatValue();
            setScCustom (c);
        }
        apvts.replaceState (tree);
        // the saved knobs win over the preset's starting shape when a project is reopened
        lastPresetSeen = getPresetIndex();
    }
}

juce::AudioProcessorEditor* LowFlowProcessor::createEditor()
{
    return new LowFlowEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new LowFlowProcessor();
}
