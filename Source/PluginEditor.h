#pragma once
#include "PluginProcessor.h"
#include "LowFlowLook.h"

class LowFlowEditor;

//==============================================================================
// ADSR graph you drag directly. Drag the middle of the decay to bend it.
class EnvelopeGraph : public juce::Component
{
public:
    explicit EnvelopeGraph (LowFlowProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
private:
    enum Handle { None, AttackH, DecayH, ReleaseH, CurveH };
    struct Pts { juce::Point<float> start, peak, decayEnd, sustainEnd, releaseEnd, curveMid; };
    Pts points() const;
    Handle hit (juce::Point<float>) const;
    float get (const char* id) const;
    void set (const char* id, float v);
    void gesture (bool begin);
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced (14.0f, 16.0f).withTrimmedTop (8.0f); }
    LowFlowProcessor& proc;
    Handle dragging = None, hover = None;
    float curveAtDown = 0.0f;
};

//==============================================================================
// One beat of the sidechain shape; draw on it when the shape is DRAWN
class SidechainView : public juce::Component
{
public:
    explicit SidechainView (LowFlowProcessor& p) : proc (p) {}
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent& e) override { drawAt (e); }
    void mouseDrag (const juce::MouseEvent& e) override { drawAt (e); }
private:
    void drawAt (const juce::MouseEvent&);
    LowFlowProcessor& proc;
};

//==============================================================================
class FxCard : public juce::Component
{
public:
    FxCard (LowFlowEditor& owner, LowFlowProcessor& p, int fxId);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    int fxId;
    int slot = 0;
private:
    LowFlowEditor& owner;
    juce::ToggleButton onButton { "On" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> onAttach;
    std::array<juce::Slider, 3> knobs;
    std::array<juce::Label, 3> labels;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 3> attach;
    juce::ComponentDragger dragger;
    bool draggingCard = false;
};

//==============================================================================
class PresetBrowser : public juce::Component, private juce::ListBoxModel
{
public:
    PresetBrowser (LowFlowProcessor& p, std::function<void()> onClose);
    void paint (juce::Graphics&) override;
    void resized() override;
    void refresh();
private:
    int getNumRows() override { return (int) visible.size(); }
    void paintListBoxItem (int row, juce::Graphics&, int w, int h, bool selected) override;
    void listBoxItemClicked (int row, const juce::MouseEvent&) override;
    void listBoxItemDoubleClicked (int row, const juce::MouseEvent&) override;
    LowFlowProcessor& proc;
    std::function<void()> closeFn;
    juce::ListBox list { "sounds", this };
    juce::OwnedArray<juce::TextButton> catButtons;
    juce::ComboBox genreBox;
    juce::TextButton closeButton { "DONE" };
    std::vector<int> visible;
    int category = -1; // -1 all, -2 favourites
};

//==============================================================================
class LowFlowEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit LowFlowEditor (LowFlowProcessor&);
    ~LowFlowEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override;

    // FX card reordering
    void cardDragged (FxCard& card);
    void cardDropped (FxCard& card);
    void layoutCards (FxCard* except = nullptr);
    juce::Rectangle<int> fxArea() const { return { 24, 112, getWidth() - 48, 360 }; }

private:
    void timerCallback() override;
    void showPage (int page);
    void updatePresetLabels();

    struct Knob
    {
        juce::Slider slider;
        juce::Label label;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
    };
    void addKnob (Knob& k, const juce::String& id, const juce::String& name, juce::Colour accent);
    void caption (juce::Label& l, const juce::String& t);
    void drawPanel (juce::Graphics&, juce::Rectangle<int>, const juce::String& title);

    LowFlowProcessor& proc;
    LowFlowLook look;
    juce::TooltipWindow tooltips { this, 600 };
    juce::Image wordmark, icon;

    // header
    juce::Label soundCaption, presetSub;
    juce::TextButton presetName, prevButton { "<" }, nextButton { ">" }, starButton, browseButton { "BROWSE" };
    juce::TextButton mainTab { "MAIN" }, fxTab { "FX" };

    // main page
    EnvelopeGraph envelope;
    juce::Label envReadout;
    SidechainView scView;
    juce::ToggleButton scOn { "Sidechain" }, scBend { "Bend" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> scOnA, scBendA;
    juce::OwnedArray<juce::TextButton> shapeButtons;
    juce::Label scName;
    Knob scDepth, scShift;
    Knob cutoff, reso, contour, glide, width, volume, brk;
    juce::ToggleButton monoBtn { "Mono" }, legatoBtn { "Legato" }, lockBtn { "Lock settings" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoA, legatoA, lockA;

    // fx page
    juce::OwnedArray<FxCard> cards;

    juce::MidiKeyboardComponent keyboard;
    std::unique_ptr<PresetBrowser> browser;
    int page = 0;
    int lastPreset = -1;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowFlowEditor)
};
