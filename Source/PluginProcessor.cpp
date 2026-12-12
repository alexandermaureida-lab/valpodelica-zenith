#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace zenith;

namespace
{
    float cutoffToHz (float n) { return 60.0f * std::exp2 (n * 8.4f); }
    float glideToSec (float n) { return n * n * 0.8f; }

    juce::String pct (float v, int) { return juce::String (juce::roundToInt (v * 100.0f)) + "%"; }

    std::unique_ptr<juce::AudioParameterFloat> unitParam (const char* id, const char* name, float def,
                                                          std::function<juce::String (float, int)> fmt = pct)
    {
        return std::make_unique<juce::AudioParameterFloat> (
            juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float> (0.0f, 1.0f), def,
            juce::AudioParameterFloatAttributes().withStringFromValueFunction (std::move (fmt)));
    }
}

juce::AudioProcessorValueTreeState::ParameterLayout ZenithAudioProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    juce::StringArray styles;
    for (auto& s : kStyles) styles.add (s.name);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "style", 1 }, "Style", styles, 0));

    // --- CORE
    layout.add (unitParam ("timbre", "Timbre", 0.70f));
    juce::StringArray ratios;
    for (auto* r : kRatioNames) ratios.add (r);
    layout.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "ratio", 1 }, "Ratio", ratios, 5));
    layout.add (unitParam ("motion", "Motion", 0.25f));
    layout.add (unitParam ("zap", "Zap", 0.55f));
    layout.add (unitParam ("cutoff", "Filter", 0.75f, [] (float v, int)
    {
        const float hz = cutoffToHz (v);
        return hz >= 1000.0f ? juce::String (hz / 1000.0f, 1) + "k" : juce::String (juce::roundToInt (hz));
    }));
    layout.add (unitParam ("glide", "Glide", 0.08f, [] (float v, int)
    {
        return juce::String (juce::roundToInt (glideToSec (v) * 1000.0f)) + "ms";
    }));

    // --- CHARACTER
    layout.add (unitParam ("drive", "Drive", 0.35f));
    layout.add (unitParam ("fold",  "Fold",  0.20f));
    layout.add (unitParam ("grit",  "Grit",  0.10f));
    layout.add (unitParam ("width", "Width", 0.30f));

    // --- FX
    layout.add (unitParam ("delay", "Delay", 0.30f));
    layout.add (unitParam ("verb",  "Space", 0.15f));

    // --- MASTER
    layout.add (std::make_unique<juce::AudioParameterFloat> (
        juce::ParameterID { "volume", 1 }, "Volume", juce::NormalisableRange<float> (-24.0f, 6.0f), 0.0f,
        juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int)
        { return (v > 0 ? "+" : "") + juce::String (v, 1) + "dB"; })));
    layout.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "mono", 1 }, "Mono", true));

    return layout;
}

ZenithAudioProcessor::ZenithAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "ZENITH", createLayout())
{
}

bool ZenithAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    return layouts.getMainOutputChannelSet() == juce::AudioChannelSet::stereo();
}

const juce::String ZenithAudioProcessor::getProgramName (int index)
{
    if (juce::isPositiveAndBelow (index, kNumPresets))
        return juce::String (kStyles[kPresets[index].style].name) + " · " + kPresets[index].name;
    return {};
}

void ZenithAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    hostSampleRate = sampleRate;
    const int factor = 2; // 2x oversampling para FM limpio
    oversampler = std::make_unique<juce::dsp::Oversampling<float>> (
        2, 1, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR, true, false);
    // El host puede mandar bloques más grandes que los anunciados (p. ej. Ableton al
    // duplicar pistas): processBlock los parte en trozos de como máximo maxChunk.
    maxChunk = juce::jmax (32, samplesPerBlock);
    oversampler->initProcessing ((size_t) maxChunk);
    setLatencySamples (juce::roundToInt (oversampler->getLatencyInSamples()));

    voices.prepare ((float) (sampleRate * factor));
    pitchBend = 0.0f; modWheel = 0.0f;
    delay.prepare ((float) sampleRate);
    reverb.setSampleRate (sampleRate);
    reverb.reset();

    for (auto* s : { &sTimbre, &sCutoff, &sFold, &sWidth, &sDrive })
        s->reset (sampleRate * factor, 0.03);
    sVolume.reset (sampleRate, 0.05);

    sTimbre.setCurrentAndTargetValue (apvts.getRawParameterValue ("timbre")->load());
    sCutoff.setCurrentAndTargetValue (cutoffToHz (apvts.getRawParameterValue ("cutoff")->load()));
    sFold.setCurrentAndTargetValue (apvts.getRawParameterValue ("fold")->load());
    sWidth.setCurrentAndTargetValue (apvts.getRawParameterValue ("width")->load());
    sDrive.setCurrentAndTargetValue (apvts.getRawParameterValue ("drive")->load());
    sVolume.setCurrentAndTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("volume")->load()));
    lastStyle = -1;
}

int ZenithAudioProcessor::getStyleIndex() const
{
    return juce::jlimit (0, kNumStyles - 1, (int) apvts.getRawParameterValue ("style")->load());
}

void ZenithAudioProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isNoteOn())                 voices.noteOn (m.getNoteNumber(), m.getFloatVelocity());
    else if (m.isNoteOff())           voices.noteOff (m.getNoteNumber());
    else if (m.isPitchWheel())        pitchBend = (float) (m.getPitchWheelValue() - 8192) / 8192.0f * 2.0f;
    else if (m.isControllerOfType (1)) modWheel = (float) m.getControllerValue() / 127.0f;
    else if (m.isAllNotesOff() || m.isAllSoundOff()) voices.allNotesOff();
}

void ZenithAudioProcessor::renderSynth (juce::dsp::AudioBlock<float>& osBlock, const juce::MidiBuffer& midi, int factor)
{
    const int numOs = (int) osBlock.getNumSamples();
    float* L = osBlock.getChannelPointer (0);
    float* R = osBlock.getChannelPointer (1);

    const int styleIdx = getStyleIndex();
    const StyleDef& st = kStyles[styleIdx];

    VoiceContext ctx;
    ctx.style = &st;
    ctx.sampleRate = (float) (hostSampleRate * factor);
    ctx.ratio = kRatios[juce::jlimit (0, kNumRatios - 1, (int) apvts.getRawParameterValue ("ratio")->load())];
    ctx.zap = apvts.getRawParameterValue ("zap")->load();
    ctx.pitchBendSemis = pitchBend;
    const float glide = glideToSec (apvts.getRawParameterValue ("glide")->load());
    ctx.glideCoef = glide < 0.001f ? 0.0f : std::exp (-1.0f / (glide * ctx.sampleRate * 0.33f));
    voices.glideOn = glide >= 0.001f;

    voices.setMono (apvts.getRawParameterValue ("mono")->load() > 0.5f);
    voices.configure (st, apvts.getRawParameterValue ("motion")->load());

    sTimbre.setTargetValue (juce::jlimit (0.0f, 1.0f, apvts.getRawParameterValue ("timbre")->load() + modWheel * 0.4f));
    sCutoff.setTargetValue (cutoffToHz (apvts.getRawParameterValue ("cutoff")->load()));
    sFold.setTargetValue (apvts.getRawParameterValue ("fold")->load());
    sWidth.setTargetValue (apvts.getRawParameterValue ("width")->load());
    sDrive.setTargetValue (apvts.getRawParameterValue ("drive")->load());

    auto renderRange = [&] (int start, int end)
    {
        for (int i = start; i < end; ++i)
        {
            ctx.timbre = sTimbre.getNextValue();
            ctx.cutoffHz = sCutoff.getNextValue();
            ctx.fold = sFold.getNextValue();
            ctx.width = sWidth.getNextValue();
            const float drive = sDrive.getNextValue();

            float l = 0.0f, r = 0.0f;
            voices.render (ctx, l, r);

            // DRIVE: saturación asimétrica (en dominio sobremuestreado)
            const float pre = 1.0f + drive * drive * 14.0f;
            const float bias = 0.12f * drive;
            const float norm = 1.0f / std::sqrt (pre);
            const float tb = std::tanh (bias);
            l = (std::tanh (l * pre + bias) - tb) * norm;
            r = (std::tanh (r * pre + bias) - tb) * norm;
            L[i] = l; R[i] = r;
        }
    };

    int pos = 0;
    for (const auto meta : midi)
    {
        const int evPos = juce::jlimit (0, numOs, meta.samplePosition * factor);
        renderRange (pos, evPos);
        handleMidi (meta.getMessage());
        pos = evPos;
    }
    renderRange (pos, numOs);
}

void ZenithAudioProcessor::reset()
{
    voices.allNotesOff();
    if (oversampler != nullptr) oversampler->reset();
    delay.clear();
    reverb.reset();
}

void ZenithAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int n = buffer.getNumSamples();
    if (buffer.getNumChannels() < 2 || oversampler == nullptr) { buffer.clear(); return; }

    if (pendingPanic.exchange (false)) voices.allNotesOff();

    if (n <= maxChunk) { processChunk (buffer, midi); return; }

    // bloque más grande que el preparado: procesar por trozos
    for (int start = 0; start < n; start += maxChunk)
    {
        const int len = juce::jmin (maxChunk, n - start);
        juce::AudioBuffer<float> sub (buffer.getArrayOfWritePointers(), buffer.getNumChannels(), start, len);
        juce::MidiBuffer subMidi;
        for (const auto meta : midi)
            if (meta.samplePosition >= start && meta.samplePosition < start + len)
                subMidi.addEvent (meta.getMessage(), meta.samplePosition - start);
        processChunk (sub, subMidi);
    }
}

void ZenithAudioProcessor::processChunk (juce::AudioBuffer<float>& buffer, const juce::MidiBuffer& midi)
{
    const int n = buffer.getNumSamples();
    buffer.clear();

    juce::dsp::AudioBlock<float> block (buffer);
    auto osBlock = oversampler->processSamplesUp (block);
    osBlock.clear();
    renderSynth (osBlock, midi, 2);
    oversampler->processSamplesDown (block);

    float* L = buffer.getWritePointer (0);
    float* R = buffer.getWritePointer (1);

    // GRIT a tasa nativa (aliasing intencional)
    grit.process (L, R, n, apvts.getRawParameterValue ("grit")->load());

    // DELAY sincronizado a tempo
    double bpm = 140.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm = *b;
    delay.process (L, R, n, apvts.getRawParameterValue ("delay")->load(), bpm);

    // SPACE (reverb)
    const float verb = apvts.getRawParameterValue ("verb")->load();
    if (verb > 0.001f)
    {
        juce::Reverb::Parameters p;
        p.roomSize = 0.72f + verb * 0.24f;
        p.damping = 0.45f;
        p.width = 1.0f;
        p.wetLevel = verb * 0.45f;
        p.dryLevel = 1.0f - verb * 0.3f;
        reverb.setParameters (p);
        reverb.processStereo (L, R, n);
    }

    // MASTER + limitador suave
    sVolume.setTargetValue (juce::Decibels::decibelsToGain (apvts.getRawParameterValue ("volume")->load()));
    float peak = 0.0f;
    bool needsReset = false;
    for (int i = 0; i < n; ++i)
    {
        const float g = sVolume.getNextValue();
        float l = L[i] * g, r = R[i] * g;
        auto soft = [] (float x)
        {
            const float a = std::abs (x);
            if (a < 0.85f) return x;
            const float over = a - 0.85f;
            return std::copysign (0.85f + 0.15f * std::tanh (over / 0.15f), x);
        };
        if (! std::isfinite (l) || ! std::isfinite (r)) { l = r = 0.0f; needsReset = true; }
        l = soft (l); r = soft (r);
        L[i] = l; R[i] = r;
        peak = std::max (peak, std::max (std::abs (l), std::abs (r)));

        int w = scopeWrite.load (std::memory_order_relaxed);
        scope[(size_t) w] = 0.5f * (l + r);
        scopeWrite.store ((w + 1) & (kScopeSize - 1), std::memory_order_release);
    }

    if (needsReset) reset();
    outLevel.store (std::max (peak, outLevel.load() * 0.9f));
    activity.store (voices.activityLevel());
    activeVoices.store (voices.activeVoices());
}

void ZenithAudioProcessor::copyScope (float* dest, int num) const
{
    num = juce::jmin (num, kScopeSize);
    const int w = scopeWrite.load (std::memory_order_acquire);
    for (int i = 0; i < num; ++i)
        dest[i] = scope[(size_t) ((w - num + i + kScopeSize) & (kScopeSize - 1))];
}

void ZenithAudioProcessor::setParam (const juce::String& id, float value)
{
    if (auto* p = apvts.getParameter (id))
    {
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (value));
        p->endChangeGesture();
    }
}

void ZenithAudioProcessor::loadPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, kNumPresets)) return;
    const auto& pr = kPresets[index];
    currentPreset = index;
    presetName = pr.name;
    setParam ("style",  (float) pr.style);
    setParam ("timbre", pr.timbre);
    setParam ("ratio",  (float) pr.ratio);
    setParam ("motion", pr.motion);
    setParam ("zap",    pr.zap);
    setParam ("cutoff", pr.cutoff);
    setParam ("glide",  pr.glide);
    setParam ("drive",  pr.drive);
    setParam ("fold",   pr.fold);
    setParam ("grit",   pr.grit);
    setParam ("width",  pr.width);
    setParam ("delay",  pr.delay);
    setParam ("verb",   pr.verb);
    setParam ("mono",   kStyles[pr.style].mono ? 1.0f : 0.0f);
}

void ZenithAudioProcessor::mutate()
{
    auto jitter = [this] (const char* id, float amt)
    {
        const float v = apvts.getRawParameterValue (id)->load();
        setParam (id, juce::jlimit (0.0f, 1.0f, v + (rng.nextFloat() * 2.0f - 1.0f) * amt));
    };
    jitter ("timbre", 0.25f); jitter ("motion", 0.25f); jitter ("zap", 0.2f);
    jitter ("cutoff", 0.15f); jitter ("drive", 0.2f);  jitter ("fold", 0.2f);
    jitter ("width", 0.2f);
    if (rng.nextFloat() < 0.5f)
        setParam ("ratio", (float) rng.nextInt (kNumRatios));
    presetName = juce::String (kPresets[currentPreset].name) + " *MUT";
}

void ZenithAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    state.setProperty ("presetIndex", currentPreset, nullptr);
    state.setProperty ("presetName", presetName, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, destData);
}

void ZenithAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto tree = juce::ValueTree::fromXml (*xml);
            currentPreset = juce::jlimit (0, kNumPresets - 1, (int) tree.getProperty ("presetIndex", 0));
            presetName = tree.getProperty ("presetName", kPresets[currentPreset].name).toString();
            apvts.replaceState (tree);
            pendingPanic.store (true);   // se aplica en el hilo de audio
        }
}

juce::AudioProcessorEditor* ZenithAudioProcessor::createEditor() { return new ZenithAudioProcessorEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new ZenithAudioProcessor(); }
