#pragma once
#include "PluginProcessor.h"
#include "LowFlowLook.h"

class LowFlowCanvas;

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
    juce::Rectangle<float> plot() const { return getLocalBounds().toFloat().reduced (14.0f, 14.0f).withTrimmedBottom (10.0f); }
    LowFlowProcessor& proc;
    Handle dragging = None, hover = None;
    float curveAtDown = 0.0f;
};

//==============================================================================
// One beat of the sidechain shape; draw on it to make your own
class SidechainView : public juce::Component, public juce::SettableTooltipClient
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
// The sound name plate: live waveform behind the name; click to browse, star to save
class SoundPlate : public juce::Component, public juce::SettableTooltipClient
{
public:
    SoundPlate (LowFlowProcessor& p, std::function<void()> onBrowse) : proc (p), browse (std::move (onBrowse)) {}
    void paint (juce::Graphics&) override;
    void mouseUp (const juce::MouseEvent&) override;
private:
    juce::Rectangle<float> starArea() const { return { (float) getWidth() - 40.0f, 8.0f, 30.0f, 26.0f }; }
    LowFlowProcessor& proc;
    std::function<void()> browse;
};

//==============================================================================
class FxCard : public juce::Component
{
public:
    FxCard (LowFlowCanvas& owner, LowFlowProcessor& p, int fxId);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    bool isOn() const { return onButton.getToggleState(); }
    int fxId;
    int slot = 0;
private:
    LowFlowCanvas& owner;
    juce::ToggleButton onButton { "ON" };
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
class LowFlowEditor : public juce::AudioProcessorEditor
{
public:
    explicit LowFlowEditor (LowFlowProcessor&);
    ~LowFlowEditor() override;
    void paint (juce::Graphics&) override;
    void resized() override {}

    void setUiScale (float s);
    float getUiScale() const { return uiScale; }
    static constexpr int designW = 1200, designH = 800;

private:
    LowFlowProcessor& proc;
    LowFlowLook look;
    std::unique_ptr<juce::PropertiesFile> props;
    std::unique_ptr<LowFlowCanvas> canvas;
    juce::TooltipWindow tooltips { this, 650 };
    float uiScale = 0.8f;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LowFlowEditor)
};
