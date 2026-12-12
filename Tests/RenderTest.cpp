// Arnés de prueba: renderiza todos los presets a WAV y toma una captura de la interfaz.
#include <juce_audio_utils/juce_audio_utils.h>
#include "../Source/PluginProcessor.h"
#include "../Source/PluginEditor.h"


// Demo hi-tech: 190 BPM, frase frigia en Mi con ratchets de fusas, 3 presets x 4 compases
static int renderHitech (const juce::File& outDir, int single)
{
    const double sr = 48000.0; const int bs = 256;
    ZenithAudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, bs);
    proc.prepareToPlay (sr, bs);
    const double bpm = 190.0, s16 = 60.0 / bpm / 4.0;
    // {paso en 1/16, nota relativa, duración en 1/16, ratchet}
    struct Ev { int step; int note; double len; bool ratchet; };
    const Ev bar[] = { {0,0,0.5,false},{1,12,0.5,true},{2,0,0.5,false},{3,13,0.5,false},{4,0,0.5,false},{5,7,0.5,true},
                       {6,12,0.5,false},{7,0,0.5,false},{8,15,0.5,false},{9,0,0.5,true},{10,13,0.5,false},{11,12,0.5,false},
                       {12,0,0.5,false},{13,19,0.5,true},{14,24,0.5,false},{15,12,0.5,true} };
    struct Note { double on, off; int n; };
    std::vector<Note> notes;
    const int presets[] = { single >= 0 ? single : 0, single >= 0 ? single : 1, single >= 0 ? single : 2 };
    const double barLen = 16 * s16;
    for (int pi = 0; pi < 3; ++pi)
        for (int b = 0; b < 4; ++b)
        {
            const double t0 = (pi * 4 + b) * barLen;
            const int transpose = (b == 2 ? 3 : b == 3 ? -2 : 0);
            for (auto& e : bar)
            {
                const double t = t0 + e.step * s16;
                const int n = 52 + e.note + transpose;
                if (e.ratchet) { notes.push_back ({ t, t + s16 * 0.4, n }); notes.push_back ({ t + s16 * 0.5, t + s16 * 0.9, n + 12 }); }
                else notes.push_back ({ t, t + s16 * e.len * 1.6, n });
            }
        }
    const double totalSec = 12 * barLen + 1.5;
    const int total = (int) (totalSec * sr);
    juce::AudioBuffer<float> all (2, total + bs); all.clear();
    int pi = -1;
    for (int pos = 0; pos < total; pos += bs)
    {
        const int want = juce::jmin (2, (int) ((pos / sr) / (4 * barLen)));
        if (want != pi) { pi = want; proc.loadPreset (presets[pi]); }
        juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
        for (auto& n : notes)
        {
            const int on = (int) (n.on * sr), off = (int) (n.off * sr);
            if (on >= pos && on < pos + bs) midi.addEvent (juce::MidiMessage::noteOn (1, n.n, (juce::uint8) 112), on - pos);
            if (off >= pos && off < pos + bs) midi.addEvent (juce::MidiMessage::noteOff (1, n.n), off - pos);
        }
        proc.processBlock (buf, midi);
        for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, buf, c, 0, bs);
    }
    std::printf ("hitech peak %.2f\n", all.getMagnitude (0, total));
    juce::WavAudioFormat wav;
    auto f = outDir.getChildFile (single >= 0 ? "zenith_single.wav" : "zenith_hitech_lead.wav"); f.deleteFile();
    if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
        if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), sr, 2, 24, {}, 0)))
        { os.release(); w->writeFromAudioSampleBuffer (all, 0, total); }
    return 0;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI init;
    const juce::File outDir (argc > 1 ? argv[1] : "/tmp/zenith");
    outDir.createDirectory();
    if (argc > 2 && juce::String (argv[2]) == "demo")
    {
        // demo <out> demo <bpm> <archivo> <preset> [preset...] : 4 compases por preset
        const double sr = 48000.0; const int bs = 256;
        const double bpm = juce::String (argv[3]).getDoubleValue();
        std::vector<int> presets;
        for (int a = 5; a < argc; ++a) presets.push_back (juce::String (argv[a]).getIntValue());
        ZenithAudioProcessor proc; proc.setPlayConfigDetails (0, 2, sr, bs); proc.prepareToPlay (sr, bs);
        const double s16 = 60.0 / bpm / 4.0, barLen = 16 * s16;
        const int pat[16] = { 0, 12, 0, 13, 0, 7, 12, 0, 15, 0, 13, 12, 0, 19, 24, 12 };
        const bool rat[16] = { 0,1,0,0,0,1,0,0,0,1,0,0,0,1,0,1 };
        struct Note { double on, off; int n; };
        std::vector<Note> notes;
        const int nb = (int) presets.size() * 4;
        for (int b = 0; b < nb; ++b)
        {
            const int tr = (b % 4 == 2 ? 3 : b % 4 == 3 ? -2 : 0);
            for (int k = 0; k < 16; ++k)
            {
                const double t = b * barLen + k * s16; const int n = 52 + pat[k] + tr;
                if (rat[k]) { notes.push_back ({ t, t + s16 * 0.4, n }); notes.push_back ({ t + s16 * 0.5, t + s16 * 0.9, n + 12 }); }
                else notes.push_back ({ t, t + s16 * 0.8, n });
            }
        }
        const int total = (int) ((nb * barLen + 1.5) * sr);
        juce::AudioBuffer<float> all (2, total + bs); all.clear();
        int cur = -1;
        for (int pos = 0; pos < total; pos += bs)
        {
            const int want = juce::jmin ((int) presets.size() - 1, (int) ((pos / sr) / (4 * barLen)));
            if (want != cur) { cur = want; proc.loadPreset (presets[(size_t) cur]); std::printf ("%.1fs  %s\n", pos / sr, zenith::kPresets[presets[(size_t) cur]].name); }
            juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
            for (auto& n : notes)
            {
                const int on = (int) (n.on * sr), off = (int) (n.off * sr);
                if (on >= pos && on < pos + bs) midi.addEvent (juce::MidiMessage::noteOn (1, n.n, (juce::uint8) 112), on - pos);
                if (off >= pos && off < pos + bs) midi.addEvent (juce::MidiMessage::noteOff (1, n.n), off - pos);
            }
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c) all.copyFrom (c, pos, buf, c, 0, bs);
        }
        std::printf ("peak %.2f\n", all.getMagnitude (0, total));
        juce::WavAudioFormat wav;
        auto f = outDir.getChildFile (argv[4]); f.deleteFile();
        if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
            if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), sr, 2, 24, {}, 0)))
            { os.release(); w->writeFromAudioSampleBuffer (all, 0, total); }
        return 0;
    }
    if (argc > 2 && juce::String (argv[2]) == "dup")
    {
        // Simula duplicar la pista en Ableton: estado copiado, prepare, bloques variables
        const double sr = 48000.0;
        auto tail = [&] (ZenithAudioProcessor& p, int prepared, std::vector<int> sizes, double secs, const char* label)
        {
            float lastPeak = 0; int pos = 0, i = 0;
            while (pos < (int) (secs * sr))
            {
                const int bs = sizes[(size_t) (i++ % (int) sizes.size())];
                juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
                p.processBlock (buf, midi);
                if (pos > (int) ((secs - 1.0) * sr)) lastPeak = std::max (lastPeak, buf.getMagnitude (0, bs));
                pos += bs;
            }
            std::printf ("%-46s prepared=%d  peak ultimo segundo = %.6f %s\n", label, prepared, lastPeak, lastPeak > 1e-4f ? "  <-- SONIDO COLGADO" : "");
        };
        auto play = [&] (ZenithAudioProcessor& p, int bs, bool release)
        {
            for (int b = 0; b < 100; ++b)
            {
                juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
                if (b == 0) { midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 110), 0); midi.addEvent (juce::MidiMessage::noteOn (1, 64, (juce::uint8) 110), 3); }
                if (release && b == 60) { midi.addEvent (juce::MidiMessage::noteOff (1, 57), 0); midi.addEvent (juce::MidiMessage::noteOff (1, 64), 0); }
                p.processBlock (buf, midi);
            }
        };
        for (int preset : { 0, 3, 5, 12, 18 })
        {
            ZenithAudioProcessor a; a.setPlayConfigDetails (0, 2, sr, 512); a.prepareToPlay (sr, 512);
            a.loadPreset (preset);
            play (a, 512, false);                 // A con notas sostenidas
            juce::MemoryBlock st; a.getStateInformation (st);

            ZenithAudioProcessor b; b.setStateInformation (st.getData(), (int) st.getSize());
            b.setPlayConfigDetails (0, 2, sr, 512); b.prepareToPlay (sr, 512);
            juce::String lbl = juce::String ("preset ") + juce::String (preset) + " B bloques 512";
            tail (b, 512, { 512 }, 6.0, lbl.toRawUTF8());

            ZenithAudioProcessor c; c.setStateInformation (st.getData(), (int) st.getSize());
            c.setPlayConfigDetails (0, 2, sr, 128); c.prepareToPlay (sr, 128);
            play (c, 128, true);
            lbl = juce::String ("preset ") + juce::String (preset) + " C nota+release, bloques 1024>128";
            tail (c, 128, { 1024, 333, 2048 }, 6.0, lbl.toRawUTF8());

            // prepare repetido con nota sostenida y luego note-off
            ZenithAudioProcessor d; d.setPlayConfigDetails (0, 2, sr, 256); d.prepareToPlay (sr, 256);
            d.loadPreset (preset); play (d, 256, false);
            d.prepareToPlay (sr, 256);
            { juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOff (1, 57), 0); m.addEvent (juce::MidiMessage::noteOff (1, 64), 0); d.processBlock (buf, m); }
            lbl = juce::String ("preset ") + juce::String (preset) + " D re-prepare con nota, luego off";
            tail (d, 256, { 256 }, 6.0, lbl.toRawUTF8());

            // setState sobre una instancia que está sonando (Ableton al pegar/duplicar)
            ZenithAudioProcessor e; e.setPlayConfigDetails (0, 2, sr, 256); e.prepareToPlay (sr, 256);
            e.loadPreset ((preset + 7) % 25); play (e, 256, false);
            e.setStateInformation (st.getData(), (int) st.getSize());
            { juce::AudioBuffer<float> buf (2, 256); juce::MidiBuffer m; m.addEvent (juce::MidiMessage::noteOff (1, 57), 0); m.addEvent (juce::MidiMessage::noteOff (1, 64), 0); e.processBlock (buf, m); }
            lbl = juce::String ("preset ") + juce::String (preset) + " E setState sonando, luego off";
            tail (e, 256, { 256 }, 6.0, lbl.toRawUTF8());
        }
        return 0;
    }
    if (argc > 2 && juce::String (argv[2]) == "names")
    {
        const double sr = 48000.0; const int bs = 256;
        ZenithAudioProcessor proc;
        proc.setPlayConfigDetails (0, 2, sr, bs);
        proc.prepareToPlay (sr, bs);
        const char* names[][3] = { { "PSYNAPSE", "FM", "psynapse" }, { "VOLTAJE", "FM", "voltaje" }, { "MANDALA", "X", "mandala" } };
        const int presetFor[] = { 3, 0, 6 };
        for (int n = 0; n < 3; ++n)
        {
            ZenithAudioProcessorEditor::nameMain = names[n][0];
            ZenithAudioProcessorEditor::nameAccent = names[n][1];
            proc.loadPreset (presetFor[n]);
            for (int b = 0; b < 60; ++b)
            {
                juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
                if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 110), 0);
                proc.processBlock (buf, midi);
            }
            std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
            for (int i = 0; i < 6; ++i) juce::MessageManager::getInstance()->runDispatchLoopUntil (40);
            auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f);
            juce::PNGImageFormat png;
            auto pf = outDir.getChildFile (juce::String ("ui_") + names[n][2] + ".png");
            pf.deleteFile();
            juce::FileOutputStream fos (pf);
            png.writeImageToStream (img, fos);
            juce::MidiBuffer off; off.addEvent (juce::MidiMessage::allNotesOff (1), 0);
            juce::AudioBuffer<float> buf (2, bs); proc.processBlock (buf, off);
        }
        return 0;
    }
    if (argc > 2 && juce::String (argv[2]) == "hitech") return renderHitech (outDir, argc > 3 ? juce::String (argv[3]).getIntValue() : -1);
    const double sr = 48000.0; const int bs = 256;
    ZenithAudioProcessor proc;
    proc.setPlayConfigDetails (0, 2, sr, bs);
    proc.prepareToPlay (sr, bs);

    // frase psy de 16 semicorcheas a 145 BPM
    const int phrase[] = { 0, 0, 12, 0, 7, 0, 10, 12, 0, 15, 0, 12, 7, 10, 0, 19 };
    const double step = 60.0 / 145.0 / 4.0;
    juce::AudioBuffer<float> all (2, (int) (sr * 3.6 * zenith::kNumPresets));
    all.clear();
    int writePos = 0;
    bool bad = false;

    for (int p = 0; p < zenith::kNumPresets; ++p)
    {
        proc.loadPreset (p);
        const int base = zenith::kPresets[p].style == 5 ? 45 : 50;
        const int total = (int) (sr * 3.6);
        float peak = 0, sumSq = 0;
        for (int pos = 0; pos < total; pos += bs)
        {
            juce::AudioBuffer<float> buf (2, bs);
            juce::MidiBuffer midi;
            for (int k = 0; k < 32; ++k)
            {
                const int on = (int) (k * step * sr), off = (int) ((k * step + step * 0.8) * sr);
                const int note = base + phrase[k % 16];
                if (on >= pos && on < pos + bs) midi.addEvent (juce::MidiMessage::noteOn (1, note, (juce::uint8) 110), on - pos);
                if (off >= pos && off < pos + bs) midi.addEvent (juce::MidiMessage::noteOff (1, note), off - pos);
            }
            proc.processBlock (buf, midi);
            for (int c = 0; c < 2; ++c)
                for (int i = 0; i < bs; ++i)
                {
                    const float v = buf.getSample (c, i);
                    if (! std::isfinite (v)) bad = true;
                    peak = std::max (peak, std::abs (v)); sumSq += v * v;
                    if (writePos + i < all.getNumSamples()) all.setSample (c, writePos + i, v);
                }
            writePos += bs;
        }
        std::printf ("%-22s peak %.2f  rms %.3f\n", zenith::kPresets[p].name, peak, std::sqrt (sumSq / (2.0f * total)));
    }
    std::printf ("NaN/Inf: %s\n", bad ? "YES" : "no");

    juce::WavAudioFormat wav;
    auto f = outDir.getChildFile ("zenith_presets_demo.wav");
    f.deleteFile();
    if (auto os = std::unique_ptr<juce::OutputStream> (f.createOutputStream()))
        if (auto w = std::unique_ptr<juce::AudioFormatWriter> (wav.createWriterFor (os.get(), sr, 2, 24, {}, 0)))
        { os.release(); w->writeFromAudioSampleBuffer (all, 0, writePos); }

    // captura de interfaz (un estilo por argumento opcional)
    const int shotPresets[] = { 0, 3, 6, 12 };
    for (int sp : shotPresets)
    {
        proc.loadPreset (sp);
        // generar algo de señal para el osciloscopio
        for (int b = 0; b < 40; ++b)
        {
            juce::AudioBuffer<float> buf (2, bs); juce::MidiBuffer midi;
            if (b == 0) midi.addEvent (juce::MidiMessage::noteOn (1, 57, (juce::uint8) 110), 0);
            proc.processBlock (buf, midi);
        }
        std::unique_ptr<juce::AudioProcessorEditor> ed (proc.createEditor());
        for (int i = 0; i < 6; ++i) { juce::MessageManager::getInstance()->runDispatchLoopUntil (40); }
        auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f);
        juce::PNGImageFormat png;
        auto pf = outDir.getChildFile ("ui_" + juce::String (sp) + ".png");
        pf.deleteFile();
        juce::FileOutputStream fos (pf);
        png.writeImageToStream (img, fos);
        juce::MidiBuffer off; off.addEvent (juce::MidiMessage::allNotesOff (1), 0);
        juce::AudioBuffer<float> buf (2, bs); proc.processBlock (buf, off);
    }
    return bad ? 1 : 0;
}
