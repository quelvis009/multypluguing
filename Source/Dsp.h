// Procesamiento de audio de Multiplugin. C++ puro (sin JUCE) para poder probarlo aparte.
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace r44 {

constexpr int kNumKnobs = 10;
constexpr double kPi = 3.14159265358979323846;

enum ModuleType { Empty = 0, Valvula, Cinta, EqConsola, EqSeda, CompRayo, CompLuz, DeEsser, Aire, Microfono,
                  TuboDoble, EqTubo, EqCurva, CompBus, CompTubo, DeEsserSuave, Eter,
                  MicTokio, MicViena, MicBerlin, MicChicago,
                  ReverbSalas, Delay, ReductorRuido, ReductorResp, EqDinamico, CompParalelo, Doubler, Ensanchador, Filtro, NumTypes };

struct KnobInfo { const char* name = ""; float min = 0, max = 1, def = 0; const char* unit = ""; bool isLog = false; };
struct ModuleInfo { const char* name; const char* category; unsigned colour; KnobInfo knobs[kNumKnobs]; };

#define NOKNOB { "", 0.f, 1.f, 0.f, "", false }

inline const ModuleInfo& info (int type)
{
    static const ModuleInfo table[NumTypes] = {
        { "Vacio", "", 0xff333344, { NOKNOB, NOKNOB, NOKNOB, NOKNOB, NOKNOB, NOKNOB } },
        { "Valvula", "SATURADOR", 0xffff7a3d, {
            { "Drive", 0, 24, 3, "dB", false }, { "Color", 0, 100, 30, "%", false }, { "Tono", 2000, 20000, 16000, "Hz", true },
            { "Salida", -12, 12, 0, "dB", false }, { "Mezcla", 0, 100, 100, "%", false }, NOKNOB } },
        { "Cinta", "SATURADOR", 0xffffb830, {
            { "Entrada", 0, 18, 3, "dB", false }, { "Cuerpo", 0, 6, 2, "dB", false }, { "Brillo", 6000, 20000, 15000, "Hz", true },
            { "Salida", -12, 12, 0, "dB", false }, { "Mezcla", 0, 100, 100, "%", false }, NOKNOB } },
        { "EQ Consola", "ECUALIZADOR", 0xff2ee6a6, {
            { "60", -12, 12, 0, "dB", false }, { "120", -12, 12, 0, "dB", false }, { "250", -12, 12, 0, "dB", false }, { "500", -12, 12, 0, "dB", false }, { "1k", -12, 12, 0, "dB", false }, { "2k", -12, 12, 0, "dB", false }, { "4k", -12, 12, 0, "dB", false }, { "8k", -12, 12, 0, "dB", false }, { "16k", -12, 12, 0, "dB", false }, 
            { "Salida", -12, 12, 0, "dB", false } } },
        { "EQ Seda", "ECUALIZADOR", 0xff35d0e8, {
            { "Sube graves", 0, 12, 0, "dB", false }, { "Baja graves", 0, 12, 0, "dB", false }, { "Sube agudos", 0, 12, 0, "dB", false },
            { "Frec. agudos", 3000, 16000, 10000, "Hz", true }, { "Ancho", 0.4f, 2.5f, 0.8f, "Q", false }, { "Baja agudos", 0, 12, 0, "dB", false } } },
        { "Comp Rayo", "COMPRESOR", 0xffff4d7d, {
            { "Entrada", 0, 30, 0, "dB", false }, { "Ratio", 2, 20, 4, ":1", true }, { "Ataque", 0.05f, 5, 0.5f, "ms", true },
            { "Release", 50, 800, 150, "ms", true }, { "Salida", -18, 18, 0, "dB", false }, { "Mezcla", 0, 100, 100, "%", false } } },
        { "Comp Luz", "COMPRESOR", 0xffb57bff, {
            { "Umbral", -40, 0, -18, "dB", false }, { "Ganancia", 0, 18, 0, "dB", false }, { "Filtro detector", 20, 500, 90, "Hz", true },
            { "Mezcla", 0, 100, 100, "%", false }, NOKNOB, NOKNOB } },
        { "De-Esser", "VOCES", 0xff6c8cff, {
            { "Frecuencia", 3000, 10000, 6000, "Hz", true }, { "Umbral", -50, 0, -28, "dB", false }, { "Rango", 0, 18, 8, "dB", false },
            { "Escuchar", 0, 1, 0, "", false }, NOKNOB, NOKNOB } },
        { "Aire", "VOCES", 0xff9be7ff, {
            { "Aire", 0, 12, 2, "dB", false }, { "Presencia", 0, 6, 1, "dB", false }, { "Salida", -12, 12, 0, "dB", false },
            NOKNOB, NOKNOB, NOKNOB } },
        { "Microfono", "MICROFONOS", 0xffe8e26a, {
            { "Modelo", 0, 4, 0, "", false }, { "Cantidad", 0, 100, 80, "%", false }, { "Cercania", -6, 6, 0, "dB", false },
            { "Aire", -6, 6, 0, "dB", false }, { "Salida", -12, 12, 0, "dB", false }, NOKNOB } },
        { "Tubo Doble", "SATURADOR", 0xffff5a2a, {
            { "Drive", 0, 30, 4, "dB", false },
            { "Cuerpo", -3, 9, 1, "dB", false },
            { "Brillo", 3000, 18000, 11000, "Hz", true },
            { "Salida", -12, 12, 0, "dB", false },
            { "Mezcla", 0, 100, 100, "%", false },
            NOKNOB } },
        { "EQ Tubo", "ECUALIZADOR", 0xff5ac8ff, {
            { "Graves", -12, 12, 0, "dB", false },
            { "Medios", -10, 10, 0, "dB", false },
            { "Frecuencia", 300, 5000, 1200, "Hz", true },
            { "Presencia", 0, 8, 0, "dB", false },
            { "Agudos", -12, 12, 0, "dB", false },
            { "Calor", 0, 100, 25, "%", false },
            { "Salida", -12, 12, 0, "dB", false } } },
        { "EQ Curva", "ECUALIZADOR", 0xff3dffb0, {
            { "Graves", -15, 15, 0, "dB", false },
            { "Frec. media", 200, 6000, 1200, "Hz", true },
            { "Medios", -15, 15, 0, "dB", false },
            { "Ancho", 0.3, 4, 1, "Q", true },
            { "Agudos", -15, 15, 0, "dB", false },
            { "Salida", -12, 12, 0, "dB", false } } },
        { "Comp Bus", "COMPRESOR", 0xffd0d0d0, {
            { "Umbral", -40, 0, -18, "dB", false },
            { "Ratio", 1.5, 10, 2, ":1", true },
            { "Ataque", 0.1, 30, 10, "ms", true },
            { "Release", 50, 1200, 200, "ms", true },
            { "Ganancia", 0, 18, 2, "dB", false },
            { "Mezcla", 0, 100, 100, "%", false } } },
        { "Comp Tubo", "COMPRESOR", 0xffffa050, {
            { "Entrada", 0, 24, 0, "dB", false },
            { "Umbral", -40, 0, -20, "dB", false },
            { "Tiempo", 1, 6, 3, "", false },
            { "Calor", 0, 100, 35, "%", false },
            { "Ganancia", -6, 18, 0, "dB", false },
            { "Mezcla", 0, 100, 100, "%", false } } },
        { "De-Esser Suave", "VOCES", 0xff8ca8ff, {
            { "Frecuencia", 3000, 10000, 6500, "Hz", true },
            { "Umbral", -50, 0, -30, "dB", false },
            { "Rango", 0, 15, 6, "dB", false },
            { "Ancho", 0.7, 5, 2, "Q", false },
            NOKNOB,
            NOKNOB } },
        { "Eter", "VOCES", 0xffd59bff, {
            { "Frecuencia", 2000, 9000, 4500, "Hz", true },
            { "Brillo", 0, 100, 15, "%", false },
            { "Aire", 0, 12, 1, "dB", false },
            { "Salida", -12, 12, 0, "dB", false },
            NOKNOB,
            NOKNOB } },
        { "Mic Tokio", "MICROFONOS", 0xfff0f0f0, {
            { "Cantidad", 0, 100, 70, "%", false },
            { "Cercania", -6, 6, 0, "dB", false },
            { "Aire", -6, 6, 0, "dB", false },
            { "Salida", -12, 12, 0, "dB", false },
            NOKNOB,
            NOKNOB } },
        { "Mic Viena", "MICROFONOS", 0xffffd070, {
            { "Cantidad", 0, 100, 70, "%", false },
            { "Cercania", -6, 6, 0, "dB", false },
            { "Aire", -6, 6, 0, "dB", false },
            { "Salida", -12, 12, 0, "dB", false },
            NOKNOB,
            NOKNOB } },
        { "Mic Berlin", "MICROFONOS", 0xffb8c4d8, {
            { "Cantidad", 0, 100, 70, "%", false },
            { "Cercania", -6, 6, 0, "dB", false },
            { "Aire", -6, 6, 0, "dB", false },
            { "Salida", -12, 12, 0, "dB", false },
            NOKNOB,
            NOKNOB } },
        { "Mic Chicago", "MICROFONOS", 0xffff8060, {
            { "Cantidad", 0, 100, 70, "%", false },
            { "Cercania", -6, 6, 0, "dB", false },
            { "Aire", -6, 6, 0, "dB", false },
            { "Salida", -12, 12, 0, "dB", false },
            NOKNOB,
            NOKNOB } },
        { "Reverb Salas", "REVERB", 0xff00b3a4, {
            { "Sala", 0, 7, 3, "", false },
            { "Tiempo", 0.1f, 8, 1.5f, "s", true },
            { "Tamano", 0.5f, 2, 1, "x", true },
            { "Predelay", 0, 250, 20, "ms", false },
            { "Amortig.", 1000, 16000, 6000, "Hz", true },
            { "Difusion", 0, 100, 70, "%", false },
            { "Corte graves", 20, 600, 80, "Hz", true },
            { "Corte agudos", 2000, 20000, 14000, "Hz", true },
            { "Ancho", 0, 200, 100, "%", false },
            { "Mezcla", 0, 100, 25, "%", false } } },
        { "Delay", "DELAY", 0xffff6ec7, {
            { "Tiempo Izq", 1, 2000, 350, "ms", true },
            { "Tiempo Der", 1, 2000, 525, "ms", true },
            { "Feedback", 0, 95, 35, "%", false },
            { "Cruce", 0, 100, 0, "%", false },
            { "Corte graves", 20, 2000, 120, "Hz", true },
            { "Corte agudos", 1000, 20000, 6000, "Hz", true },
            { "Saturacion", 0, 100, 15, "%", false },
            { "Mod. prof.", 0, 8, 0.8f, "ms", false },
            { "Mod. vel.", 0.05f, 5, 0.6f, "Hz", true },
            { "Mezcla", 0, 100, 28, "%", false } } },
        { "Reductor Ruido", "LIMPIEZA", 0xff9ad65a, {
            { "Reduccion", 0, 30, 12, "dB", false },
            { "Sensibilidad", 0, 20, 6, "dB", false },
            { "Agudos", 0, 100, 50, "%", false },
            { "Corte graves", 20, 300, 40, "Hz", true },
            { "Ataque", 1, 50, 8, "ms", true },
            { "Release", 20, 800, 200, "ms", true },
            { "Adaptacion", 0, 100, 50, "%", false },
            { "Mezcla", 0, 100, 100, "%", false },
            { "Salida", -12, 12, 0, "dB", false },
            { "Escuchar", 0, 1, 0, "", false } } },
        { "Reductor Resp.", "LIMPIEZA", 0xff7ad4a0, {
            { "Reduccion", 0, 24, 12, "dB", false },
            { "Umbral", -60, -10, -30, "dB", false },
            { "Sensibilidad", 0, 100, 50, "%", false },
            { "Ataque", 5, 100, 20, "ms", true },
            { "Release", 20, 500, 120, "ms", true },
            { "Piso", -90, -40, -65, "dB", false },
            { "Retencion", 0, 300, 80, "ms", false },
            { "Mezcla", 0, 100, 100, "%", false },
            { "Salida", -12, 12, 0, "dB", false },
            { "Escuchar", 0, 1, 0, "", false } } },
        { "EQ Dinamico", "ECUALIZADOR", 0xff4be3d0, {
            { "Frecuencia", 40, 16000, 3000, "Hz", true },
            { "Ancho", 0.3f, 6, 1.2f, "Q", true },
            { "Umbral", -60, 0, -30, "dB", false },
            { "Rango", -18, 18, -6, "dB", false },
            { "Ataque", 0.5f, 100, 10, "ms", true },
            { "Release", 20, 1000, 150, "ms", true },
            { "Graves", -12, 12, 0, "dB", false },
            { "Agudos", -12, 12, 0, "dB", false },
            { "Salida", -12, 12, 0, "dB", false },
            { "Escuchar", 0, 1, 0, "", false } } },
        { "Comp Paralelo", "COMPRESOR", 0xfff25c54, {
            { "Umbral", -50, 0, -30, "dB", false },
            { "Ratio", 2, 40, 10, ":1", true },
            { "Ataque", 0.1f, 50, 5, "ms", true },
            { "Release", 20, 1000, 120, "ms", true },
            { "Rodilla", 0, 12, 6, "dB", false },
            { "Ganancia", 0, 30, 12, "dB", false },
            { "Filtro detector", 20, 500, 80, "Hz", true },
            { "Mezcla", 0, 100, 35, "%", false },
            { "Salida", -12, 12, 0, "dB", false },
            { "Calor", 0, 100, 0, "%", false } } },
        { "Doubler", "ESTEREO", 0xffb48cff, {
            { "Voces", 1, 4, 2, "", false },
            { "Retardo", 5, 60, 22, "ms", false },
            { "Desafinacion", 0, 40, 12, "cent", false },
            { "Variacion", 0, 100, 40, "%", false },
            { "Ancho", 0, 100, 80, "%", false },
            { "Brillo", 2000, 20000, 12000, "Hz", true },
            { "Corte graves", 20, 500, 120, "Hz", true },
            { "Nivel", -24, 0, -6, "dB", false },
            { "Salida", -12, 12, 0, "dB", false },
            NOKNOB } },
        { "Ensanchador", "ESTEREO", 0xff5fd0ff, {
            { "Ancho", 0, 200, 120, "%", false },
            { "Mono graves", 20, 400, 120, "Hz", true },
            { "Haas", 0, 30, 0, "ms", false },
            { "Decorrelacion", 0, 100, 30, "%", false },
            { "Brillo lados", -6, 6, 1.5f, "dB", false },
            { "Centro", -6, 6, 0, "dB", false },
            { "Salida", -12, 12, 0, "dB", false },
            { "Mezcla", 0, 100, 100, "%", false },
            NOKNOB, NOKNOB } },
        { "Filtro", "FILTRO", 0xffe0e0ff, {
            { "Paso alto", 20, 2000, 20, "Hz", true },
            { "Pend. alta", 1, 4, 2, "x12dB", false },
            { "Reson. alta", 0, 100, 0, "%", false },
            { "Paso bajo", 200, 20000, 20000, "Hz", true },
            { "Pend. baja", 1, 4, 2, "x12dB", false },
            { "Reson. baja", 0, 100, 0, "%", false },
            { "Salida", -12, 12, 0, "dB", false },
            { "Mezcla", 0, 100, 100, "%", false },
            NOKNOB, NOKNOB } },
    };
    return table[(type >= 0 && type < NumTypes) ? type : 0];
}

inline const char* micName (int i)
{
    static const char* names[] = { "Valvula brillante", "Valvula calida", "Condensador estudio", "Dinamico locucion", "Telefono" };
    return names[std::clamp (i, 0, 4)];
}

inline const char* roomName (int i)
{
    static const char* names[] = { "Cuarto", "Estudio", "Bano", "Sala de conciertos", "Auditorio", "Catedral", "Plato", "Cueva" };
    return names[std::clamp (i, 0, 7)];
}

inline float toReal (const KnobInfo& k, float v)
{
    v = std::clamp (v, 0.f, 1.f);
    return k.isLog ? k.min * std::pow (k.max / k.min, v) : k.min + (k.max - k.min) * v;
}

inline float toNorm (const KnobInfo& k, float real)
{
    return k.isLog ? std::log (real / k.min) / std::log (k.max / k.min) : (real - k.min) / (k.max - k.min);
}

inline float dbToGain (float db) { return std::pow (10.f, db / 20.f); }
inline float gainToDb (float g)  { return 20.f * std::log10 (std::max (g, 1.0e-6f)); }

struct Biquad
{
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] {}, z2[2] {};

    void reset() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }

    float run (int ch, float x)
    {
        const double y = b0 * x + z1[ch];
        z1[ch] = b1 * x - a1 * y + z2[ch];
        z2[ch] = b2 * x - a2 * y;
        return (float) y;
    }

    void set (double B0, double B1, double B2, double A0, double A1, double A2)
    {
        b0 = B0 / A0; b1 = B1 / A0; b2 = B2 / A0; a1 = A1 / A0; a2 = A2 / A0;
    }

    static double omega (double sr, double f) { return 2.0 * kPi * std::clamp (f, 10.0, sr * 0.45) / sr; }

    void lowPass (double sr, double f, double q)
    {
        const double w = omega (sr, f), c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 - c) / 2, 1 - c, (1 - c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void highPass (double sr, double f, double q)
    {
        const double w = omega (sr, f), c = std::cos (w), al = std::sin (w) / (2 * q);
        set ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al);
    }
    void peak (double sr, double f, double q, double db)
    {
        const double w = omega (sr, f), c = std::cos (w), al = std::sin (w) / (2 * q), A = std::pow (10.0, db / 40.0);
        set (1 + al * A, -2 * c, 1 - al * A, 1 + al / A, -2 * c, 1 - al / A);
    }
    void bandPass (double sr, double f, double q)
    {
        const double w = omega (sr, f), c = std::cos (w), al = std::sin (w) / (2 * q);
        set (al, 0, -al, 1 + al, -2 * c, 1 - al);
    }
    void allPass (double sr, double f, double q)
    {
        const double w = omega (sr, f), c = std::cos (w), al = std::sin (w) / (2 * q);
        set (1 - al, -2 * c, 1 + al, 1 + al, -2 * c, 1 - al);
    }
    // Respuesta en frecuencia en dB (para dibujar curvas).
    double magnitudeDb (double sr, double f) const
    {
        const double w = 2 * kPi * f / sr;
        const double c1 = std::cos (w), s1 = std::sin (w), c2 = std::cos (2 * w), s2 = std::sin (2 * w);
        const double nr = b0 + b1 * c1 + b2 * c2, ni = b1 * s1 + b2 * s2;
        const double dr = 1 + a1 * c1 + a2 * c2, di = a1 * s1 + a2 * s2;
        return 10 * std::log10 ((nr * nr + ni * ni) / (dr * dr + di * di) + 1.0e-12);
    }
    void shelf (double sr, double f, double db, bool high)
    {
        const double w = omega (sr, f), c = std::cos (w), A = std::pow (10.0, db / 40.0);
        const double k = 2 * std::sqrt (A) * std::sin (w) / 2 * std::sqrt (2.0);
        const double s = high ? -1.0 : 1.0;
        set (A * ((A + 1) - s * (A - 1) * c + k), 2 * s * A * ((A - 1) - s * (A + 1) * c), A * ((A + 1) - s * (A - 1) * c - k),
             (A + 1) + s * (A - 1) * c + k, -2 * s * ((A - 1) + s * (A + 1) * c), (A + 1) + s * (A - 1) * c - k);
    }
};

// Saturacion tanh con antialiasing por antiderivada (menos aspereza digital).
struct SoftClip
{
    double x1[2] {};
    void reset() { x1[0] = x1[1] = 0; }
    static double F (double x) { const double a = std::abs (x); return a + std::log1p (std::exp (-2 * a)) - std::log (2.0); }
    float run (int ch, float in, float bias)
    {
        const double x = in + bias, p = x1[ch] + bias, d = x - p;
        x1[ch] = in;
        const double y = std::abs (d) < 1.0e-4 ? std::tanh (0.5 * (x + p)) : (F (x) - F (p)) / d;
        return (float) (y - std::tanh ((double) bias));
    }
};

class Module
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate;
        const double k = sr / 44100.0;
        fdnSize = (int) (2600 * 4.2 * k) + 16;
        for (auto& v : fdn) v.assign ((size_t) fdnSize, 0.f);
        preSize = (int) (0.6 * sr) + 16;
        pre.assign ((size_t) preSize, 0.f);
        static const int apBase[4] = { 113, 163, 241, 337 };
        for (int i = 0; i < 4; ++i)
        {
            apLen[i] = std::max (8, (int) (apBase[i] * k));
            apb[i].assign ((size_t) apLen[i], 0.f);
        }
        dlySize = (int) (2.1 * sr) + 16;
        for (auto& v : dly) v.assign ((size_t) dlySize, 0.f);
        dblSize = (int) (0.3 * sr) + 16;
        dbl.assign ((size_t) dblSize, 0.f);
        haasSize = (int) (0.05 * sr) + 16;
        haas.assign ((size_t) haasSize, 0.f);
        dirty = false;
        reset();
    }

    void reset()
    {
        for (auto& f : bq) { f = Biquad(); }
        clip.reset();
        clip2.reset();
        env = env2 = 0; slow = 0; low[0] = low[1] = dcX[0] = dcX[1] = dcY[0] = dcY[1] = 0;
        primed = false;
        if (dirty)
        {
            for (auto& v : fdn) std::fill (v.begin(), v.end(), 0.f);
            for (auto& v : apb) std::fill (v.begin(), v.end(), 0.f);
            for (auto& v : dly) std::fill (v.begin(), v.end(), 0.f);
            std::fill (pre.begin(), pre.end(), 0.f);
            std::fill (dbl.begin(), dbl.end(), 0.f);
            std::fill (haas.begin(), haas.end(), 0.f);
            dirty = false;
        }
        fw = preW = dlyW = dblW = haasW = 0;
        for (int i = 0; i < 4; ++i) apIdx[i] = 0;
        for (int j = 0; j < 8; ++j) { fdnLp[j] = 0; revG[j] = 0; }
        revInit = timeInit = nrInit = false;
        sizeCur = 1; erCur = 1; erGCur = 0; dtL = dtR = 0; lfoPh = 0;
        static const double ph1[4] = { 0.0, 1.7, 3.1, 4.6 }, ph2[4] = { 0.9, 2.4, 3.8, 5.3 };
        for (int i = 0; i < 4; ++i) { dPh[i] = ph1[i]; dPh2[i] = ph2[i]; }
        for (int b = 0; b < 8; ++b) nrE[b] = nrFloor[b] = nrGain[b] = 0;
        brScore = brHold = brGain = 0; brLin = 1;
        dqEnv = dqGain = 0;
    }

    // knobs: valores normalizados 0..1. right puede ser igual a nullptr (mono).
    // Devuelve la reduccion de ganancia maxima en dB.
    float process (int type, float* left, float* right, int numSamples, const float* knobs)
    {
        if (type <= Empty || type >= NumTypes) return 0.f;
        float maxGr = 0.f;
        float* ch[2] = { left, right };
        const int nc = right != nullptr ? 2 : 1;

        for (int start = 0; start < numSamples; start += 32)
        {
            const int n = std::min (32, numSamples - start);
            float p[kNumKnobs];
            const float a = primed ? (float) (1.0 - std::exp (-n / (0.02 * sr))) : 1.f;
            for (int i = 0; i < kNumKnobs; ++i)
            {
                smooth[i] += a * (knobs[i] - smooth[i]);
                p[i] = toReal (info (type).knobs[i], smooth[i]);
            }
            primed = true;
            // Los selectores saltan de golpe, sin suavizado.
            if (type == Microfono) p[0] = toReal (info (type).knobs[0], knobs[0]);
            if (type == DeEsser)   p[3] = knobs[3];
            if (type == CompTubo)  p[2] = std::round (toReal (info (type).knobs[2], knobs[2]));
            if (type == ReverbSalas) p[0] = std::round (toReal (info (type).knobs[0], knobs[0]));
            if (type == ReductorRuido || type == ReductorResp || type == EqDinamico) p[9] = knobs[9];
            if (type == Filtro) { p[1] = std::round (toReal (info (type).knobs[1], knobs[1])); p[4] = std::round (toReal (info (type).knobs[4], knobs[4])); }

            float* c[2] = { ch[0] + start, nc > 1 ? ch[1] + start : nullptr };
            switch (type)
            {
                case Valvula:   valvula (c, nc, n, p); break;
                case Cinta:     cinta (c, nc, n, p); break;
                case EqConsola: eqConsola (c, nc, n, p); break;
                case EqSeda:    eqSeda (c, nc, n, p); break;
                case CompRayo:  maxGr = std::max (maxGr, compRayo (c, nc, n, p)); break;
                case CompLuz:   maxGr = std::max (maxGr, compLuz (c, nc, n, p)); break;
                case DeEsser:   maxGr = std::max (maxGr, deEsser (c, nc, n, p)); break;
                case Aire:      aire (c, nc, n, p); break;
                case Microfono: microfono (c, nc, n, p); break;
                case TuboDoble: tuboDoble (c, nc, n, p); break;
                case EqTubo:    eqTubo (c, nc, n, p); break;
                case EqCurva:   eqCurva (c, nc, n, p); break;
                case CompBus:   maxGr = std::max (maxGr, compBus (c, nc, n, p)); break;
                case CompTubo:  maxGr = std::max (maxGr, compTubo (c, nc, n, p)); break;
                case DeEsserSuave: maxGr = std::max (maxGr, deEsserSuave (c, nc, n, p)); break;
                case Eter:      eter (c, nc, n, p); break;
                case ReverbSalas:   reverb (c, nc, n, p); break;
                case Delay:         delayFx (c, nc, n, p); break;
                case ReductorRuido: maxGr = std::max (maxGr, reductorRuido (c, nc, n, p)); break;
                case ReductorResp:  maxGr = std::max (maxGr, reductorResp (c, nc, n, p)); break;
                case EqDinamico:    maxGr = std::max (maxGr, eqDinamico (c, nc, n, p)); break;
                case CompParalelo:  maxGr = std::max (maxGr, compParalelo (c, nc, n, p)); break;
                case Doubler:       doubler (c, nc, n, p); break;
                case Ensanchador:   ensanchador (c, nc, n, p); break;
                case Filtro:        filtro (c, nc, n, p); break;
                case MicTokio: case MicViena: case MicBerlin: case MicChicago: mic (type - MicTokio, c, nc, n, p); break;
                default: break;
            }
        }
        return maxGr;
    }

private:
    double sr = 44100.0;
    Biquad bq[20];
    SoftClip clip, clip2;
    float smooth[kNumKnobs] {};
    float env = 0, env2 = 0, slow = 0, low[2] {}, dcX[2] {}, dcY[2] {};
    bool primed = false;

    // Estado de los modulos nuevos
    std::vector<float> fdn[8], pre, apb[4], dly[2], dbl, haas;
    int fdnSize = 0, preSize = 0, dlySize = 0, dblSize = 0, haasSize = 0;
    int apLen[4] {}, apIdx[4] {};
    int fw = 0, preW = 0, dlyW = 0, dblW = 0, haasW = 0;
    bool dirty = false, revInit = false, timeInit = false, nrInit = false;
    float fdnLp[8] {}, revG[8] {}, sizeCur = 1, erCur = 1, erGCur = 0;
    double dtL = 0, dtR = 0, lfoPh = 0, dPh[4] {}, dPh2[4] {};
    float nrE[8] {}, nrFloor[8] {}, nrGain[8] {};
    float brScore = 0, brHold = 0, brGain = 0, brLin = 1, dqEnv = 0, dqGain = 0;

    float coef (double seconds) const { return (float) std::exp (-1.0 / (seconds * sr)); }

    float dcBlock (int c, float x)
    {
        const float y = x - dcX[c] + (float) (1.0 - 2 * kPi * 10.0 / sr) * dcY[c];
        dcX[c] = x; dcY[c] = y;
        return y;
    }

    void valvula (float* const* c, int nc, int n, const float* p)
    {
        const float drive = dbToGain (p[0]), bias = p[1] * 0.006f, out = dbToGain (p[3]) / std::pow (drive, 0.75f), mix = p[4] * 0.01f;
        bq[0].lowPass (sr, p[2], 0.707);
        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i)
            {
                const float dry = c[ch][i];
                const float wet = bq[0].run (ch, dcBlock (ch, clip.run (ch, dry * drive, bias))) * out;
                c[ch][i] = dry + mix * (wet - dry);
            }
    }

    void cinta (float* const* c, int nc, int n, const float* p)
    {
        const float drive = dbToGain (p[0]), out = dbToGain (p[3]) / std::pow (drive, 0.75f), mix = p[4] * 0.01f;
        bq[0].peak (sr, 90.0, 0.8, p[1]);
        bq[1].lowPass (sr, p[2], 0.6);
        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i)
            {
                const float dry = c[ch][i];
                const float wet = bq[1].run (ch, clip.run (ch, bq[0].run (ch, dry) * drive, 0.f)) * out;
                c[ch][i] = dry + mix * (wet - dry);
            }
    }

    void runFilters (float* const* c, int nc, int n, int numFilters, float gain)
    {
        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i)
            {
                float x = c[ch][i];
                for (int f = 0; f < numFilters; ++f) x = bq[f].run (ch, x);
                c[ch][i] = x * gain;
            }
    }

    // Ecualizador grafico de 9 bandas.
    void eqConsola (float* const* c, int nc, int n, const float* p)
    {
        static const double freqs[9] = { 60, 120, 250, 500, 1000, 2000, 4000, 8000, 16000 };
        for (int b = 0; b < 9; ++b) bq[b].peak (sr, freqs[b], 1.4, p[b]);
        runFilters (c, nc, n, 9, dbToGain (p[9]));
    }

    void eqSeda (float* const* c, int nc, int n, const float* p)
    {
        bq[0].shelf (sr, 70.0, p[0], false);
        bq[1].shelf (sr, 220.0, -p[1], false);
        bq[2].peak (sr, p[3], p[4], p[2]);
        bq[3].shelf (sr, 10000.0, -p[5], true);
        runFilters (c, nc, n, 4, 1.f);
    }

    void aire (float* const* c, int nc, int n, const float* p)
    {
        bq[0].shelf (sr, 12000.0, p[0], true);
        bq[1].peak (sr, 4800.0, 0.8, p[1]);
        runFilters (c, nc, n, 2, dbToGain (p[2]));
    }

    // Compresor rapido (estilo FET). Detector estereo enlazado.
    float compRayo (float* const* c, int nc, int n, const float* p)
    {
        const float in = dbToGain (p[0]), slope = 1.f - 1.f / p[1], out = dbToGain (p[4]), mix = p[5] * 0.01f;
        const float att = coef (p[2] * 0.001), rel = coef (p[3] * 0.001);
        float maxGr = 0;
        for (int i = 0; i < n; ++i)
        {
            float peak = 0;
            for (int ch = 0; ch < nc; ++ch) peak = std::max (peak, std::abs (c[ch][i] * in));
            const float target = std::max (0.f, gainToDb (peak) + 18.f) * slope;
            env = target + (target > env ? att : rel) * (env - target);
            maxGr = std::max (maxGr, env);
            const float g = dbToGain (-env);
            for (int ch = 0; ch < nc; ++ch)
            {
                const float dry = c[ch][i];
                const float wet = dry * in * g * out;
                c[ch][i] = dry + mix * (wet - dry);
            }
        }
        return maxGr;
    }

    // Compresor suave (estilo optico): release que depende de cuanto tiempo lleva comprimiendo.
    float compLuz (float* const* c, int nc, int n, const float* p)
    {
        const float thr = p[0], out = dbToGain (p[1]), mix = p[3] * 0.01f;
        const float det = coef (0.010), att = coef (0.012), fast = coef (0.060), slowRel = coef (1.2), memory = coef (0.8);
        bq[0].highPass (sr, p[2], 0.707);
        float maxGr = 0;
        for (int i = 0; i < n; ++i)
        {
            float power = 0;
            for (int ch = 0; ch < nc; ++ch) { const float s = bq[0].run (ch, c[ch][i]); power = std::max (power, s * s); }
            env2 = power + det * (env2 - power);
            const float over = gainToDb (std::sqrt (env2)) - thr;
            // rodilla de 10 dB, ratio 3:1
            const float knee = 10.f;
            float target = over <= -knee / 2 ? 0.f : over >= knee / 2 ? over : (over + knee / 2) * (over + knee / 2) / (2 * knee);
            target *= 2.f / 3.f;
            slow = target + memory * (slow - target);
            const float rel = slow > 3.f ? slowRel : fast;
            env = target + (target > env ? att : rel) * (env - target);
            maxGr = std::max (maxGr, env);
            const float g = dbToGain (-env) * out;
            for (int ch = 0; ch < nc; ++ch) c[ch][i] *= 1.f + mix * (g - 1.f);
        }
        return maxGr;
    }

    float deEsser (float* const* c, int nc, int n, const float* p)
    {
        const float freq = p[0], thr = p[1], range = p[2];
        const bool listen = p[3] > 0.5f;
        const float k = (float) std::exp (-2 * kPi * std::min ((double) freq, sr * 0.45) / sr);
        const float att = coef (0.001), rel = coef (0.060);
        bq[0].highPass (sr, freq, 0.9);
        float maxGr = 0;
        for (int i = 0; i < n; ++i)
        {
            float peak = 0;
            for (int ch = 0; ch < nc; ++ch) peak = std::max (peak, std::abs (bq[0].run (ch, c[ch][i])));
            env = peak + (peak > env ? att : rel) * (env - peak);
            const float gr = std::clamp ((gainToDb (env) - thr) * 0.8f, 0.f, range);
            maxGr = std::max (maxGr, gr);
            const float g = dbToGain (-gr);
            for (int ch = 0; ch < nc; ++ch)
            {
                const float x = c[ch][i];
                low[ch] = (1 - k) * x + k * low[ch];
                const float high = x - low[ch];
                c[ch][i] = listen ? high : low[ch] + g * high;
            }
        }
        return maxGr;
    }

    // Dos etapas de tubo en serie, mas agresivo y asimetrico que "Valvula".
    void tuboDoble (float* const* c, int nc, int n, const float* p)
    {
        const float drive = dbToGain (p[0]), out = dbToGain (p[3]) / std::pow (drive, 0.75f), mix = p[4] * 0.01f;
        bq[0].peak (sr, 220.0, 0.7, p[1]);
        bq[1].lowPass (sr, p[2], 0.707);
        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i)
            {
                const float dry = c[ch][i];
                const float a = clip.run (ch, bq[0].run (ch, dry) * drive, 0.45f);
                const float wet = bq[1].run (ch, dcBlock (ch, clip2.run (ch, a * 1.6f, -0.2f))) * out;
                c[ch][i] = dry + mix * (wet - dry);
            }
    }

    void eqTubo (float* const* c, int nc, int n, const float* p)
    {
        bq[0].shelf (sr, 90.0, p[0], false);
        bq[1].peak (sr, p[2], 0.6, p[1]);
        bq[2].peak (sr, 5000.0, 0.8, p[3]);
        bq[3].shelf (sr, 10000.0, p[4], true);
        const float warm = p[5] * 0.01f, drive = 1.f + 2.f * warm, out = dbToGain (p[6]);
        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i)
            {
                float x = c[ch][i];
                for (int f = 0; f < 4; ++f) x = bq[f].run (ch, x);
                const float wet = dcBlock (ch, clip.run (ch, x * drive, 0.25f)) / drive;
                c[ch][i] = (x + warm * (wet - x)) * out;
            }
    }

    void eqCurva (float* const* c, int nc, int n, const float* p)
    {
        bq[0].shelf (sr, 120.0, p[0], false);
        bq[1].peak (sr, p[1], p[3], p[2]);
        bq[2].shelf (sr, 7000.0, p[4], true);
        runFilters (c, nc, n, 3, dbToGain (p[5]));
    }

    // Compresor de bus (estilo VCA): preciso, para pegar la mezcla.
    float compBus (float* const* c, int nc, int n, const float* p)
    {
        const float thr = p[0], slope = 1.f - 1.f / p[1], out = dbToGain (p[4]), mix = p[5] * 0.01f;
        const float att = coef (p[2] * 0.001), rel = coef (p[3] * 0.001), det = coef (0.005);
        float maxGr = 0;
        for (int i = 0; i < n; ++i)
        {
            float power = 0;
            for (int ch = 0; ch < nc; ++ch) power = std::max (power, c[ch][i] * c[ch][i]);
            env2 = power + det * (env2 - power);
            const float over = gainToDb (std::sqrt (env2 * 2.f)) - thr;
            const float target = over <= -3.f ? 0.f : over >= 3.f ? over * slope : (over + 3.f) * (over + 3.f) / 12.f * slope;
            env = target + (target > env ? att : rel) * (env - target);
            maxGr = std::max (maxGr, env);
            const float g = dbToGain (-env) * out;
            for (int ch = 0; ch < nc; ++ch) c[ch][i] *= 1.f + mix * (g - 1.f);
        }
        return maxGr;
    }

    // Compresor de tubo (vari-mu): el ratio crece cuanto mas comprime; lento y calido.
    float compTubo (float* const* c, int nc, int n, const float* p)
    {
        static const double attacks[6]  = { 0.002, 0.005, 0.010, 0.020, 0.035, 0.050 };
        static const double releases[6] = { 0.15, 0.30, 0.60, 1.0, 1.8, 3.0 };
        const int t = std::clamp ((int) std::lround (p[2]) - 1, 0, 5);
        const float att = coef (attacks[t]), rel = coef (releases[t]), det = coef (0.015);
        const float in = dbToGain (p[0]), thr = p[1], warm = p[3] * 0.01f, out = dbToGain (p[4]), mix = p[5] * 0.01f;
        float maxGr = 0;
        for (int i = 0; i < n; ++i)
        {
            float power = 0;
            for (int ch = 0; ch < nc; ++ch) { const float s = c[ch][i] * in; power = std::max (power, s * s); }
            env2 = power + det * (env2 - power);
            const float over = std::max (0.f, gainToDb (std::sqrt (env2 * 2.f)) - thr);
            const float target = over * over / (over + 8.f);
            env = target + (target > env ? att : rel) * (env - target);
            maxGr = std::max (maxGr, env);
            const float g = dbToGain (-env);
            for (int ch = 0; ch < nc; ++ch)
            {
                const float dry = c[ch][i], x = dry * in * g;
                const float tube = dcBlock (ch, clip.run (ch, x * 1.5f, 0.3f)) / 1.4f;
                const float wet = (x + warm * (tube - x)) * out;
                c[ch][i] = dry + mix * (wet - dry);
            }
        }
        return maxGr;
    }

    // De-esser suave: baja solo una banda estrecha cuando aparece la "s".
    float deEsserSuave (float* const* c, int nc, int n, const float* p)
    {
        const float att = coef (0.002), rel = coef (0.080);
        bq[0].bandPass (sr, p[0], p[3]);
        float peak = env;
        for (int i = 0; i < n; ++i)
        {
            float x = 0;
            for (int ch = 0; ch < nc; ++ch) x = std::max (x, std::abs (bq[0].run (ch, c[ch][i])));
            peak = x + (x > peak ? att : rel) * (peak - x);
        }
        env = peak;
        const float gr = std::clamp ((gainToDb (peak) - p[1]) * 0.7f, 0.f, p[2]);
        bq[1].peak (sr, p[0], p[3], -gr);
        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i) c[ch][i] = bq[1].run (ch, c[ch][i]);
        return gr;
    }

    // Excitador de armonicos + realce de aire.
    void eter (float* const* c, int nc, int n, const float* p)
    {
        bq[0].highPass (sr, p[0], 0.707);
        bq[1].highPass (sr, p[0], 0.707);
        bq[2].shelf (sr, 13000.0, p[2], true);
        const float amount = p[1] * 0.01f, out = dbToGain (p[3]);
        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i)
            {
                const float x = c[ch][i];
                const float harm = bq[1].run (ch, clip.run (ch, bq[0].run (ch, x) * 5.f, 0.3f));
                c[ch][i] = bq[2].run (ch, x + amount * 0.35f * harm) * out;
            }
    }

    // Microfonos individuales: Tokio, Viena, Berlin, Chicago (curvas aproximadas).
    void mic (int model, float* const* c, int nc, int n, const float* p)
    {
        struct Curve { float hp, bodyHz, bodyDb, mudHz, mudDb, presHz, presDb, topHz, topDb, airDb, lp, drive; };
        static const Curve curves[4] = {
            { 70, 200, 0.5f, 350, -3.5f, 6500, 3.0f, 10000, 1.5f,  3.0f, 20000, 1.25f },
            { 40, 100, 0.5f, 500, -2.0f, 3800, 2.0f, 12000, 3.5f,  2.5f, 20000, 1.05f },
            { 50, 150, 2.5f, 300, -0.5f, 2800, 1.5f,  9000, 2.5f,  0.5f, 18000, 1.15f },
            { 90, 180, 1.5f, 450, -2.0f, 3500, 3.5f,  6000, 1.0f, -4.0f, 13000, 1.40f },
        };
        const Curve& m = curves[std::clamp (model, 0, 3)];
        const float amt = p[0] * 0.01f;
        bq[0].highPass (sr, 20.0 + (m.hp - 20.0) * amt, 0.707);
        bq[1].peak (sr, m.bodyHz, 0.8, m.bodyDb * amt + p[1]);
        bq[2].peak (sr, m.mudHz, 1.1, m.mudDb * amt);
        bq[3].peak (sr, m.presHz, 0.9, m.presDb * amt);
        bq[4].peak (sr, m.topHz, 1.0, m.topDb * amt);
        bq[5].shelf (sr, 11000.0, m.airDb * amt + p[2], true);
        const double top = std::min (20000.0, sr * 0.45);
        bq[6].lowPass (sr, top * std::pow (std::min ((double) m.lp, top) / top, (double) amt), 0.707);
        const float drive = 1.f + (m.drive - 1.f) * amt, out = dbToGain (p[3]);
        const float sat = std::clamp ((drive - 1.f) * 1.5f, 0.f, 1.f);
        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i)
            {
                float x = c[ch][i];
                for (int f = 0; f < 7; ++f) x = bq[f].run (ch, x);
                const float wet = clip.run (ch, x * drive, 0.f) / drive;
                c[ch][i] = (x + sat * (wet - x)) * out;
            }
    }

    // Color de microfono: curvas aproximadas de cada familia, no mediciones de un equipo real.
    void microfono (float* const* c, int nc, int n, const float* p)
    {
        struct Curve { float hp, bodyHz, bodyDb, mudHz, mudDb, presHz, presDb, presQ, airDb, lp, drive; };
        static const Curve curves[5] = {
            {  80, 180, 1.0f,  350, -3.0f, 5500, 3.0f, 0.8f,  3.0f, 20000, 1.2f },
            {  40, 130, 3.0f,  400, -1.0f, 3500, 2.0f, 0.7f,  1.5f, 17000, 1.8f },
            {  50, 120, 1.0f,  300, -1.0f, 4500, 2.0f, 0.9f,  2.0f, 19000, 1.0f },
            {  70, 160, 1.5f,  450, -1.5f, 3000, 3.0f, 0.9f, -2.0f, 14000, 1.3f },
            { 400, 800, 2.0f,  250, -6.0f, 1800, 6.0f, 1.0f, -6.0f,  3400, 2.5f },
        };
        const Curve& m = curves[std::clamp ((int) std::lround (p[0]), 0, 4)];
        const float amt = p[1] * 0.01f;
        bq[0].highPass (sr, 20.0 + (m.hp - 20.0) * amt, 0.707);
        bq[1].peak (sr, m.bodyHz, 0.8, m.bodyDb * amt + p[2]);
        bq[2].peak (sr, m.mudHz, 1.1, m.mudDb * amt);
        bq[3].peak (sr, m.presHz, m.presQ, m.presDb * amt);
        bq[4].shelf (sr, 11000.0, m.airDb * amt + p[3], true);
        const double top = std::min (20000.0, sr * 0.45);
        bq[5].lowPass (sr, top * std::pow (std::min ((double) m.lp, top) / top, (double) amt), 0.707);
        const float drive = 1.f + (m.drive - 1.f) * amt, out = dbToGain (p[4]);
        const float sat = std::clamp ((drive - 1.f) * 1.5f, 0.f, 1.f);
        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i)
            {
                float x = c[ch][i];
                for (int f = 0; f < 6; ++f) x = bq[f].run (ch, x);
                const float wet = clip.run (ch, x * drive, 0.f) / drive;
                c[ch][i] = (x + sat * (wet - x)) * out;
            }
    }

    // =====================================================================
    // Modulos nuevos. Los buffers se reservan en prepare(); en el hilo de audio no se reserva memoria.
    // =====================================================================

    // Lectura con interpolacion lineal. w = posicion de escritura, d = retardo en muestras.
    static float readBuf (const std::vector<float>& b, int w, double d)
    {
        const int size = (int) b.size();
        double rp = (double) w - d;
        if (rp < 0.0) rp += (double) size;
        int i0 = (int) rp;
        const float fr = (float) (rp - (double) i0);
        if (i0 >= size) i0 -= size;
        int i1 = i0 + 1;
        if (i1 >= size) i1 = 0;
        return b[(size_t) i0] + fr * (b[(size_t) i1] - b[(size_t) i0]);
    }

    static void fwht8 (float* v)
    {
        for (int h = 1; h < 8; h *= 2)
            for (int i = 0; i < 8; i += h * 2)
                for (int j = i; j < i + h; ++j)
                {
                    const float a = v[j], b = v[j + h];
                    v[j] = a + b; v[j + h] = a - b;
                }
    }

    // ---------------- Reverb de salas (red de retardos con realimentacion, 8 lineas) ----------------
    struct Room { float rt, size, damp, diff, er, erScale; };

    void reverb (float* const* c, int nc, int n, const float* p)
    {
        //                          rt     size   damp   diff   er     erScale
        static const Room rooms[8] = {
            { 0.50f, 0.35f, 0.90f, 0.55f, 1.00f, 0.45f },   // Cuarto
            { 0.70f, 0.50f, 0.80f, 0.70f, 0.80f, 0.70f },   // Estudio
            { 0.90f, 0.45f, 1.50f, 0.50f, 1.00f, 0.50f },   // Bano (azulejos, brillante)
            { 1.00f, 1.00f, 0.85f, 0.85f, 0.60f, 1.30f },   // Sala de conciertos
            { 1.15f, 1.30f, 0.75f, 0.80f, 0.50f, 1.70f },   // Auditorio
            { 2.20f, 2.00f, 0.60f, 0.90f, 0.25f, 2.40f },   // Catedral
            { 1.00f, 0.60f, 1.60f, 1.00f, 0.00f, 1.00f },   // Plato
            { 1.80f, 1.70f, 0.50f, 0.65f, 0.40f, 2.00f },   // Cueva
        };
        static const float base[8] = { 1087, 1283, 1481, 1693, 1907, 2113, 2339, 2557 };
        static const float erMs[6] = { 7.3f, 11.9f, 17.3f, 23.1f, 31.7f, 41.3f };
        static const float erG[6]  = { 0.70f, 0.60f, 0.50f, 0.42f, 0.33f, 0.26f };
        static const float sgL[8]  = { 1, 1, 1, 1, -1, -1, -1, -1 };
        static const float sgR[8]  = { 1, -1, 1, -1, 1, -1, 1, -1 };

        dirty = true;
        const Room& rm = rooms[std::clamp ((int) std::lround (p[0]), 0, 7)];
        const float rt = std::max (0.05f, p[1] * rm.rt);
        const float sizeT = p[2] * rm.size;
        const double srScale = sr / 44100.0;
        const float dampHz = std::clamp (p[4] * rm.damp, 500.f, (float) (sr * 0.45));
        const float ad = (float) std::exp (-2.0 * kPi * dampHz / sr);
        const float apG = std::clamp (0.75f * p[5] * 0.01f * rm.diff, 0.f, 0.75f);
        const float width = p[8] * 0.01f, mix = p[9] * 0.01f;
        const float erTarget = rm.erScale * p[2], erGTarget = rm.er;

        const bool first = ! revInit;
        if (first) { sizeCur = sizeT; erCur = erTarget; erGCur = erGTarget; revInit = true; }

        for (int j = 0; j < 8; ++j)
        {
            const float lenSec = base[j] * sizeCur / 44100.f;
            const float gT = std::pow (10.f, -3.f * lenSec / rt);
            revG[j] = first ? gT : revG[j] + 0.1f * (gT - revG[j]);
        }

        const float slew = (float) (1.0 - std::exp (-1.0 / (0.3 * sr)));
        const double preS = std::clamp ((double) p[3] * 0.001 * sr, 1.0, (double) (preSize - 4));
        bq[0].highPass (sr, p[6], 0.707);
        bq[1].lowPass (sr, p[7], 0.707);

        for (int i = 0; i < n; ++i)
        {
            sizeCur += slew * (sizeT - sizeCur);
            erCur   += slew * (erTarget - erCur);
            erGCur  += slew * (erGTarget - erGCur);

            const float x = nc > 1 ? 0.5f * (c[0][i] + c[1][i]) : c[0][i];
            pre[(size_t) preW] = x;
            float d = readBuf (pre, preW, preS);

            // Reflexiones tempranas
            float erL = 0.f, erR = 0.f;
            if (erGCur > 0.001f)
                for (int k = 0; k < 6; ++k)
                {
                    const double td = std::min (preS + (double) erMs[k] * 0.001 * sr * erCur, (double) (preSize - 4));
                    const float s = readBuf (pre, preW, td) * erG[k] * erGCur * 0.5f;
                    if ((k & 1) == 0) { erL += s; erR += s * 0.35f; } else { erR += s; erL += s * 0.35f; }
                }

            // Difusion de entrada (4 filtros pasa-todo)
            for (int k = 0; k < 4; ++k)
            {
                const float vd = apb[k][(size_t) apIdx[k]];
                const float v = d + apG * vd;
                apb[k][(size_t) apIdx[k]] = v;
                d = vd - apG * v;
                if (++apIdx[k] >= apLen[k]) apIdx[k] = 0;
            }

            float w[8];
            for (int j = 0; j < 8; ++j)
            {
                const float v = readBuf (fdn[j], fw, (double) base[j] * srScale * (double) sizeCur);
                fdnLp[j] = (1.f - ad) * v + ad * fdnLp[j];
                w[j] = fdnLp[j];
            }
            float outL = 0.f, outR = 0.f;
            for (int j = 0; j < 8; ++j) { outL += sgL[j] * w[j]; outR += sgR[j] * w[j]; }
            outL *= 0.35f; outR *= 0.35f;

            fwht8 (w);
            for (int j = 0; j < 8; ++j)
                fdn[j][(size_t) fw] = d * 0.35f + w[j] * 0.353553f * revG[j];
            if (++fw >= fdnSize) fw = 0;
            if (++preW >= preSize) preW = 0;

            float wl = bq[1].run (0, bq[0].run (0, outL + erL));
            if (nc > 1)
            {
                float wr = bq[1].run (1, bq[0].run (1, outR + erR));
                const float m = 0.5f * (wl + wr), s = 0.5f * (wl - wr) * width;
                wl = m + s; wr = m - s;
                c[1][i] = c[1][i] * (1.f - mix) + wr * mix * 1.5f;
            }
            c[0][i] = c[0][i] * (1.f - mix) + wl * mix * 1.5f;
        }
    }

    // ---------------- Delay estereo con ping-pong, filtros y saturacion en la realimentacion ----------------
    void delayFx (float* const* c, int nc, int n, const float* p)
    {
        dirty = true;
        const double tcs = 1.0 - std::exp (-1.0 / (0.05 * sr));
        const double maxD = (double) dlySize - 4.0 - 0.01 * sr;
        const double tgtL = std::clamp ((double) p[0] * 0.001 * sr, 1.0, maxD);
        const double tgtR = std::clamp ((double) p[1] * 0.001 * sr, 1.0, maxD);
        if (! timeInit) { dtL = tgtL; dtR = tgtR; timeInit = true; }
        const float fb = std::min (p[2] * 0.01f, 0.95f), pp = p[3] * 0.01f, sat = p[6] * 0.01f, mix = p[9] * 0.01f;
        const double depth = (double) p[7] * 0.001 * sr;
        const double dph = 2.0 * kPi * (double) p[8] / sr;
        const float drive = 1.f + 3.f * sat;
        bq[0].highPass (sr, p[4], 0.707);
        bq[1].lowPass (sr, p[5], 0.707);

        auto stage = [&] (int ch, float x)
        {
            x = bq[1].run (ch, bq[0].run (ch, x));
            const float s = clip.run (ch, x * drive, 0.f) / drive;
            x += sat * (s - x);
            return dcBlock (ch, x);
        };

        for (int i = 0; i < n; ++i)
        {
            dtL += tcs * (tgtL - dtL);
            dtR += tcs * (tgtR - dtR);
            const double m = depth * std::sin (lfoPh);
            lfoPh += dph;
            if (lfoPh > 2.0 * kPi) lfoPh -= 2.0 * kPi;

            const float inL = c[0][i], inR = nc > 1 ? c[1][i] : 0.f;
            const float outL = readBuf (dly[0], dlyW, std::max (1.0, dtL + m));
            const float outR = nc > 1 ? readBuf (dly[1], dlyW, std::max (1.0, dtR - m)) : 0.f;

            if (nc > 1)
            {
                const float fL = stage (0, (1.f - pp) * outL + pp * outR);
                const float fR = stage (1, (1.f - pp) * outR + pp * outL);
                const float mono = 0.5f * (inL + inR);
                dly[0][(size_t) dlyW] = (inL * (1.f - pp) + mono * pp) + fb * fL;
                dly[1][(size_t) dlyW] = inR * (1.f - pp) + fb * fR;
                c[1][i] = inR + mix * (outR - inR);
            }
            else
                dly[0][(size_t) dlyW] = inL + fb * stage (0, outL);

            if (++dlyW >= dlySize) dlyW = 0;
            c[0][i] = inL + mix * (outL - inL);
        }
    }

    // ---------------- Reductor de ruido: 6 bandas, aprende el piso de ruido y baja cada banda ----------------
    float reductorRuido (float* const* c, int nc, int n, const float* p)
    {
        static const double fc[8] = { 100, 200, 400, 800, 1600, 3200, 6400, 12800 };
        static const float tilt[8] = { 0.10f, 0.20f, 0.35f, 0.55f, 0.80f, 1.05f, 1.25f, 1.35f };
        const float amount = p[0], sens = p[1], hf = p[2] * 0.01f;
        const float mix = p[7] * 0.01f, out = dbToGain (p[8]);
        const bool listen = p[9] > 0.5f, hpOn = p[3] > 22.f;
        const float rise = 0.5f + 5.f * p[6] * 0.01f;                      // dB por segundo
        const float kOverlap = 0.65f;   // las bandas vecinas se solapan: compensa para que 'Reduccion' sea la bajada real

        float aEb[8];
        for (int b = 0; b < 8; ++b)
        {
            if (b == 7) bq[b].highPass (sr, 9000.0, 0.707); else bq[b].bandPass (sr, fc[b], 1.4);
            aEb[b] = (float) (1.0 - std::exp (-1.0 / (std::clamp (4.2 / fc[b], 0.008, 0.08) * sr)));   // bandas graves: medicion mas lenta, menos fluctuacion
        }
        for (int i = 0; i < n; ++i)
        {
            const float x = nc > 1 ? 0.5f * (c[0][i] + c[1][i]) : c[0][i];
            for (int b = 0; b < 8; ++b)
            {
                const float y = bq[b].run (0, x);
                nrE[b] += aEb[b] * (y * y - nrE[b]);
            }
        }

        const float fall = (float) (1.0 - std::exp (-n / (0.05 * sr)));
        const float closeA = (float) (1.0 - std::exp (-n / (std::max (1.0, (double) p[5]) * 0.001 * sr)));
        const float openA  = (float) (1.0 - std::exp (-n / (std::max (1.0, (double) p[4]) * 0.001 * sr)));
        float maxG = 0.f;
        for (int b = 0; b < 8; ++b)
        {
            const float lvl = 10.f * std::log10 (nrE[b] + 1.0e-12f);
            if (! nrInit)               nrFloor[b] = lvl;
            else if (lvl < nrFloor[b])  nrFloor[b] += fall * (lvl - nrFloor[b]);
            else                        nrFloor[b] = std::min (lvl, nrFloor[b] + rise * (float) n / (float) sr);
            nrFloor[b] = std::max (nrFloor[b], -110.f);

            const float t = std::clamp (1.f - (lvl - nrFloor[b] - sens) / 6.f, 0.f, 1.f);
            const float w = 1.f + (tilt[b] - 1.f) * hf;
            const float target = std::min (36.f, amount * w * kOverlap) * t;
            nrGain[b] += (target > nrGain[b] ? closeA : openA) * (target - nrGain[b]);
            if (b == 7) bq[8 + b].shelf (sr, 9000.0, -nrGain[b], true); else bq[8 + b].peak (sr, fc[b], 0.8, -nrGain[b]);
            maxG = std::max (maxG, nrGain[b]);
        }
        nrInit = true;

        if (hpOn) bq[16].highPass (sr, p[3], 0.707);
        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i)
            {
                const float x = c[ch][i];
                float y = x;
                for (int b = 0; b < 8; ++b) y = bq[8 + b].run (ch, y);
                if (hpOn) y = bq[16].run (ch, y);
                c[ch][i] = listen ? (x - y) * out : x + mix * (y * out - x);
            }
        return maxG;
    }

    // ---------------- Reductor de respiraciones ----------------
    // Detecta sonido suave, sin tono (mas energia en agudos que en graves) y sostenido; lo baja.
    float reductorResp (float* const* c, int nc, int n, const float* p)
    {
        const float amount = p[0], thr = p[1], sens = p[2] * 0.01f, floorDb = p[5];
        const float mix = p[7] * 0.01f, out = dbToGain (p[8]);
        const bool listen = p[9] > 0.5f;
        const float aE = (float) (1.0 - std::exp (-1.0 / (0.015 * sr)));
        bq[0].lowPass (sr, 600.0, 0.707);
        bq[1].highPass (sr, 1500.0, 0.707);
        for (int i = 0; i < n; ++i)
        {
            const float x = nc > 1 ? 0.5f * (c[0][i] + c[1][i]) : c[0][i];
            const float lo = bq[0].run (0, x), hi = bq[1].run (0, x);
            nrE[0] += aE * (x * x - nrE[0]);
            nrE[1] += aE * (lo * lo - nrE[1]);
            nrE[2] += aE * (hi * hi - nrE[2]);
        }
        const float level = 10.f * std::log10 (nrE[0] + 1.0e-12f);
        const float ratio = 10.f * std::log10 ((nrE[2] + 1.0e-12f) / (nrE[1] + 1.0e-12f));
        const float ratioThr = 8.f - 12.f * sens;
        const bool speech = level >= thr;
        const bool cand = ! speech && level > floorDb && ratio > ratioThr;
        brScore += (float) (1.0 - std::exp (-n / (0.04 * sr))) * ((cand ? 1.f : 0.f) - brScore);
        if (speech)                  { brScore = 0.f; brHold = 0.f; }
        else if (brScore > 0.5f)     brHold = p[6] * 0.001f * (float) sr;
        else                         brHold = std::max (0.f, brHold - (float) n);

        const bool active = ! speech && (brScore > 0.5f || brHold > 0.f);
        const float target = active ? amount : 0.f;
        const float tauMs = target > brGain ? p[3] : (speech ? 5.f : p[4]);
        brGain += (float) (1.0 - std::exp (-n / (std::max (1.0, (double) tauMs) * 0.001 * sr))) * (target - brGain);

        const float g0 = brLin, g1 = dbToGain (-brGain);
        brLin = g1;
        for (int i = 0; i < n; ++i)
        {
            const float g = g0 + (g1 - g0) * (float) (i + 1) / (float) n;
            for (int ch = 0; ch < nc; ++ch)
            {
                const float x = c[ch][i];
                c[ch][i] = listen ? x * (1.f - g) * out : x + mix * (x * g * out - x);
            }
        }
        return brGain;
    }

    // ---------------- EQ dinamico: una banda que sube o baja segun el nivel de esa misma banda ----------------
    float eqDinamico (float* const* c, int nc, int n, const float* p)
    {
        const float freq = p[0], q = p[1], thr = p[2], range = p[3], out = dbToGain (p[8]);
        const bool listen = p[9] > 0.5f;
        const float att = coef (p[4] * 0.001), rel = coef (p[5] * 0.001);
        bq[0].bandPass (sr, freq, q);
        bq[2].shelf (sr, 100.0, p[6], false);
        bq[3].shelf (sr, 10000.0, p[7], true);

        float band[2][32];
        for (int i = 0; i < n; ++i)
        {
            float peak = 0.f;
            for (int ch = 0; ch < nc; ++ch)
            {
                band[ch][i] = bq[0].run (ch, c[ch][i]);
                peak = std::max (peak, std::abs (band[ch][i]));
            }
            dqEnv = peak + (peak > dqEnv ? att : rel) * (dqEnv - peak);
        }
        const float x = gainToDb (dqEnv) - thr;
        const float amt = x <= -3.f ? 0.f : x >= 3.f ? 1.f : (x + 3.f) * (x + 3.f) / 12.f;
        const float target = range * amt;
        dqGain += (float) (1.0 - std::exp (-n / (0.005 * sr))) * (target - dqGain);
        bq[1].peak (sr, freq, q, dqGain);

        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i)
            {
                if (listen) { c[ch][i] = band[ch][i] * out; continue; }
                c[ch][i] = bq[3].run (ch, bq[2].run (ch, bq[1].run (ch, c[ch][i]))) * out;
            }
        return std::max (0.f, -dqGain);
    }

    // ---------------- Compresor paralelo: la senal comprimida se suma a la original ----------------
    float compParalelo (float* const* c, int nc, int n, const float* p)
    {
        const float thr = p[0], slope = 1.f - 1.f / p[1], knee = p[4], makeup = dbToGain (p[5]);
        const float mix = p[7] * 0.01f, out = dbToGain (p[8]), heat = p[9] * 0.01f;
        const float att = coef (p[2] * 0.001), rel = coef (p[3] * 0.001), det = coef (0.003);
        const float heatDrive = 1.f + 2.f * heat;
        bq[0].highPass (sr, p[6], 0.707);
        float maxGr = 0.f;
        for (int i = 0; i < n; ++i)
        {
            float power = 0.f;
            for (int ch = 0; ch < nc; ++ch) { const float s = bq[0].run (ch, c[ch][i]); power = std::max (power, s * s); }
            env2 = power + det * (env2 - power);
            const float over = gainToDb (std::sqrt (env2 * 2.f)) - thr;
            const float h = std::max (0.1f, knee) * 0.5f;
            const float target = over <= -h ? 0.f : over >= h ? over * slope : (over + h) * (over + h) / (4.f * h) * slope;
            env = target + (target > env ? att : rel) * (env - target);
            maxGr = std::max (maxGr, env);
            const float g = dbToGain (-env) * makeup;
            for (int ch = 0; ch < nc; ++ch)
            {
                const float dry = c[ch][i];
                float wet = dry * g;
                if (heat > 0.f)
                {
                    const float s = clip.run (ch, wet * heatDrive, 0.f) / heatDrive;
                    wet += heat * (s - wet);
                }
                c[ch][i] = (dry + mix * wet) * out;
            }
        }
        return maxGr;
    }

    // ---------------- Doubler de voz: hasta 4 copias con retardo y desafinacion lenta ----------------
    void doubler (float* const* c, int nc, int n, const float* p)
    {
        static const double rate1[4] = { 0.31, 0.47, 0.67, 0.83 };
        static const double rate2[4] = { 0.113, 0.157, 0.211, 0.263 };
        static const float pos[4] = { -0.8f, 0.8f, -0.4f, 0.4f };
        dirty = true;
        const float width = p[4] * 0.01f, var = p[3] * 0.01f, level = dbToGain (p[7]), out = dbToGain (p[8]);
        float wgt[4], gl[4], gr[4];
        double dep[4], baseS[4];
        float wsum = 0.f;
        for (int v = 0; v < 4; ++v)
        {
            wgt[v] = std::clamp (p[0] - (float) v, 0.f, 1.f);
            wsum += wgt[v];
            baseS[v] = (double) p[1] * 0.001 * sr * (1.0 + 0.35 * v);
            const double depth = ((double) p[2] * 0.693147 / 1200.0) / (2.0 * kPi * rate1[v]) * sr;
            dep[v] = std::min (depth, 0.8 * baseS[v]);
            const float ang = (pos[v] * width + 1.f) * (float) kPi * 0.25f;
            gl[v] = std::cos (ang) * wgt[v];
            gr[v] = std::sin (ang) * wgt[v];
        }
        const float norm = level / std::sqrt (std::max (1.f, wsum));
        bq[0].lowPass (sr, p[5], 0.707);
        bq[1].highPass (sr, p[6], 0.707);

        for (int i = 0; i < n; ++i)
        {
            dbl[(size_t) dblW] = nc > 1 ? 0.5f * (c[0][i] + c[1][i]) : c[0][i];
            float wl = 0.f, wr = 0.f;
            for (int v = 0; v < 4; ++v)
            {
                const double mod = dep[v] * (std::sin (dPh[v]) + (double) var * std::sin (dPh2[v])) / (1.0 + (double) var);
                dPh[v]  += 2.0 * kPi * rate1[v] / sr;  if (dPh[v]  > 2.0 * kPi) dPh[v]  -= 2.0 * kPi;
                dPh2[v] += 2.0 * kPi * rate2[v] / sr;  if (dPh2[v] > 2.0 * kPi) dPh2[v] -= 2.0 * kPi;
                if (wgt[v] > 0.f)
                {
                    const float s = readBuf (dbl, dblW, std::max (2.0, baseS[v] + mod));
                    wl += s * gl[v]; wr += s * gr[v];
                }
            }
            if (++dblW >= dblSize) dblW = 0;
            wl = bq[0].run (0, bq[1].run (0, wl));
            if (nc > 1)
            {
                wr = bq[0].run (1, bq[1].run (1, wr));
                c[0][i] = (c[0][i] + wl * norm) * out;
                c[1][i] = (c[1][i] + wr * norm) * out;
            }
            else
                c[0][i] = (c[0][i] + (wl + wr) * 0.7071f * norm) * out;
        }
    }

    // ---------------- Ensanchador estereo (mid/side, graves en mono, decorrelacion y Haas) ----------------
    void ensanchador (float* const* c, int nc, int n, const float* p)
    {
        if (nc < 2) return;
        dirty = true;
        const float width = p[0] * 0.01f, deco = p[3] * 0.01f, mg = dbToGain (p[5]), out = dbToGain (p[6]), mix = p[7] * 0.01f;
        bq[0].highPass (sr, p[1], 0.707);
        bq[1].highPass (sr, p[1], 0.707);
        bq[2].allPass (sr, 250.0, 0.7);
        bq[3].allPass (sr, 900.0, 0.7);
        bq[4].allPass (sr, 3200.0, 0.7);
        bq[5].shelf (sr, 7000.0, p[4], true);
        const double hs = std::clamp ((double) p[2] * 0.001 * sr, 0.0, (double) haasSize - 4.0);
        for (int i = 0; i < n; ++i)
        {
            const float dl = c[0][i], dr = c[1][i];
            const float m = 0.5f * (dl + dr), s = 0.5f * (dl - dr);
            const float sw = bq[0].run (0, s) * width;
            float dm = bq[1].run (0, m);
            dm = bq[4].run (0, bq[3].run (0, bq[2].run (0, dm)));
            const float sd = bq[5].run (0, sw + deco * 0.6f * dm);
            const float mo = m * mg;
            const float l2 = mo + sd;
            haas[(size_t) haasW] = mo - sd;
            const float r2 = readBuf (haas, haasW, hs);
            if (++haasW >= haasSize) haasW = 0;
            c[0][i] = dl + mix * (l2 * out - dl);
            c[1][i] = dr + mix * (r2 * out - dr);
        }
    }

    // ---------------- Filtro paso alto + paso bajo, de 12 a 48 dB por octava, con resonancia ----------------
    void filtro (float* const* c, int nc, int n, const float* p)
    {
        static const float qs[4][4] = { { 0.7071f, 0, 0, 0 }, { 0.5412f, 1.3066f, 0, 0 },
                                        { 0.5176f, 0.7071f, 1.9319f, 0 }, { 0.5098f, 0.6013f, 0.8999f, 2.5629f } };
        const bool hpOn = p[0] > 21.f, lpOn = p[3] < 19500.f;
        const int hpN = std::clamp ((int) std::lround (p[1]), 1, 4), lpN = std::clamp ((int) std::lround (p[4]), 1, 4);
        const float out = dbToGain (p[6]), mix = p[7] * 0.01f;
        for (int k = 0; k < 4; ++k)
        {
            if (hpOn && k < hpN)
            {
                float q = qs[hpN - 1][k];
                if (k == hpN - 1) q = std::min (12.f, q * (1.f + p[2] * 0.05f));
                bq[k].highPass (sr, p[0], q);
            }
            else bq[k].set (1, 0, 0, 1, 0, 0);

            if (lpOn && k < lpN)
            {
                float q = qs[lpN - 1][k];
                if (k == lpN - 1) q = std::min (12.f, q * (1.f + p[5] * 0.05f));
                bq[4 + k].lowPass (sr, p[3], q);
            }
            else bq[4 + k].set (1, 0, 0, 1, 0, 0);
        }
        for (int ch = 0; ch < nc; ++ch)
            for (int i = 0; i < n; ++i)
            {
                const float x = c[ch][i];
                float y = x;
                for (int k = 0; k < 8; ++k) y = bq[k].run (ch, y);
                c[ch][i] = x + mix * (y * out - x);
            }
    }
};

} // namespace r44
