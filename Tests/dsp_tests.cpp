#include "../Source/OptoCore.h"
#include <cstdio>
#include <vector>
using namespace pz;
static int fails = 0;
static void check(bool ok, const char* name, double v) { std::printf("%s %s (%.4f)\n", ok ? "OK   " : "FALLO", name, v); fails += !ok; }
static const double pi = 3.14159265358979323846;
static std::vector<float> tone(Opto& o, const Params& p, double fs, double sec, double amp) {
    std::vector<float> x((size_t) (fs * sec));
    for (size_t i = 0; i < x.size(); ++i) x[i] = (float) (amp * std::sin(2 * pi * 1000 * i / fs));
    for (size_t i = 0; i < x.size(); i += 64) o.process(x.data() + i, nullptr, (int) std::min<size_t>(64, x.size() - i), p);
    return x;
}
static double harmonic(const std::vector<float>& x, int h, double fs) {
    double re = 0, im = 0; const size_t n = (size_t) fs / 2;
    for (size_t i = 0; i < n; ++i) { const double a = 2 * pi * 1000 * h * i / fs, v = x[x.size() - n + i]; re += v * std::cos(a); im += v * std::sin(a); }
    return 2 * std::sqrt(re * re + im * im) / n;
}
static double gr(Params p, double fs, double sec = 2, double amp = 0.5) { Opto o; o.prepare(fs); tone(o, p, fs, sec, amp); return o.reductionDb(); }
int main() {
    Params p; p.peak = 50;
    const double ref = gr(p, 48000);
    check(ref > 4 && ref < 16, "compresion a Peak 50", ref);
    for (double fs : { 44100., 88200., 96000., 176400., 192000. }) check(std::abs(gr(p, fs) - ref) < 0.2, "misma reduccion a otra frecuencia", gr(p, fs));
    Params q = p; q.limit = true; check(gr(q, 48000) > ref + 1, "Limit comprime mas", gr(q, 48000));
    q = p; q.peak = 0; check(gr(q, 48000) < 0.01, "Peak 0 no comprime", gr(q, 48000));
    auto after = [&](double burst) { Opto o; o.prepare(48000); tone(o, p, 48000, burst, 0.5); const double a = o.reductionDb(); tone(o, p, 48000, 0.5, 0); return o.reductionDb() / a; };
    const double s = after(0.05), l = after(8);
    check(l > s + 0.1, "recuperacion depende del programa", l - s);
    Params d; d.peak = 0; d.gain = 0; d.warmth = 0;
    for (double drive : { 0., 80. }) {
        d.drive = drive; Opto o; o.prepare(48000); auto x = tone(o, d, 48000, 1, 0.3);
        const double h1 = harmonic(x, 1, 48000), h2 = harmonic(x, 2, 48000) / h1, h3 = harmonic(x, 3, 48000) / h1;
        if (drive == 0) check(h2 < 1e-4 && h3 < 1e-4, "Drive 0 limpio", h2 + h3);
        else { check(h2 > 0.01, "armonico par", h2); check(h3 > 0.002, "armonico impar", h3); }
    }
    Params m; m.mix = 0; m.peak = 90; Opto o; o.prepare(48000); auto x = tone(o, m, 48000, 1, 0.5);
    check(std::abs(harmonic(x, 1, 48000) - 0.5) < 1e-4, "Mix 0 = senal original", harmonic(x, 1, 48000));
    Params h; h.peak = 100; h.gain = 100; h.drive = 100; h.warmth = 100; h.noise = true;
    Opto z; z.prepare(192000); float peak = 0; for (float v : tone(z, h, 192000, 5, 1.0)) peak = std::max(peak, std::abs(v));
    check(std::isfinite(peak) && peak < 40, "estable en extremos", peak);
    std::printf("%d fallos\n", fails); return fails != 0;
}
