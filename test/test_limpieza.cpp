#include "../Source/Dsp.h"
#include <cstdio>
#include <vector>
using namespace r44;

static double goertzel (const std::vector<float>& x, size_t from, double f, double sr)
{
    double re = 0, im = 0; size_t n = x.size() - from;
    for (size_t i = 0; i < n; ++i) { double w = 2*kPi*f*(double)i/sr; double v = x[from+i]*(0.5-0.5*std::cos(2*kPi*(double)i/(double)n)); re += v*std::cos(w); im -= v*std::sin(w); }
    return 2.0*std::sqrt(re*re+im*im)/(double)n*2.0; // hann comp
}

int main()
{
    const double sr = 48000;
    printf("%-15s %10s %10s %10s %10s\n","modulo","ruido(dBFS)","DC","THD%","N.armonicos");
    for (int type = 1; type < NumTypes; ++type)
    {
        float k[kNumKnobs];
        for (int i = 0; i < kNumKnobs; ++i) k[i] = toNorm(info(type).knobs[i], info(type).knobs[i].def);
        // 1) silencio digital 3 s
        Module m; m.prepare(sr);
        std::vector<float> l(144000, 0.f), r(144000, 0.f);
        for (int b = 0; b < 144000; b += 512) { int n = std::min(512, 144000-b); m.process(type, l.data()+b, r.data()+b, n, k); }
        double e = 0, dc = 0; size_t from = 48000;
        for (size_t i = from; i < l.size(); ++i) { e += l[i]*l[i] + r[i]*r[i]; dc += l[i]; }
        double rms = std::sqrt(e/(2.0*(double)(l.size()-from))); dc /= (double)(l.size()-from);
        // 2) tono 1 kHz -18 dBFS: THD
        Module m2; m2.prepare(sr);
        std::vector<float> t(96000), t2(96000);
        for (size_t i = 0; i < t.size(); ++i) t[i] = t2[i] = 0.125f*(float)std::sin(2*kPi*1000.0*(double)i/sr);
        for (int b = 0; b < 96000; b += 512) { int n = std::min(512, 96000-b); m2.process(type, t.data()+b, t2.data()+b, n, k); }
        double f1 = goertzel(t, 48000, 1000, sr), h = 0;
        for (int hh = 2; hh <= 9; ++hh) { double a = goertzel(t, 48000, 1000.0*hh, sr); h += a*a; }
        printf("%-15s %10.1f %10.2e %10.4f\n", info(type).name, 20*std::log10(rms+1e-12), dc, 100.0*std::sqrt(h)/f1);
    }
}
