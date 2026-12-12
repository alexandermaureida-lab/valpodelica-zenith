#include "PluginEditor.h"
#include "BinaryData.h"

using namespace zenith;

namespace
{
    const juce::Colour kBg0 { 0xff05070b };
    const juce::Colour kBg1 { 0xff0a0e15 };
    const juce::Colour kPanel { 0xff0b1017 };
    const juce::Colour kDim { 0xff5d6878 };
    const juce::Colour kText { 0xffc9d3e0 };

    juce::Font mono (float h, bool b = false) { return ZenithLookAndFeel::mono (h, b); }

    juce::Path chamfer (juce::Rectangle<float> r, float c)
    {
        juce::Path p;
        p.startNewSubPath (r.getX() + c, r.getY());
        p.lineTo (r.getRight(), r.getY());
        p.lineTo (r.getRight(), r.getBottom() - c);
        p.lineTo (r.getRight() - c, r.getBottom());
        p.lineTo (r.getX(), r.getBottom());
        p.lineTo (r.getX(), r.getY() + c);
        p.closeSubPath();
        return p;
    }

    void glowText (juce::Graphics& g, const juce::String& s, juce::Rectangle<int> r, juce::Justification j,
                   juce::Colour c, float spread = 2.0f)
    {
        g.setColour (c.withAlpha (0.10f));
        for (int dx = -2; dx <= 2; ++dx)
            for (int dy = -2; dy <= 2; ++dy)
                if (dx != 0 || dy != 0)
                    g.drawText (s, r.translated ((int) (dx * spread * 0.5f), (int) (dy * spread * 0.5f)), j, false);
        g.setColour (c);
        g.drawText (s, r, j, false);
    }

    void drawPanel (juce::Graphics& g, juce::Rectangle<int> ri, const juce::String& title,
                    const juce::String& code, juce::Colour accent)
    {
        auto r = ri.toFloat();
        auto p = chamfer (r, 10.0f);
        g.setGradientFill (juce::ColourGradient (kPanel.brighter (0.06f), r.getX(), r.getY(),
                                                 kPanel.darker (0.3f), r.getX(), r.getBottom(), false));
        g.fillPath (p);
        g.setColour (accent.withAlpha (0.22f));
        g.strokePath (p, juce::PathStrokeType (1.0f));

        // esquinas HUD
        g.setColour (accent.withAlpha (0.85f));
        const float L = 14.0f;
        g.drawLine (r.getRight() - L, r.getY() + 0.5f, r.getRight() - 0.5f, r.getY() + 0.5f, 1.6f);
        g.drawLine (r.getRight() - 0.5f, r.getY(), r.getRight() - 0.5f, r.getY() + L, 1.6f);
        g.drawLine (r.getX() + 0.5f, r.getBottom() - L, r.getX() + 0.5f, r.getBottom() - 0.5f, 1.6f);
        g.drawLine (r.getX(), r.getBottom() - 0.5f, r.getX() + L, r.getBottom() - 0.5f, 1.6f);

        // pestaña de título
        g.setFont (ZenithLookAndFeel::mono (10.5f, true).withExtraKerningFactor (0.18f));
        const int tw = (int) (title.length() * 8.2f) + 34;
        auto tab = juce::Rectangle<float> (r.getX() + 14.0f, r.getY() - 1.0f, (float) tw, 16.0f);
        juce::Path tp;
        tp.startNewSubPath (tab.getX(), tab.getY());
        tp.lineTo (tab.getRight(), tab.getY());
        tp.lineTo (tab.getRight() - 8.0f, tab.getBottom());
        tp.lineTo (tab.getX() + 8.0f, tab.getBottom());
        tp.closeSubPath();
        g.setColour (accent.withAlpha (0.16f));
        g.fillPath (tp);
        g.setColour (accent);
        g.drawText ("// " + title, tab.toNearestInt().translated (12, 0), juce::Justification::centredLeft, false);

        g.setColour (kDim);
        g.setFont (ZenithLookAndFeel::mono (9.5f));
        g.drawText (code, ri.withTrimmedRight (20).withHeight (16).translated (0, 2), juce::Justification::centredRight, false);
    }
}

// ============================================================================
//  LookAndFeel
// ============================================================================
ZenithLookAndFeel::ZenithLookAndFeel()
{
    setColour (juce::PopupMenu::backgroundColourId, kBg1);
    setColour (juce::PopupMenu::textColourId, kText);
    setColour (juce::TooltipWindow::textColourId, kText);
}

juce::Font ZenithLookAndFeel::mono (float h, bool bold)
{
    return juce::Font (juce::FontOptions (juce::Font::getDefaultMonospacedFontName(), h,
                                          bold ? juce::Font::bold : juce::Font::plain));
}

void ZenithLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos,
                                          float a0, float a1, juce::Slider& s)
{
    const auto bounds = juce::Rectangle<int> (x, y, w, h).toFloat().reduced (3.0f);
    const float R = juce::jmin (bounds.getWidth(), bounds.getHeight()) * 0.5f;
    const auto c = bounds.getCentre();
    const float ang = a0 + pos * (a1 - a0);
    const bool over = s.isMouseOverOrDragging();

    // marcas exteriores
    const int ticks = 31;
    for (int i = 0; i < ticks; ++i)
    {
        const float f = (float) i / (float) (ticks - 1);
        const float a = a0 + f * (a1 - a0);
        const bool lit = f <= pos + 1.0e-4f;
        const bool major = (i % 5) == 0;
        const float r0 = R * (major ? 0.86f : 0.90f), r1 = R;
        g.setColour (lit ? accent.withAlpha (major ? 1.0f : 0.75f) : juce::Colour (0xff1e2632));
        juce::Point<float> p0 (c.x + r0 * std::sin (a), c.y - r0 * std::cos (a));
        juce::Point<float> p1 (c.x + r1 * std::sin (a), c.y - r1 * std::cos (a));
        g.drawLine ({ p0, p1 }, major ? 1.8f : 1.1f);
    }

    // pista y arco de valor
    const float ar = R * 0.74f, th = juce::jmax (2.5f, R * 0.075f);
    juce::Path track;
    track.addCentredArc (c.x, c.y, ar, ar, 0.0f, a0, a1, true);
    g.setColour (juce::Colour (0xff141a23));
    g.strokePath (track, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));

    if (pos > 0.001f)
    {
        juce::Path val;
        val.addCentredArc (c.x, c.y, ar, ar, 0.0f, a0, ang, true);
        g.setColour (accent.withAlpha (0.10f));
        g.strokePath (val, juce::PathStrokeType (th * 3.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent.withAlpha (0.25f));
        g.strokePath (val, juce::PathStrokeType (th * 2.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (accent);
        g.strokePath (val, juce::PathStrokeType (th, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
    }

    // cuerpo
    const float br = R * 0.58f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff1b222d), c.x, c.y - br,
                                             juce::Colour (0xff07090d), c.x, c.y + br, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f);
    g.setColour (over ? accent.withAlpha (0.7f) : juce::Colour (0xff2a3340));
    g.drawEllipse (c.x - br, c.y - br, br * 2.0f, br * 2.0f, 1.2f);
    g.setColour (juce::Colour (0x10ffffff));
    g.drawEllipse (c.x - br * 0.8f, c.y - br * 0.8f, br * 1.6f, br * 1.6f, 0.8f);

    // puntero
    const float pr = br * 0.80f;
    juce::Point<float> pd (c.x + pr * std::sin (ang), c.y - pr * std::cos (ang));
    g.setColour (accent.withAlpha (0.3f));
    g.fillEllipse (pd.x - 4.5f, pd.y - 4.5f, 9.0f, 9.0f);
    g.setColour (juce::Colours::white);
    g.fillEllipse (pd.x - 2.0f, pd.y - 2.0f, 4.0f, 4.0f);

    // valor
    g.setColour (over ? juce::Colours::white : kText);
    g.setFont (mono (juce::jmax (9.5f, R * 0.25f), true));
    g.drawText (s.getTextFromValue (s.getValue()),
                juce::Rectangle<float> (c.x - br, c.y - br * 0.5f, br * 2.0f, br).toNearestInt(),
                juce::Justification::centred, false);
}

void ZenithLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool over, bool down)
{
    auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    const auto& props = b.getProperties();
    const juce::Colour col = props.contains ("col") ? juce::Colour ((juce::uint32) (juce::int64) props["col"]) : accent;
    const bool on = b.getToggleState();
    auto p = chamfer (r, 6.0f);

    g.setColour (on ? col.withAlpha (0.16f) : juce::Colour (0xff0b1017));
    g.fillPath (p);
    if (down) { g.setColour (col.withAlpha (0.25f)); g.fillPath (p); }
    g.setColour (on ? col : (over ? col.withAlpha (0.6f) : juce::Colour (0xff222b38)));
    g.strokePath (p, juce::PathStrokeType (on ? 1.4f : 1.0f));

    if (props.contains ("col"))
    {
        // LED inferior
        auto led = juce::Rectangle<float> (r.getX() + 10.0f, r.getBottom() - 4.0f, r.getWidth() - 20.0f, 2.0f);
        g.setColour (on ? col : col.withAlpha (0.18f));
        g.fillRect (led);
        if (on) { g.setColour (col.withAlpha (0.25f)); g.fillRect (led.expanded (0.0f, 2.0f)); }
    }
}

void ZenithLookAndFeel::drawButtonText (juce::Graphics& g, juce::TextButton& b, bool over, bool)
{
    const auto& props = b.getProperties();
    const juce::Colour col = props.contains ("col") ? juce::Colour ((juce::uint32) (juce::int64) props["col"]) : accent;
    const bool on = b.getToggleState();
    auto r = b.getLocalBounds();

    g.setColour (on ? col : (over ? juce::Colours::white : kText.withAlpha (0.75f)));
    if (props.contains ("tag"))
    {
        g.setFont (mono (13.0f, true).withExtraKerningFactor (0.12f));
        g.drawText (b.getButtonText(), r.withTrimmedBottom (r.getHeight() / 2 - 2).withTrimmedTop (4), juce::Justification::centredBottom, false);
        g.setColour ((on ? col : kDim).withAlpha (on ? 0.85f : 0.8f));
        g.setFont (mono (8.5f));
        g.drawText (props["tag"].toString(), r.withTrimmedTop (r.getHeight() / 2 + 1).withTrimmedBottom (6), juce::Justification::centredTop, false);
    }
    else
    {
        g.setFont (mono (12.0f, true).withExtraKerningFactor (0.1f));
        g.drawText (b.getButtonText(), r, juce::Justification::centred, false);
    }
}

void ZenithLookAndFeel::drawPopupMenuBackground (juce::Graphics& g, int w, int h)
{
    g.fillAll (kBg1);
    g.setColour (accent.withAlpha (0.5f));
    g.drawRect (0, 0, w, h, 1);
}

void ZenithLookAndFeel::drawPopupMenuItem (juce::Graphics& g, const juce::Rectangle<int>& area, bool isSeparator, bool,
                                           bool isHighlighted, bool isTicked, bool, const juce::String& text,
                                           const juce::String&, const juce::Drawable*, const juce::Colour*)
{
    if (isSeparator)
    {
        g.setColour (kDim.withAlpha (0.3f));
        g.fillRect (area.reduced (8, area.getHeight() / 2).withHeight (1));
        return;
    }
    if (isHighlighted) { g.setColour (accent.withAlpha (0.18f)); g.fillRect (area); }
    g.setColour (isTicked ? accent : (isHighlighted ? juce::Colours::white : kText));
    g.setFont (mono (13.0f, isTicked));
    g.drawText ((isTicked ? "> " : "  ") + text, area.reduced (10, 0), juce::Justification::centredLeft, true);
}

void ZenithLookAndFeel::drawPopupMenuSectionHeader (juce::Graphics& g, const juce::Rectangle<int>& area, const juce::String& name)
{
    g.setColour (accent.withAlpha (0.8f));
    g.setFont (mono (10.5f, true).withExtraKerningFactor (0.2f));
    g.drawText ("// " + name, area.reduced (10, 0), juce::Justification::bottomLeft, true);
}

juce::Rectangle<int> ZenithLookAndFeel::getTooltipBounds (const juce::String& tip, juce::Point<int> pos, juce::Rectangle<int> parent)
{
    const int w = juce::jmin (300, (int) (tip.length() * 7.2f) + 24);
    const int lines = 1 + (int) (tip.length() * 7.2f) / 280;
    const int h = 14 + lines * 15;
    return juce::Rectangle<int> (pos.x > parent.getCentreX() ? pos.x - (w + 12) : pos.x + 18,
                                 pos.y > parent.getCentreY() ? pos.y - (h + 6) : pos.y + 6, w, h)
        .constrainedWithin (parent);
}

void ZenithLookAndFeel::drawTooltip (juce::Graphics& g, const juce::String& text, int w, int h)
{
    g.fillAll (juce::Colour (0xf00a0e15));
    g.setColour (accent);
    g.drawRect (0, 0, w, h, 1);
    g.setColour (kText);
    g.setFont (mono (12.0f));
    g.drawFittedText (text, 10, 6, w - 20, h - 12, juce::Justification::centredLeft, 4);
}

// ============================================================================
//  NeonKnob
// ============================================================================
NeonKnob::NeonKnob (juce::AudioProcessorValueTreeState& s, const juce::String& id, const juce::String& l,
                    const juce::String& h, const juce::String& tip, bool b)
    : label (l), hint (h), big (b)
{
    slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
    slider.setTextBoxStyle (juce::Slider::NoTextBox, false, 0, 0);
    slider.setRotaryParameters (juce::MathConstants<float>::pi * 1.25f, juce::MathConstants<float>::pi * 2.75f, true);
    slider.setMouseDragSensitivity (big ? 220 : 180);
    slider.setVelocityBasedMode (false);
    slider.setTooltip (tip);
    addAndMakeVisible (slider);
    attachment = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (s, id, slider);
}

void NeonKnob::resized()
{
    auto r = getLocalBounds();
    r.removeFromBottom (big ? 34 : 28);
    const int d = juce::jmin (r.getWidth(), r.getHeight());
    slider.setBounds (r.withSizeKeepingCentre (d, d));
}

void NeonKnob::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().removeFromBottom (big ? 34 : 28);
    auto* lf = dynamic_cast<ZenithLookAndFeel*> (&getLookAndFeel());
    const auto acc = lf != nullptr ? lf->accent : juce::Colours::cyan;
    g.setColour (slider.isMouseOverOrDragging() ? acc : kText);
    g.setFont (ZenithLookAndFeel::mono (big ? 14.0f : 11.5f, true).withExtraKerningFactor (0.16f));
    g.drawText (label, r.removeFromTop (big ? 18 : 15), juce::Justification::centred, false);
    g.setColour (kDim);
    g.setFont (ZenithLookAndFeel::mono (big ? 9.5f : 8.5f));
    g.drawText (hint, r, juce::Justification::centredTop, false);
}

// ============================================================================
//  ScopeView
// ============================================================================
void ScopeView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.fillAll (juce::Colour (0xff060a0f));

    // retícula
    g.setColour (accent.withAlpha (0.06f));
    for (int i = 1; i < 12; ++i) g.drawVerticalLine ((int) (r.getWidth() * i / 12.0f), 0.0f, r.getHeight());
    for (int i = 1; i < 6; ++i)  g.drawHorizontalLine ((int) (r.getHeight() * i / 6.0f), 0.0f, r.getWidth());
    g.setColour (accent.withAlpha (0.16f));
    g.drawHorizontalLine ((int) r.getCentreY(), 0.0f, r.getWidth());
    for (int i = 0; i <= 48; ++i)
        g.drawVerticalLine ((int) (r.getWidth() * i / 48.0f), r.getCentreY() - 2.0f, r.getCentreY() + 3.0f);

    // disparo en cruce por cero ascendente
    const int win = 1024;
    int start = 0;
    float peak = 0.0f;
    for (auto v : data) peak = juce::jmax (peak, std::abs (v));
    for (int i = 1; i < (int) data.size() - win; ++i)
        if (data[(size_t) i - 1] <= 0.0f && data[(size_t) i] > 0.0f) { start = i; break; }

    juce::Path wave;
    const float cy = r.getCentreY(), amp = r.getHeight() * 0.42f;
    const bool idle = peak < 1.0e-4f;
    for (int i = 0; i < win; ++i)
    {
        const float x = r.getWidth() * (float) i / (float) (win - 1);
        float v;
        if (idle)
            v = 0.06f * std::sin (phase + (float) i * 0.025f) * std::sin ((float) i * 0.003f + phase * 0.3f);
        else
            v = juce::jlimit (-1.1f, 1.1f, data[(size_t) (start + i)] / juce::jmax (0.25f, peak));
        const float y = cy - v * amp;
        if (i == 0) wave.startNewSubPath (x, y); else wave.lineTo (x, y);
    }

    const float alpha = idle ? 0.35f : 1.0f;
    g.setColour (accent.withAlpha (0.08f * alpha)); g.strokePath (wave, juce::PathStrokeType (9.0f));
    g.setColour (accent.withAlpha (0.20f * alpha)); g.strokePath (wave, juce::PathStrokeType (4.0f));
    g.setColour (accent.withAlpha (0.95f * alpha)); g.strokePath (wave, juce::PathStrokeType (1.6f));
    g.setColour (juce::Colours::white.withAlpha (0.55f * alpha)); g.strokePath (wave, juce::PathStrokeType (0.6f));

    // líneas de escaneo
    g.setColour (juce::Colour (0x0a000000));
    for (int y = 0; y < (int) r.getHeight(); y += 3) g.drawHorizontalLine (y, 0.0f, r.getWidth());

    g.setFont (ZenithLookAndFeel::mono (10.0f, true));
    g.setColour (accent.withAlpha (0.8f));
    g.drawText ("CH:L+R  TRIG:ZC+  WIN:1024", 10, 6, 260, 14, juce::Justification::left);
    g.setColour (kDim);
    g.drawText ("VOICES " + juce::String (proc.getActiveVoices()) + "/8   PEAK "
                    + juce::String (juce::Decibels::gainToDecibels (peak, -60.0f), 1) + " dB",
                getWidth() - 270, 6, 260, 14, juce::Justification::right);
    if (idle)
    {
        g.setColour (accent.withAlpha (0.5f + 0.25f * std::sin (phase * 2.0f)));
        g.setFont (ZenithLookAndFeel::mono (12.0f, true).withExtraKerningFactor (0.3f));
        g.drawText ("STANDBY  //  PLAY MIDI", getLocalBounds().withTrimmedTop (getHeight() - 28), juce::Justification::centred);
    }
}

// ============================================================================
//  OperatorView
// ============================================================================
void OperatorView::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    g.fillAll (juce::Colour (0xff060a0f));
    g.setColour (accent.withAlpha (0.07f));
    for (float x = 8.0f; x < r.getWidth(); x += 16.0f)
        for (float y = 8.0f; y < r.getHeight(); y += 16.0f)
            g.fillRect (x, y, 1.2f, 1.2f);

    const int styleIdx = proc.getStyleIndex();
    const auto& st = kStyles[styleIdx];
    const float ratio = kRatios[juce::jlimit (0, kNumRatios - 1, (int) proc.apvts.getRawParameterValue ("ratio")->load())];
    const float timbre = proc.apvts.getRawParameterValue ("timbre")->load();

    struct Op { juce::String name; juce::String sub; juce::Point<float> p; bool carrier; };
    std::vector<Op> ops;
    std::vector<std::pair<int, int>> links;
    int fbOp = -1;
    const float W = r.getWidth(), H = r.getHeight() - 34.0f;
    auto P = [&] (float fx, float fy) { return juce::Point<float> (W * fx, H * fy + 6.0f); };
    auto rs = [] (float v) { return "x" + juce::String (v, v < 10.0f && std::abs (v - std::round (v)) > 0.01f ? 2 : 1); };

    switch (st.algo)
    {
        case Algo::Stack:
            ops = { { "OP3", rs (ratio * st.mod2Mul), P (0.13f, 0.5f), false },
                    { "OP2", rs (ratio),              P (0.38f, 0.5f), false },
                    { "OP1", "x1.0",                  P (0.63f, 0.5f), true } };
            links = { { 0, 1 }, { 1, 2 } }; fbOp = 0; break;
        case Algo::Parallel:
            ops = { { "OP2", rs (ratio),              P (0.20f, 0.27f), false },
                    { "OP3", rs (ratio * st.mod2Mul), P (0.20f, 0.73f), false },
                    { "OP1", "x1.0",                  P (0.55f, 0.5f), true } };
            links = { { 0, 2 }, { 1, 2 } }; fbOp = 1; break;
        case Algo::Dual:
        default:
            ops = { { "OP4", rs (ratio * 0.5f),       P (0.12f, 0.5f), false },
                    { "OP3", rs (ratio),              P (0.35f, 0.5f), false },
                    { "OP1", "x1.0",                  P (0.62f, 0.25f), true },
                    { "OP2", rs (st.mod2Mul),         P (0.62f, 0.75f), true } };
            links = { { 0, 1 }, { 1, 2 }, { 1, 3 } }; fbOp = 0; break;
    }

    const auto outP = P (0.88f, 0.5f);
    const float bw = 64.0f, bh = 40.0f;
    const float energy = 0.25f + 0.75f * juce::jlimit (0.0f, 1.0f, act * 1.6f);

    auto drawLink = [&] (juce::Point<float> a, juce::Point<float> b, float strength)
    {
        g.setColour (accent.withAlpha (0.12f + 0.35f * strength));
        g.drawLine ({ a, b }, 1.0f + 2.0f * strength);
        for (int k = 0; k < 3; ++k)
        {
            const float f = std::fmod (t * (0.6f + strength * 1.8f) + (float) k / 3.0f, 1.0f);
            const auto q = a + (b - a) * f;
            g.setColour (accent.withAlpha (0.4f + 0.6f * strength));
            g.fillEllipse (q.x - 2.5f, q.y - 2.5f, 5.0f, 5.0f);
        }
    };

    for (auto& [a, b] : links)
        drawLink (ops[(size_t) a].p.translated (bw * 0.5f, 0), ops[(size_t) b].p.translated (-bw * 0.5f, 0), energy * (0.4f + timbre * 0.6f));
    for (auto& o : ops)
        if (o.carrier) drawLink (o.p.translated (bw * 0.5f, 0), outP.translated (-16.0f, 0), 0.25f + 0.5f * energy);

    // feedback
    if (fbOp >= 0 && st.feedback > 0.01f)
    {
        auto c = ops[(size_t) fbOp].p;
        juce::Path fb;
        fb.startNewSubPath (c.x + bw * 0.5f, c.y - 6.0f);
        fb.cubicTo (c.x + bw * 0.5f + 18.0f, c.y - 6.0f, c.x + bw * 0.5f + 18.0f, c.y - bh * 0.5f - 16.0f, c.x, c.y - bh * 0.5f - 16.0f);
        fb.cubicTo (c.x - bw * 0.5f - 18.0f, c.y - bh * 0.5f - 16.0f, c.x - bw * 0.5f - 18.0f, c.y - 6.0f, c.x - bw * 0.5f, c.y - 6.0f);
        g.setColour (accent.withAlpha (0.25f + 0.5f * st.feedback));
        float dashes[] = { 3.0f, 3.0f };
        juce::PathStrokeType (1.2f).createDashedStroke (fb, fb, dashes, 2);
        g.fillPath (fb);
        g.setFont (ZenithLookAndFeel::mono (8.5f, true));
        g.drawText ("FB " + juce::String (juce::roundToInt (st.feedback * 100)) + "%",
                    juce::Rectangle<float> (c.x - 30.0f, c.y - bh * 0.5f - 30.0f, 60.0f, 12.0f).toNearestInt(),
                    juce::Justification::centred);
    }

    for (auto& o : ops)
    {
        auto box = juce::Rectangle<float> (bw, bh).withCentre (o.p);
        auto p = chamfer (box, 7.0f);
        g.setColour (o.carrier ? accent.withAlpha (0.14f + 0.2f * energy) : juce::Colour (0xff0d131b));
        g.fillPath (p);
        g.setColour (o.carrier ? accent : accent.withAlpha (0.55f));
        g.strokePath (p, juce::PathStrokeType (1.2f));
        g.setColour (o.carrier ? juce::Colours::white : kText);
        g.setFont (ZenithLookAndFeel::mono (11.5f, true));
        g.drawText (o.name, box.withTrimmedBottom (bh * 0.45f).toNearestInt(), juce::Justification::centredBottom);
        g.setColour (accent);
        g.setFont (ZenithLookAndFeel::mono (10.0f));
        g.drawText (o.sub, box.withTrimmedTop (bh * 0.55f).toNearestInt(), juce::Justification::centredTop);
    }

    // salida
    g.setColour (accent);
    g.drawEllipse (outP.x - 14.0f, outP.y - 14.0f, 28.0f, 28.0f, 1.4f);
    g.setColour (accent.withAlpha (0.2f + 0.5f * energy));
    g.fillEllipse (outP.x - 9.0f, outP.y - 9.0f, 18.0f, 18.0f);
    g.setColour (kText);
    g.setFont (ZenithLookAndFeel::mono (9.0f, true));
    g.drawText ("OUT", juce::Rectangle<float> (outP.x - 20.0f, outP.y + 16.0f, 40.0f, 12.0f).toNearestInt(), juce::Justification::centred);

    // pie
    const char* algoName = st.algo == Algo::Stack ? "STACK" : st.algo == Algo::Parallel ? "PARALLEL" : "DUAL CARRIER";
    auto foot = getLocalBounds().removeFromBottom (30).reduced (10, 4);
    g.setColour (accent.withAlpha (0.12f));
    g.fillRect (foot.toFloat());
    g.setColour (accent);
    g.setFont (ZenithLookAndFeel::mono (10.0f, true));
    g.drawText (juce::String ("ALGO ") + algoName, foot.reduced (8, 0), juce::Justification::centredLeft);
    g.setColour (kText);
    g.drawText ("IDX " + juce::String (timbre * std::sqrt (timbre) * st.indexMax, 1)
                    + "  RES " + juce::String (juce::roundToInt (st.reso * 100)) + "%",
                foot.reduced (8, 0), juce::Justification::centredRight);
}

// ============================================================================
//  Editor
// ============================================================================
ZenithAudioProcessorEditor::ZenithAudioProcessorEditor (ZenithAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p), scope (p), ops (p)
{
    setLookAndFeel (&lnf);
    auto& s = proc.apvts;

    logo = juce::ImageCache::getFromMemory (BinaryData::valpodelica_logo_png, BinaryData::valpodelica_logo_pngSize);
    if (logo.isValid())
    {
        logoRed = logo.createCopy();
        logoRed = logoRed.convertedToFormat (juce::Image::ARGB);
        juce::Image::BitmapData bd (logoRed, juce::Image::BitmapData::readWrite);
        for (int y = 0; y < bd.height; ++y)
            for (int x = 0; x < bd.width; ++x)
            {
                const auto a = bd.getPixelColour (x, y).getAlpha();
                bd.setPixelColour (x, y, juce::Colour (0xffff1744).withAlpha (a));
            }
    }

    for (int i = 0; i < kNumStyles; ++i)
    {
        auto* b = styleButtons.add (new juce::TextButton (kStyles[i].name));
        b->getProperties().set ("col", (juce::int64) kStyles[i].colour);
        b->getProperties().set ("tag", kStyles[i].tagline);
        b->setClickingTogglesState (false);
        b->setTooltip (juce::String (kStyles[i].name) + ": " + kStyles[i].tagline + ". Carga el motor y su preset base.");
        b->onClick = [this, i] { proc.loadPreset (firstPresetOfStyle (i)); };
        addAndMakeVisible (b);
    }

    presetButton.onClick = [this] { showPresetMenu(); };
    presetButton.setTooltip ("Navegador de presets de fabrica (24)");
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (+1); };
    mutateButton.onClick = [this] { proc.mutate(); };
    mutateButton.setTooltip ("Genera una variacion aleatoria del sonido actual, sin salir del estilo");
    monoButton.setClickingTogglesState (true);
    monoButton.setTooltip ("MONO + legato (leads clasicos) o POLY de 8 voces (plucks, acordes)");
    monoAttachment = std::make_unique<juce::AudioProcessorValueTreeState::ButtonAttachment> (s, "mono", monoButton);
    for (auto* c : { (juce::Component*) &presetButton, (juce::Component*) &prevButton, (juce::Component*) &nextButton,
                     (juce::Component*) &mutateButton, (juce::Component*) &monoButton })
        addAndMakeVisible (c);

    addAndMakeVisible (scope);
    addAndMakeVisible (ops);

    auto mk = [&] (const char* id, const char* l, const char* h, const char* tip, bool big)
    {
        auto k = std::make_unique<NeonKnob> (s, id, l, h, tip, big);
        addAndMakeVisible (*k);
        return k;
    };
    kTimbre = mk ("timbre", "TIMBRE", "FM INDEX",        "Cuanta modulacion FM: de sinusoide pura a brillo agresivo. Mod wheel suma aqui.", true);
    kRatio  = mk ("ratio",  "RATIO",  "HARMONIC",        "Relacion de frecuencia del modulador: define el caracter armonico (x1 hueco, x2 nasal, x3.5 metalico).", true);
    kMotion = mk ("motion", "MOTION", "TIMBRE ENVELOPE", "Que tan rapido se cierra el brillo FM: corto = pluck/blip, largo = lead que respira.", true);
    kZap    = mk ("zap",    "ZAP",    "PITCH SWEEP",     "Barrido de tono al ataque: el 'pew' laser del hi-tech y el ataque de los leads psy.", true);
    kCutoff = mk ("cutoff", "FILTER", "LOWPASS + ENV",   "Frecuencia de corte del filtro (con envolvente y resonancia segun el estilo).", true);
    kGlide  = mk ("glide",  "GLIDE",  "PORTAMENTO",      "Deslizamiento entre notas. En MONO + legato da los slides tipicos de Goa/psy.", true);

    kDrive = mk ("drive", "DRIVE", "SATURATE", "Saturacion analoga asimetrica: calor y agresividad.", false);
    kFold  = mk ("fold",  "FOLD",  "WAVEFOLD", "Plegado de onda: agrega armonicos 'rasposos' y voz metalica.", false);
    kGrit  = mk ("grit",  "GRIT",  "LO-FI",    "Bitcrush + reduccion de sample rate: textura digital y sucia.", false);
    kWidth = mk ("width", "WIDTH", "UNISON",   "Unisono estereo con desafinacion: de mono centrado a muro ancho.", false);

    kDelay  = mk ("delay",  "DELAY",  "3/16 PING-PONG", "Delay ping-pong sincronizado (corchea con puntillo) - el eco psy clasico.", false);
    kVerb   = mk ("verb",   "SPACE",  "REVERB",         "Espacio / reverb.", false);
    kVolume = mk ("volume", "VOLUME", "OUTPUT",         "Volumen de salida (con limitador suave).", false);

    setSize (1000, 700);
    refreshAccent();
    startTimerHz (30);
}

ZenithAudioProcessorEditor::~ZenithAudioProcessorEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void ZenithAudioProcessorEditor::refreshAccent()
{
    shownStyle = proc.getStyleIndex();
    const auto c = juce::Colour (kStyles[shownStyle].colour);
    lnf.accent = c;
    scope.accent = c;
    ops.accent = c;
    for (int i = 0; i < styleButtons.size(); ++i)
        styleButtons[i]->setToggleState (i == shownStyle, juce::dontSendNotification);
    repaint();
}

void ZenithAudioProcessorEditor::timerCallback()
{
    if (proc.getStyleIndex() != shownStyle) refreshAccent();

    const int idx = proc.getCurrentProgram();
    const auto txt = juce::String (idx + 1).paddedLeft ('0', 2) + "/" + juce::String (kNumPresets) + "   "
                     + proc.getPresetDisplayName().toUpperCase();
    if (presetButton.getButtonText() != txt) presetButton.setButtonText (txt);
    const auto mt = monoButton.getToggleState() ? juce::String ("MONO LEGATO") : juce::String ("POLY x8");
    if (monoButton.getButtonText() != mt) monoButton.setButtonText (mt);

    scope.tick();
    ops.tick();
    const float lvl = proc.getOutputLevel();
    meter = juce::jmax (lvl, meter * 0.85f);
    repaint (meterArea);
    repaint (rHeader.withTrimmedLeft (rHeader.getWidth() - 40));
}

void ZenithAudioProcessorEditor::stepPreset (int delta)
{
    proc.loadPreset ((proc.getCurrentProgram() + delta + kNumPresets) % kNumPresets);
}

void ZenithAudioProcessorEditor::showPresetMenu()
{
    juce::PopupMenu m;
    m.setLookAndFeel (&lnf);
    for (int s = 0; s < kNumStyles; ++s)
    {
        m.addSectionHeader (kStyles[s].name);
        for (int i = 0; i < kNumPresets; ++i)
            if (kPresets[i].style == s)
                m.addItem (i + 1, kPresets[i].name, true, i == proc.getCurrentProgram());
    }
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (&presetButton).withMinimumWidth (presetButton.getWidth()),
                     [this] (int r) { if (r > 0) proc.loadPreset (r - 1); });
}

void ZenithAudioProcessorEditor::paint (juce::Graphics& g)
{
    const auto acc = lnf.accent;
    auto b = getLocalBounds().toFloat();

    // fondo
    g.setGradientFill (juce::ColourGradient (kBg1, 0, 0, kBg0, 0, b.getHeight(), false));
    g.fillAll();
    {
        juce::ColourGradient glow (acc.withAlpha (0.13f), b.getCentreX(), 0.0f,
                                   acc.withAlpha (0.0f), b.getCentreX(), b.getHeight() * 0.55f, true);
        g.setGradientFill (glow);
        g.fillRect (b);
    }
    g.setColour (juce::Colour (0x07ffffff));
    for (int x = 0; x < getWidth(); x += 24) g.drawVerticalLine (x, 0.0f, b.getHeight());
    for (int y = 0; y < getHeight(); y += 24) g.drawHorizontalLine (y, 0.0f, b.getWidth());

    // cabecera
    {
        auto h = rHeader;
        g.setColour (acc.withAlpha (0.35f));
        g.drawHorizontalLine (h.getBottom(), 20.0f, (float) getWidth() - 20.0f);
        g.setColour (acc);
        g.fillRect ((float) h.getX(), (float) h.getBottom() - 1.0f, 120.0f, 2.0f);

        // logo Valpodelica con halo que late con la salida
        auto logoArea = juce::Rectangle<float> (54.0f, 54.0f).withCentre ({ (float) h.getX() + 28.0f, (float) h.getCentreY() + 1.0f });
        if (logo.isValid())
        {
            const float pulse = juce::jlimit (0.0f, 1.0f, meter * 1.8f);
            for (int i = 3; i >= 1; --i)
            {
                g.setOpacity (0.18f + 0.10f * pulse);
                g.drawImage (logoRed, logoArea.expanded ((float) i * 1.2f), juce::RectanglePlacement::centred);
            }
            g.setOpacity (1.0f);
            g.drawImage (logo, logoArea, juce::RectanglePlacement::centred);
        }

        auto text = h.withTrimmedLeft (70).withWidth (420);
        g.setFont (mono (10.0f, true).withExtraKerningFactor (0.55f));
        g.setColour (kDim);
        g.drawText ("VALPODELICA MUSIC", text.removeFromTop (24).translated (2, 6), juce::Justification::bottomLeft);
        auto fMain = mono (30.0f, true).withExtraKerningFactor (0.18f);
        const int wMain = juce::roundToInt (juce::GlyphArrangement::getStringWidth (fMain, nameMain)) + 4;
        g.setFont (fMain);
        glowText (g, nameMain, text.withWidth (wMain + 10), juce::Justification::centredLeft, juce::Colours::white, 1.0f);
        auto fAcc = mono (30.0f, true).withExtraKerningFactor (0.1f);
        const int wAcc = juce::roundToInt (juce::GlyphArrangement::getStringWidth (fAcc, nameAccent)) + 4;
        g.setFont (fAcc);
        glowText (g, nameAccent, text.withTrimmedLeft (wMain + 6).withWidth (wAcc + 10), juce::Justification::centredLeft, acc, 2.0f);
        g.setFont (mono (9.0f));
        g.setColour (kDim);
        g.drawText ("LEAD ENGINE  v1.2", text.withTrimmedLeft (wMain + wAcc + 20).translated (0, 4), juce::Justification::centredLeft);

        // LED de actividad
        const float led = juce::jlimit (0.0f, 1.0f, meter * 2.0f);
        auto ledR = juce::Rectangle<float> (12.0f, 12.0f).withCentre ({ (float) rHeader.getRight() - 18.0f, (float) rHeader.getCentreY() + 2.0f });
        g.setColour (acc.withAlpha (0.15f + 0.3f * led)); g.fillEllipse (ledR.expanded (4.0f));
        g.setColour (acc.withAlpha (0.3f + 0.7f * led)); g.fillEllipse (ledR);
    }

    drawPanel (g, rScope, "SIGNAL SCOPE", "SYS.01", acc);
    drawPanel (g, rOps,   "OPERATOR MATRIX", "SYS.02", acc);
    drawPanel (g, rCore,  "CORE  FM MACROS", "CTL.A", acc);
    drawPanel (g, rChar,  "CHARACTER", "CTL.B", acc);
    drawPanel (g, rFx,    "FX RACK", "CTL.C", acc);
    drawPanel (g, rMaster,"MASTER", "OUT", acc);

    // vúmetro
    {
        auto m = meterArea.toFloat();
        g.setColour (juce::Colour (0xff070a0f)); g.fillRect (m);
        const int segs = 16;
        const float sh = m.getHeight() / segs;
        const float db = juce::Decibels::gainToDecibels (meter, -48.0f);
        const float lit = juce::jmap (db, -48.0f, 0.0f, 0.0f, (float) segs);
        for (int i = 0; i < segs; ++i)
        {
            auto seg = juce::Rectangle<float> (m.getX() + 1.0f, m.getBottom() - (i + 1) * sh + 1.0f, m.getWidth() - 2.0f, sh - 2.0f);
            const juce::Colour c = i >= 14 ? juce::Colour (0xffff3355) : i >= 11 ? juce::Colour (0xffffd24a) : acc;
            g.setColour ((float) i < lit ? c : c.withAlpha (0.10f));
            g.fillRect (seg);
        }
    }

    // pie
    g.setFont (mono (9.0f));
    g.setColour (kDim.withAlpha (0.7f));
    g.drawText ("VALPODELICA AUDIO SYSTEMS  //  2X OVERSAMPLED FM CORE  //  8 ENGINES  29 PRESETS",
                getLocalBounds().removeFromBottom (16), juce::Justification::centred);
}

void ZenithAudioProcessorEditor::resized()
{
    auto area = getLocalBounds().reduced (20, 0);
    area.removeFromBottom (16);

    rHeader = area.removeFromTop (66);
    {
        auto h = rHeader.reduced (0, 16).withTrimmedRight (40);
        mutateButton.setBounds (h.removeFromRight (90));
        h.removeFromRight (8);
        nextButton.setBounds (h.removeFromRight (34));
        h.removeFromRight (4);
        auto pb = h.removeFromRight (300);
        presetButton.setBounds (pb);
        h.removeFromRight (4);
        prevButton.setBounds (h.removeFromRight (34));
    }

    area.removeFromTop (10);
    rStyles = area.removeFromTop (44);
    {
        auto s = rStyles;
        const int w = s.getWidth() / kNumStyles;
        for (auto* b : styleButtons) b->setBounds (s.removeFromLeft (w).reduced (3, 0));
    }

    area.removeFromTop (14);
    auto disp = area.removeFromTop (196);
    rScope = disp.removeFromLeft (590);
    disp.removeFromLeft (12);
    rOps = disp;
    scope.setBounds (rScope.reduced (8).withTrimmedTop (12));
    ops.setBounds (rOps.reduced (8).withTrimmedTop (12));

    area.removeFromTop (14);
    rCore = area.removeFromTop (168);
    {
        auto c = rCore.reduced (14, 0).withTrimmedTop (20).withTrimmedBottom (6);
        const int w = c.getWidth() / 6;
        for (auto* k : { kTimbre.get(), kRatio.get(), kMotion.get(), kZap.get(), kCutoff.get(), kGlide.get() })
            k->setBounds (c.removeFromLeft (w).withSizeKeepingCentre (128, c.getHeight()));
    }

    area.removeFromTop (14);
    auto bottom = area;
    rChar = bottom.removeFromLeft (440);
    bottom.removeFromLeft (12);
    rFx = bottom.removeFromLeft (240);
    bottom.removeFromLeft (12);
    rMaster = bottom;

    auto placeRow = [] (juce::Rectangle<int> r, std::initializer_list<NeonKnob*> ks)
    {
        auto c = r.reduced (10, 0).withTrimmedTop (18).withTrimmedBottom (4);
        const int w = c.getWidth() / (int) ks.size();
        for (auto* k : ks) k->setBounds (c.removeFromLeft (w).withSizeKeepingCentre (110, c.getHeight()));
    };
    placeRow (rChar, { kDrive.get(), kFold.get(), kGrit.get(), kWidth.get() });
    placeRow (rFx, { kDelay.get(), kVerb.get() });

    {
        auto m = rMaster.reduced (12, 0).withTrimmedTop (20).withTrimmedBottom (8);
        meterArea = m.removeFromRight (14);
        m.removeFromRight (8);
        kVolume->setBounds (m.removeFromLeft (104));
        m.removeFromLeft (4);
        monoButton.setBounds (m.withSizeKeepingCentre (m.getWidth(), 34).translated (0, -12));
    }
}
