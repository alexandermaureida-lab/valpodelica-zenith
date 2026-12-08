#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "PluginProcessor.h"

// ============================================================================
//  Look & Feel neón / HUD
// ============================================================================
class ZenithLookAndFeel : public juce::LookAndFeel_V4
{
public:
    ZenithLookAndFeel();
    juce::Colour accent { 0xff00e5ff };

    static juce::Font mono (float h, bool bold = false);

    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos,
                           float startAngle, float endAngle, juce::Slider&) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool over, bool down) override;
    void drawButtonText (juce::Graphics&, juce::TextButton&, bool over, bool down) override;
    juce::Font getPopupMenuFont() override { return mono (14.0f); }
    void drawPopupMenuBackground (juce::Graphics&, int w, int h) override;
    void drawPopupMenuItem (juce::Graphics&, const juce::Rectangle<int>&, bool isSeparator, bool isActive,
                            bool isHighlighted, bool isTicked, bool hasSubMenu, const juce::String& text,
                            const juce::String& shortcut, const juce::Drawable* icon, const juce::Colour* textColour) override;
    void drawPopupMenuSectionHeader (juce::Graphics&, const juce::Rectangle<int>&, const juce::String&) override;
    void drawTooltip (juce::Graphics&, const juce::String& text, int w, int h) override;
    juce::Rectangle<int> getTooltipBounds (const juce::String& tipText, juce::Point<int> screenPos, juce::Rectangle<int> parentArea) override;
};

// ============================================================================
//  Perilla con etiqueta
// ============================================================================
class NeonKnob : public juce::Component
{
public:
    NeonKnob (juce::AudioProcessorValueTreeState& s, const juce::String& paramId,
              const juce::String& label, const juce::String& hint, const juce::String& tooltip, bool big);
    void resized() override;
    void paint (juce::Graphics&) override;

    juce::Slider slider;
private:
    juce::String label, hint;
    bool big;
    std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> attachment;
};

// ============================================================================
//  Osciloscopio
// ============================================================================
class ScopeView : public juce::Component
{
public:
    explicit ScopeView (ZenithAudioProcessor& p) : proc (p) { setOpaque (true); }
    void paint (juce::Graphics&) override;
    void tick() { proc.copyScope (data.data(), (int) data.size()); phase += 0.04f; repaint(); }
    juce::Colour accent { 0xff00e5ff };
private:
    ZenithAudioProcessor& proc;
    std::array<float, 2048> data {};
    float phase = 0.0f;
};

// ============================================================================
//  Matriz de operadores FM (visualiza el algoritmo del estilo)
// ============================================================================
class OperatorView : public juce::Component
{
public:
    explicit OperatorView (ZenithAudioProcessor& p) : proc (p) { setOpaque (true); }
    void paint (juce::Graphics&) override;
    void tick() { t += 1.0f / 30.0f; act = act * 0.7f + proc.getActivity() * 0.3f; repaint(); }
    juce::Colour accent { 0xff00e5ff };
private:
    ZenithAudioProcessor& proc;
    float t = 0.0f, act = 0.0f;
};

// ============================================================================
//  Editor
// ============================================================================
class ZenithAudioProcessorEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit ZenithAudioProcessorEditor (ZenithAudioProcessor&);
    ~ZenithAudioProcessorEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

    // nombre del producto en la cabecera (parte blanca + parte en acento)
    static inline juce::String nameMain { "ZENITH" }, nameAccent { "FM" };

private:
    void timerCallback() override;
    void showPresetMenu();
    void stepPreset (int delta);
    void refreshAccent();

    ZenithAudioProcessor& proc;
    ZenithLookAndFeel lnf;
    juce::TooltipWindow tooltips { this, 600 };

    juce::OwnedArray<juce::TextButton> styleButtons;
    juce::TextButton presetButton, prevButton { "<" }, nextButton { ">" }, mutateButton { "MUTATE" }, monoButton { "MONO" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> monoAttachment;

    ScopeView scope;
    OperatorView ops;

    std::unique_ptr<NeonKnob> kTimbre, kRatio, kMotion, kZap, kCutoff, kGlide;
    std::unique_ptr<NeonKnob> kDrive, kFold, kGrit, kWidth;
    std::unique_ptr<NeonKnob> kDelay, kVerb, kVolume;

    juce::Rectangle<int> rHeader, rStyles, rScope, rOps, rCore, rChar, rFx, rMaster;
    int shownStyle = -1;
    float meter = 0.0f;
    juce::Rectangle<int> meterArea;
    juce::Image logo, logoRed;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ZenithAudioProcessorEditor)
};
