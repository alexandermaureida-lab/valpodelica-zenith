#pragma once
#include <cstdint>

// ============================================================================
//  VALPODELICA ZENITH FM — Estilos ("motores") y presets de fábrica
//  Cada estilo define el algoritmo FM y todo el "conocimiento" de sonido que
//  se esconde detrás de las pocas perillas del panel.
// ============================================================================
namespace zenith
{

enum class Algo : int
{
    Stack = 0,     // M2 -> M1 -> C          (clásico lead psy / hi-tech)
    Parallel = 1,  // (M1 + M2) -> C, FB     (metálico / inarmónico)
    Dual = 2       // M1 -> C1 + C2          (dos portadoras, gordo / goa / prog)
};

struct StyleDef
{
    const char* name;
    const char* tagline;
    Algo algo;
    float mod2Mul;      // ratio de M2 relativo a M1 (o de C2 en Dual)
    float mod2Level;    // cantidad de M2
    float feedback;     // feedback de M2
    float indexMax;     // índice FM máximo (TIMBRE = 100 %)
    float ampA, ampD, ampS, ampR;  // envolvente de amplitud (s / nivel)
    float modSustain;   // sustain de la envolvente de modulación
    float pitchDecay;   // decay del ZAP (s)
    float filterEnvOct; // octavas de envolvente de filtro
    float filterDecay;  // s
    float reso;         // 0..1
    float vibDepth;     // semitonos
    float vibRate;      // Hz
    float vibDelay;     // s
    float unisonCents;  // detune de los 2 lados (escalado por WIDTH)
    bool mono;
    bool legato;
    uint32_t colour;    // acento de la interfaz (ARGB)
};

inline constexpr int kNumStyles = 8;

inline const StyleDef kStyles[kNumStyles] = {
    // name        tagline                                algo           m2Mul    m2Lv  fb    idx   A      D     S     R     modS  pDec   fEnv fDec  reso  vibD  vibR vibDl uni   mono  leg   colour
    { "HI-TECH",   "ZAPS / LASERS",            Algo::Stack,    2.0f,    0.60f,0.35f, 9.0f, 0.001f,0.12f,0.60f,0.08f,0.15f,0.025f,2.5f,0.08f,0.35f,0.00f,0.0f,0.00f, 6.0f, true, true, 0xffff1744 },
    { "PSY",       "FULL-ON / TWISTED",             Algo::Stack,    1.0f,    0.30f,0.20f, 6.0f, 0.002f,0.40f,0.80f,0.15f,0.35f,0.050f,1.5f,0.30f,0.30f,0.15f,5.5f,0.25f,10.0f, true, true, 0xffff1744 },
    { "DARK",      "NIGHT / METALLIC",          Algo::Parallel, 1.41421f,0.70f,0.60f,10.0f, 0.001f,0.20f,0.70f,0.10f,0.50f,0.040f,2.0f,0.12f,0.50f,0.00f,0.0f,0.00f,15.0f, true, true, 0xffff1744 },
    { "FOREST",    "GURGLES / ORGANIC",         Algo::Parallel, 2.71828f,0.50f,0.45f, 7.0f, 0.001f,0.15f,0.40f,0.20f,0.20f,0.015f,3.0f,0.06f,0.55f,0.30f,7.0f,0.05f, 8.0f, true, true, 0xffff1744 },
    { "GOA",       "ACID / RITUAL 90s",                 Algo::Dual,     1.0f,    0.40f,0.25f, 5.0f, 0.005f,0.50f,0.85f,0.25f,0.50f,0.080f,2.5f,0.35f,0.60f,0.20f,4.5f,0.40f,14.0f, true, true, 0xffff1744 },
    { "MINIMAL",   "BLIPS / CLICKS",                Algo::Stack,    4.0f,    0.20f,0.05f, 4.0f, 0.001f,0.09f,0.00f,0.08f,0.00f,0.010f,2.0f,0.05f,0.20f,0.00f,0.0f,0.00f, 0.0f, false,false,0xffff1744 },
    { "PROG",      "PLUCKS / GLASS",            Algo::Dual,     2.0f,    0.40f,0.10f, 3.5f, 0.003f,0.45f,0.30f,0.35f,0.10f,0.020f,1.5f,0.40f,0.15f,0.05f,5.0f,0.30f,18.0f, false,false,0xffff1744 },
    { "TECHNO",    "RUST / STABS",           Algo::Parallel, 3.14159f,0.80f,0.70f,12.0f, 0.001f,0.25f,0.50f,0.10f,0.30f,0.030f,1.5f,0.10f,0.40f,0.00f,0.0f,0.00f, 5.0f, true, false,0xffff1744 },
};

// Ratios armónicos del modulador (perilla RATIO)
inline constexpr int kNumRatios = 12;
inline const float kRatios[kNumRatios] = { 0.5f, 1.0f, 1.5f, 2.0f, 2.5f, 3.0f, 3.5f, 4.0f, 5.0f, 6.0f, 7.0f, 9.0f };
inline const char* kRatioNames[kNumRatios] = { "x0.5", "x1", "x1.5", "x2", "x2.5", "x3", "x3.5", "x4", "x5", "x6", "x7", "x9" };

struct Preset
{
    const char* name;
    int style;
    float timbre; int ratio; float motion, zap, cutoff, glide;
    float drive, fold, grit, width, delay, verb;
};

inline constexpr int kNumPresets = 29;

inline const Preset kPresets[kNumPresets] = {
    //  name                 st  timbre ratio motion zap   cutoff glide  drive fold  grit  width delay verb
    { "Laser Grid",          0,  0.70f, 5,  0.25f, 0.55f, 0.75f, 0.08f, 0.35f,0.20f,0.10f,0.30f,0.30f,0.15f },
    { "Hyperzap 220",        0,  0.85f, 7,  0.12f, 0.85f, 0.85f, 0.04f, 0.45f,0.35f,0.20f,0.20f,0.35f,0.10f },
    { "Neutron Stab",        0,  0.60f, 3,  0.08f, 0.40f, 0.65f, 0.00f, 0.55f,0.10f,0.30f,0.35f,0.25f,0.10f },
    { "Electric Arc",        0,  0.95f, 5,  0.16f, 0.72f, 0.92f, 0.03f, 0.60f,0.45f,0.15f,0.25f,0.28f,0.08f },
    { "Plasma Rattle",       0,  0.88f, 7,  0.10f, 0.60f, 0.88f, 0.02f, 0.50f,0.30f,0.20f,0.30f,0.32f,0.10f },
    { "Quantum Sweep",       0,  0.78f, 3,  0.35f, 0.90f, 0.80f, 0.10f, 0.40f,0.25f,0.05f,0.40f,0.40f,0.15f },

    { "Full-On Lead",        1,  0.55f, 3,  0.45f, 0.15f, 0.60f, 0.15f, 0.30f,0.10f,0.00f,0.45f,0.40f,0.30f },
    { "Morning Ritual",      1,  0.45f, 1,  0.60f, 0.05f, 0.50f, 0.22f, 0.20f,0.00f,0.00f,0.50f,0.38f,0.32f },
    { "Twisted Screamer",    1,  0.80f, 5,  0.30f, 0.30f, 0.70f, 0.10f, 0.55f,0.40f,0.10f,0.40f,0.35f,0.25f },

    { "Black Mass Lead",     2,  0.65f, 6,  0.30f, 0.30f, 0.55f, 0.05f, 0.60f,0.35f,0.25f,0.35f,0.30f,0.25f },
    { "Night Crawler",       2,  0.50f, 1,  0.55f, 0.20f, 0.40f, 0.12f, 0.70f,0.20f,0.15f,0.25f,0.45f,0.35f },
    { "Metal Throat",        2,  0.90f, 8,  0.20f, 0.45f, 0.70f, 0.03f, 0.75f,0.55f,0.35f,0.30f,0.25f,0.20f },
    { "Abyss Choir",         2,  0.70f, 2,  0.50f, 0.15f, 0.45f, 0.15f, 0.65f,0.40f,0.20f,0.45f,0.40f,0.35f },
    { "Razor Ghost",         2,  0.80f, 10, 0.18f, 0.55f, 0.62f, 0.04f, 0.70f,0.50f,0.30f,0.25f,0.30f,0.20f },

    { "Gurgle Spirit",       3,  0.60f, 4,  0.20f, 0.40f, 0.45f, 0.10f, 0.45f,0.25f,0.15f,0.25f,0.45f,0.35f },
    { "Mushroom Talk",       3,  0.70f, 3,  0.35f, 0.25f, 0.35f, 0.18f, 0.50f,0.30f,0.10f,0.30f,0.50f,0.40f },
    { "Swamp Laser",         3,  0.80f, 6,  0.12f, 0.70f, 0.55f, 0.06f, 0.40f,0.20f,0.25f,0.20f,0.40f,0.30f },

    { "Goa Acid 303",        4,  0.50f, 1,  0.55f, 0.10f, 0.45f, 0.20f, 0.40f,0.00f,0.00f,0.55f,0.50f,0.40f },
    { "Temple Sunrise",      4,  0.40f, 3,  0.75f, 0.05f, 0.55f, 0.25f, 0.25f,0.00f,0.00f,0.75f,0.55f,0.55f },
    { "Squelch Mantra",      4,  0.65f, 1,  0.30f, 0.20f, 0.30f, 0.15f, 0.55f,0.15f,0.05f,0.45f,0.45f,0.35f },

    { "Minimal Blip",        5,  0.40f, 1,  0.15f, 0.20f, 0.70f, 0.00f, 0.20f,0.00f,0.20f,0.20f,0.45f,0.25f },
    { "Click Pluck",         5,  0.55f, 3,  0.06f, 0.35f, 0.80f, 0.00f, 0.30f,0.10f,0.30f,0.15f,0.35f,0.20f },
    { "Dub Ping",            5,  0.30f, 7,  0.25f, 0.10f, 0.50f, 0.00f, 0.15f,0.00f,0.10f,0.35f,0.65f,0.50f },

    { "Prog Pluck",          6,  0.40f, 3,  0.40f, 0.00f, 0.55f, 0.00f, 0.15f,0.00f,0.00f,0.70f,0.50f,0.50f },
    { "Deep Glass",          6,  0.55f, 7,  0.55f, 0.00f, 0.65f, 0.00f, 0.10f,0.00f,0.00f,0.80f,0.55f,0.65f },
    { "Stellar Arp",         6,  0.35f, 1,  0.25f, 0.05f, 0.60f, 0.00f, 0.20f,0.05f,0.00f,0.65f,0.60f,0.45f },

    { "Warehouse FM",        7,  0.50f, 2,  0.30f, 0.25f, 0.60f, 0.00f, 0.55f,0.30f,0.30f,0.20f,0.25f,0.20f },
    { "Rust Stab",           7,  0.70f, 5,  0.15f, 0.35f, 0.55f, 0.00f, 0.70f,0.45f,0.45f,0.25f,0.20f,0.15f },
    { "Acid Steel",          7,  0.85f, 9,  0.40f, 0.50f, 0.65f, 0.08f, 0.65f,0.50f,0.25f,0.30f,0.30f,0.20f },
};

inline int firstPresetOfStyle (int style)
{
    for (int i = 0; i < kNumPresets; ++i)
        if (kPresets[i].style == style) return i;
    return 0;
}

} // namespace zenith
