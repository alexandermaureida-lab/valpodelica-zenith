#pragma once
#include <cmath>
#include <array>
#include <vector>
#include <algorithm>
#include <cstdint>
#include "Styles.h"

// ============================================================================
//  ZENITH FM — motor DSP (sin dependencias de JUCE)
// ============================================================================
namespace zenith
{

inline constexpr float kTwoPi = 6.283185307179586f;

// ---------------------------------------------------------------- sine table
struct SineTable
{
    static constexpr int N = 4096;
    float t[N + 1];
    SineTable() { for (int i = 0; i <= N; ++i) t[i] = std::sin (kTwoPi * (float) i / (float) N); }
    // x en ciclos (cualquier valor real)
    inline float operator() (float x) const noexcept
    {
        x -= std::floor (x);
        const float fi = x * (float) N;
        const int i0 = (int) fi;
        const float f = fi - (float) i0;
        const int i = i0 & (N - 1);   // siempre dentro de la tabla
        return t[i] + f * (t[i + 1] - t[i]);
    }
};

inline const SineTable& sine() { static const SineTable s; return s; }

// ---------------------------------------------------------------- envelope
struct Envelope
{
    enum class Stage { Idle, Attack, Decay, Sustain, Release };
    Stage stage = Stage::Idle;
    float value = 0.0f, sr = 48000.0f;
    float attackInc = 1.0f, decayCoef = 0.0f, sustain = 1.0f, releaseCoef = 0.0f;

    void setSampleRate (float s) { sr = s; }
    void set (float a, float d, float s, float r)
    {
        attackInc   = 1.0f / std::max (1.0f, a * sr);
        decayCoef   = std::exp (-1.0f / std::max (1.0f, d * sr * 0.33f));
        sustain     = s;
        releaseCoef = std::exp (-1.0f / std::max (1.0f, r * sr * 0.33f));
    }
    void trigger()  { stage = Stage::Attack; }
    void release()  { if (stage != Stage::Idle) stage = Stage::Release; }
    void reset()    { stage = Stage::Idle; value = 0.0f; }
    bool isActive() const { return stage != Stage::Idle; }
    bool isReleasing() const { return stage == Stage::Release; }

    inline float next() noexcept
    {
        switch (stage)
        {
            case Stage::Attack:
                value += attackInc;
                if (value >= 1.0f) { value = 1.0f; stage = Stage::Decay; }
                break;
            case Stage::Decay:
                value = sustain + (value - sustain) * decayCoef;
                if (std::abs (value - sustain) < 1.0e-4f) { value = sustain; stage = Stage::Sustain; }
                break;
            case Stage::Sustain: value = sustain; break;
            case Stage::Release:
                value *= releaseCoef;
                if (value < 1.0e-5f) { value = 0.0f; stage = Stage::Idle; }
                break;
            case Stage::Idle: default: value = 0.0f; break;
        }
        return value;
    }
};

// ---------------------------------------------------------------- SVF (Cytomic / TPT)
struct SVF
{
    float ic1 = 0.0f, ic2 = 0.0f;
    void reset() { ic1 = ic2 = 0.0f; }
    inline float lowpass (float v0, float a1, float a2, float a3) noexcept
    {
        const float v3 = v0 - ic2;
        const float v1 = a1 * ic1 + a2 * v3;
        const float v2 = ic2 + a2 * ic1 + a3 * v3;
        ic1 = 2.0f * v1 - ic1;
        ic2 = 2.0f * v2 - ic2;
        return v2;
    }
};

// ---------------------------------------------------------------- contexto por muestra
struct VoiceContext
{
    const StyleDef* style = &kStyles[0];
    float sampleRate = 96000.0f;
    float timbre = 0.5f;     // ya incluye mod-wheel
    float ratio = 2.0f;
    float zap = 0.0f;
    float cutoffHz = 4000.0f;
    float fold = 0.0f;
    float width = 0.3f;
    float glideCoef = 0.0f;  // 0 = sin glide
    float pitchBendSemis = 0.0f;
};

// ---------------------------------------------------------------- voz FM
class Voice
{
public:
    int note = -1;
    uint64_t age = 0;
    float velocity = 1.0f;
    float lastIndexNorm = 0.0f;

    void prepare (float sr)
    {
        sampleRate = sr;
        amp.setSampleRate (sr);
        mod.setSampleRate (sr);
        reset();
    }

    void reset()
    {
        amp.reset(); mod.reset();
        for (auto& s : side) s = Side{};
        fL.reset(); fR.reset();
        note = -1;
    }

    bool isActive() const { return amp.isActive(); }
    bool isReleasing() const { return amp.isReleasing(); }

    void configure (const StyleDef& st, float motion)
    {
        // MOTION: escala el decay de la envolvente de modulación (5 ms .. 3 s)
        const float modDecay = 0.005f * std::pow (600.0f, motion);
        const float sustainScale = 0.35f + 0.65f * motion;
        amp.set (st.ampA, st.ampD * (0.5f + motion * 1.5f), st.ampS, st.ampR);
        mod.set (0.0008f, modDecay, std::min (1.0f, st.modSustain * sustainScale + motion * 0.25f), st.ampR);
        pitchCoef  = std::exp (-1.0f / std::max (1.0f, st.pitchDecay * sampleRate * 0.33f));
        filterCoef = std::exp (-1.0f / std::max (1.0f, st.filterDecay * (0.5f + motion) * sampleRate * 0.33f));
    }

    // retrigger = false -> legato (solo cambia el tono)
    void start (int midiNote, float vel, bool retrigger, float startLog2Freq, bool hasStartFreq)
    {
        note = midiNote;
        velocity = vel;
        targetLog2 = log2FreqForNote (midiNote);
        if (! amp.isActive() || ! hasStartFreq)
            currentLog2 = hasStartFreq ? startLog2Freq : targetLog2;

        if (retrigger || ! amp.isActive())
        {
            if (! amp.isActive())
            {
                for (auto& s : side) s = Side{};
                fL.reset(); fR.reset();
                vibTime = 0.0f;
            }
            amp.trigger();
            mod.trigger();
            pitchEnv = 1.0f;
            filterEnv = 1.0f;
        }
    }

    void stop() { amp.release(); mod.release(); }
    void kill() { reset(); }

    float currentLog2Freq() const { return currentLog2; }

    inline void render (const VoiceContext& c, float& outL, float& outR) noexcept
    {
        if (! amp.isActive()) return;
        const StyleDef& st = *c.style;
        const auto& S = sine();
        const float sr = c.sampleRate;

        // glide (portamento en dominio log)
        currentLog2 = targetLog2 + (currentLog2 - targetLog2) * c.glideCoef;

        // vibrato retrasado
        vibTime += 1.0f / sr;
        float vib = 0.0f;
        if (st.vibDepth > 0.0f)
        {
            vibPhase += st.vibRate / sr;
            if (vibPhase >= 1.0f) vibPhase -= 1.0f;
            const float fadeIn = st.vibDelay > 0.0f ? std::min (1.0f, vibTime / (st.vibDelay * 2.0f)) : 1.0f;
            vib = st.vibDepth * fadeIn * S (vibPhase);
        }

        const float semis = c.zap * 48.0f * pitchEnv + vib + c.pitchBendSemis;
        pitchEnv *= pitchCoef;
        const float f0 = std::exp2 (currentLog2 + semis * (1.0f / 12.0f));

        const float a = amp.next();
        const float m = mod.next();
        const float tShape = c.timbre * std::sqrt (c.timbre); // timbre^1.5
        const float index = tShape * st.indexMax * m * (0.75f + 0.25f * velocity);
        lastIndexNorm = tShape * m;
        const float i2 = index * st.mod2Level;
        const float fb = st.feedback * 1.6f * (0.4f + c.timbre);

        // unísono de 2 lados
        const float cents = st.unisonCents * (0.2f + c.width * 1.6f);
        const float det[2] = { std::exp2 (-cents / 1200.0f), std::exp2 (cents / 1200.0f) };
        float o[2];

        for (int k = 0; k < 2; ++k)
        {
            Side& sd = side[(size_t) k];
            const float f = f0 * det[k];
            const float incC  = f / sr;
            const float incM1 = f * c.ratio / sr;
            float y = 0.0f;

            switch (st.algo)
            {
                case Algo::Stack:
                {
                    const float incM2 = incM1 * st.mod2Mul;
                    const float m2 = S (sd.pm2 + fb * sd.fb * 0.159f);
                    sd.fb = 0.5f * (sd.fb + m2);
                    const float m1 = S (sd.pm1 + i2 * m2 * 0.159f);
                    y = S (sd.pc + index * m1 * 0.159f);
                    sd.pm2 += incM2;
                    break;
                }
                case Algo::Parallel:
                {
                    const float incM2 = incM1 * st.mod2Mul;
                    const float m2 = S (sd.pm2 + fb * sd.fb * 0.159f);
                    sd.fb = 0.5f * (sd.fb + m2);
                    const float m1 = S (sd.pm1);
                    y = S (sd.pc + (index * m1 + i2 * m2) * 0.159f);
                    sd.pm2 += incM2;
                    break;
                }
                case Algo::Dual:
                default:
                {
                    const float incM2 = incM1 * 0.5f;
                    const float m2 = S (sd.pm2 + fb * sd.fb * 0.159f);
                    sd.fb = 0.5f * (sd.fb + m2);
                    const float m1 = S (sd.pm1 + i2 * m2 * 0.159f);
                    const float c1 = S (sd.pc + index * m1 * 0.159f);
                    const float c2 = S (sd.pc2 + 0.6f * index * m1 * 0.159f);
                    y = 0.62f * c1 + 0.48f * c2;
                    sd.pm2 += incM2;
                    sd.pc2 += incC * st.mod2Mul * 1.0029f;
                    break;
                }
            }

            sd.pc  += incC;
            sd.pm1 += incM1;
            wrap (sd.pc); wrap (sd.pm1); wrap (sd.pm2); wrap (sd.pc2);

            // wavefolder
            if (c.fold > 0.001f)
            {
                const float g = 1.0f + c.fold * 5.0f;
                const float folded = S (y * g * 0.25f);
                const float mix = std::min (1.0f, c.fold * 4.0f);
                y += (folded - y) * mix;
            }
            o[k] = y;
        }

        // filtro con envolvente
        float fc = c.cutoffHz * std::exp2 (st.filterEnvOct * filterEnv * (0.4f + 0.6f * velocity));
        filterEnv *= filterCoef;
        fc = std::min (fc, sr * 0.45f);
        const float g = std::tan (3.14159265f * fc / sr);
        const float kq = 2.0f * (1.0f - st.reso * 0.93f);
        const float a1 = 1.0f / (1.0f + g * (g + kq));
        const float a2 = g * a1;
        const float a3 = g * a2;
        float l = fL.lowpass (o[0], a1, a2, a3);
        float r = fR.lowpass (o[1], a1, a2, a3);

        const float gain = a * (0.45f + 0.55f * velocity) * 0.22f;
        // paneo de unísono según WIDTH
        const float w = 0.5f + 0.5f * c.width;
        outL += gain * (l * w + r * (1.0f - w));
        outR += gain * (r * w + l * (1.0f - w));
    }

private:
    struct Side { float pc = 0, pm1 = 0, pm2 = 0, pc2 = 0, fb = 0; };
    std::array<Side, 2> side{};
    SVF fL, fR;
    Envelope amp, mod;
    float sampleRate = 96000.0f;
    float currentLog2 = 8.0f, targetLog2 = 8.0f;
    float pitchEnv = 0.0f, pitchCoef = 0.0f;
    float filterEnv = 0.0f, filterCoef = 0.0f;
    float vibPhase = 0.0f, vibTime = 0.0f;

    static inline void wrap (float& p) noexcept { if (p >= 1.0f) p -= std::floor (p); }
    static float log2FreqForNote (int n) { return std::log2 (440.0f) + ((float) n - 69.0f) / 12.0f; }
};

// ---------------------------------------------------------------- gestor de voces
class VoiceManager
{
public:
    static constexpr int kMaxVoices = 8;

    void prepare (float sr)
    {
        for (auto& v : voices) v.prepare (sr);
        held.clear(); held.reserve (128);
    }

    void allNotesOff() { for (auto& v : voices) v.kill(); held.clear(); }

    void setMono (bool m)
    {
        if (m != mono) { for (auto& v : voices) v.stop(); held.clear(); mono = m; }
    }

    void configure (const StyleDef& st, float motion)
    {
        for (auto& v : voices) v.configure (st, motion);
        legato = st.legato;
    }

    void noteOn (int note, float vel)
    {
        if (mono)
        {
            held.erase (std::remove (held.begin(), held.end(), note), held.end());
            held.push_back (note);
            auto& v = voices[0];
            const bool playing = v.isActive() && ! v.isReleasing();
            v.start (note, vel, ! (playing && legato), lastLog2, hasLast);
        }
        else
        {
            Voice* target = nullptr;
            for (auto& v : voices) if (! v.isActive()) { target = &v; break; }
            if (target == nullptr)
            {
                // robar: preferir voces en release, luego la más antigua
                for (auto& v : voices)
                    if (v.isReleasing() && (target == nullptr || v.age < target->age)) target = &v;
                if (target == nullptr)
                    for (auto& v : voices)
                        if (target == nullptr || v.age < target->age) target = &v;
            }
            target->age = ++counter;
            target->start (note, vel, true, lastLog2, hasLast && glideOn);
        }
        lastLog2 = std::log2 (440.0f) + ((float) note - 69.0f) / 12.0f;
        hasLast = true;
    }

    void noteOff (int note)
    {
        if (mono)
        {
            held.erase (std::remove (held.begin(), held.end(), note), held.end());
            auto& v = voices[0];
            if (v.note != note) return;
            if (! held.empty())
                v.start (held.back(), v.velocity, ! legato, v.currentLog2Freq(), true);
            else
                v.stop();
        }
        else
        {
            for (auto& v : voices)
                if (v.note == note && v.isActive() && ! v.isReleasing()) v.stop();
        }
    }

    inline void render (const VoiceContext& c, float& l, float& r) noexcept
    {
        for (auto& v : voices) v.render (c, l, r);
    }

    float activityLevel() const
    {
        float m = 0.0f;
        for (auto& v : voices) if (v.isActive()) m = std::max (m, v.lastIndexNorm);
        return m;
    }

    int activeVoices() const
    {
        int n = 0;
        for (auto& v : voices) if (v.isActive()) ++n;
        return n;
    }

    bool glideOn = false;

private:
    std::array<Voice, kMaxVoices> voices;
    std::vector<int> held;
    bool mono = true, legato = true, hasLast = false;
    float lastLog2 = 8.0f;
    uint64_t counter = 0;
};

// ---------------------------------------------------------------- delay ping-pong sincronizado
class PingPongDelay
{
public:
    void prepare (float sr)
    {
        sampleRate = sr;
        const int n = (int) (sr * 2.5f) + 4;
        bufL.assign ((size_t) n, 0.0f);
        bufR.assign ((size_t) n, 0.0f);
        pos = 0; lpL = lpR = hpL = hpR = 0.0f;
        smoothedDelay = -1.0f;
    }

    void clear()
    {
        std::fill (bufL.begin(), bufL.end(), 0.0f);
        std::fill (bufR.begin(), bufR.end(), 0.0f);
        lpL = lpR = hpL = hpR = 0.0f;
    }

    void process (float* L, float* R, int n, float amount, double bpm)
    {
        if (bufL.empty()) return;
        const int size = (int) bufL.size();
        const double beats = 0.75; // 3/16 (corchea con puntillo) — el clásico psy
        float target = (float) (beats * 60.0 / std::clamp (bpm, 60.0, 220.0)) * sampleRate;
        target = std::min (target, (float) size - 4.0f);
        if (smoothedDelay < 0.0f) smoothedDelay = target;
        const float fbk = 0.25f + amount * 0.45f;
        const float wet = std::min (1.0f, amount * 0.75f);
        const float lpC = 0.35f, hpC = 0.015f;

        for (int i = 0; i < n; ++i)
        {
            smoothedDelay += (target - smoothedDelay) * 0.0005f;
            float rp = (float) pos - smoothedDelay;
            while (rp < 0.0f) rp += (float) size;
            const int i0 = (int) rp;
            const int i1 = (i0 + 1) % size;
            const float fr = rp - (float) i0;
            float dl = bufL[(size_t) i0] + fr * (bufL[(size_t) i1] - bufL[(size_t) i0]);
            float dr = bufR[(size_t) i0] + fr * (bufR[(size_t) i1] - bufR[(size_t) i0]);

            // tono del feedback: LP + HP suaves
            lpL += lpC * (dl - lpL); lpR += lpC * (dr - lpR);
            hpL += hpC * (lpL - hpL); hpR += hpC * (lpR - hpR);
            const float tl = lpL - hpL, tr = lpR - hpR;

            const float in = 0.5f * (L[i] + R[i]);
            bufL[(size_t) pos] = in + tr * fbk;
            bufR[(size_t) pos] = tl * fbk;
            if (++pos >= size) pos = 0;

            L[i] += wet * dl;
            R[i] += wet * dr;
        }
    }

private:
    std::vector<float> bufL, bufR;
    int pos = 0;
    float sampleRate = 48000.0f, smoothedDelay = -1.0f;
    float lpL = 0, lpR = 0, hpL = 0, hpR = 0;
};

// ---------------------------------------------------------------- GRIT (bitcrush + downsample)
class Grit
{
public:
    void process (float* L, float* R, int n, float amount)
    {
        if (amount < 0.001f) return;
        const float hold = 1.0f + amount * amount * 14.0f;
        const float bits = 16.0f - amount * 12.0f;
        const float steps = std::exp2 (bits);
        const float mix = std::min (1.0f, amount * 2.5f);
        for (int i = 0; i < n; ++i)
        {
            counter += 1.0f;
            if (counter >= hold) { counter -= hold; hL = L[i]; hR = R[i]; }
            const float cl = std::round (hL * steps) / steps;
            const float cr = std::round (hR * steps) / steps;
            L[i] += (cl - L[i]) * mix;
            R[i] += (cr - R[i]) * mix;
        }
    }
private:
    float counter = 0.0f, hL = 0.0f, hR = 0.0f;
};

} // namespace zenith
