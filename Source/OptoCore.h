// DSP puro: celda óptica de dos tiempos + válvula asimétrica + transformador.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace pz {
struct Params {
    double peak = 40, gain = 20, mix = 100, drive = 20, warmth = 25, output = 0; // gain 0..100 = 0..+30 dB
    bool limit = false, link = true, rms = true, noise = false, bypass = false;
};

class Opto {
public:
    void prepare(double sampleRate) {
        fs = sampleRate;
        for (auto& c : ch) c = {};
        primed = false;
    }
    double reductionDb() const { return std::max(ch[0].gr, ch[1].gr); }

    void process(float* l, float* r, int n, const Params& p) {
        if (!primed) { s = p; byp = p.bypass ? 1 : 0; primed = true; }
        const double sm = coef(0.02), atk = coef(0.010), rel = coef(0.060), slowAtk = coef(0.25),
                     memUp = coef(1.5), memDown = coef(6.0), rmsC = coef(0.008),
                     hp = coef(1 / (2 * pi * 90)), lf = coef(1 / (2 * pi * 150)),
                     dc = coef(1 / (2 * pi * 5)), hf = coef(1 / (2 * pi * 14000));
        for (int i = 0; i < n; ++i) {
            auto to = [sm](double& a, double b) { a += sm * (b - a); };
            to(s.peak, p.peak); to(s.gain, p.gain); to(s.mix, p.mix); to(s.drive, p.drive);
            to(s.warmth, p.warmth); to(s.output, p.output); to(byp, p.bypass ? 1.0 : 0.0);

            const double in[2] = { l[i], r ? r[i] : l[i] };
            double level[2];
            for (int c = 0; c < 2; ++c) {
                Channel& x = ch[c];
                x.hp += hp * (in[c] - x.hp);
                const double side = in[c] - x.hp;               // detector sin graves excesivos
                x.ms += rmsC * (side * side - x.ms);
                level[c] = p.rms ? std::sqrt(2 * x.ms) : std::abs(side);
            }
            if (p.link) level[0] = level[1] = std::max(level[0], level[1]);

            const double thr = -0.45 * s.peak, knee = 14, slope = p.limit ? 1 - 1 / 12.0 : 1 - 1 / 3.0;
            for (int c = 0; c < 2; ++c) {
                Channel& x = ch[c];
                const double over = 20 * std::log10(level[c] + 1e-9) - thr;
                double t = over >= knee / 2 ? over : over <= -knee / 2 ? 0 : (over + knee / 2) * (over + knee / 2) / (2 * knee);
                t *= slope * std::min(1.0, s.peak / 10);
                // memoria de la celda: cuanto más tiempo comprime, más lenta la recuperación
                const double lit = std::min(1.0, x.gr / 6);
                x.mem += (lit > x.mem ? memUp : memDown) * (lit - x.mem);
                x.fast += (t > x.fast ? atk : rel) * (t - x.fast);
                x.slow += (t > x.slow ? slowAtk : coef(0.5 + 4.0 * x.mem)) * (t - x.slow);
                x.gr = 0.5 * (x.fast + x.slow);
            }

            const double makeup = db(0.3 * s.gain), out = db(s.output), mix = s.mix / 100;
            const double amount = std::min(1.0, s.drive / 10), k = 0.2 + 0.025 * s.drive, b = 0.25;
            const double w = s.warmth / 100, t0 = std::tanh(k * b), norm = k * (1 - t0 * t0);
            double res[2];
            for (int c = 0; c < 2; ++c) {
                Channel& x = ch[c];
                double y = in[c] * db(-x.gr) * makeup;
                y += amount * ((std::tanh(k * (y + b)) - t0) / norm - y);   // válvula: armónicos pares e impares
                x.lf += lf * (y - x.lf);
                y += w * (std::tanh(1.8 * x.lf) / 1.8 - x.lf);              // núcleo del transformador
                x.hf += hf * (y - x.hf);
                y += 0.35 * w * (x.hf - y);
                x.dc += dc * (y - x.dc);
                if (amount > 0 || w > 0) y -= x.dc;
                if (p.noise) { seed = seed * 1664525u + 1013904223u; y += ((seed >> 8) / 8388608.0 - 1.0) * 3e-5; }
                const double wet = (in[c] + mix * (y - in[c])) * out;
                res[c] = wet + byp * (in[c] - wet);
            }
            l[i] = (float) res[0]; if (r) r[i] = (float) res[1];
        }
    }
private:
    static constexpr double pi = 3.14159265358979323846;
    struct Channel { double hp = 0, ms = 0, fast = 0, slow = 0, mem = 0, gr = 0, lf = 0, hf = 0, dc = 0; };
    static double db(double v) { return std::pow(10.0, v / 20); }
    double coef(double seconds) const { return 1 - std::exp(-1 / (seconds * fs)); }
    Channel ch[2];
    Params s;
    double fs = 48000, byp = 0;
    std::uint32_t seed = 1;
    bool primed = false;
};
}
