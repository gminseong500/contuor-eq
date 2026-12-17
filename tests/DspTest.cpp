// Offline check of the filter design against the analog prototypes, plus an impulse
// stability test. Build: cmake -DCONTOUR_BUILD_TESTS=ON ..  &&  ./ContourDspTest
#include "dsp/FilterDesign.h"
#include <cstdio>
#include <complex>
#include <vector>

using namespace ceq::dsp;
using cd = std::complex<double>;

static double analogDb(int type, double fOverFc, double g, double q, int slope) {
    const cd s(0, fOverFc);
    const double A = std::pow(10.0, g / 40.0), sA = std::sqrt(A);
    cd h;
    switch (type) {
        case kBell: h = (s * s + s * (A / q) + 1.0) / (s * s + s / (A * q) + 1.0); break;
        case kLowShelf: h = A * (s * s + s * (sA / q) + A) / (A * s * s + s * (sA / q) + 1.0); break;
        case kHighShelf: h = A * (A * s * s + s * (sA / q) + 1.0) / (s * s + s * (sA / q) + A); break;
        default: {
            const int m = slope + 1;
            h = 1.0;
            for (int k = 0; k < m; ++k) {
                const double qk = cascadeQ(k, m, q);
                const cd d = s * s + s / qk + 1.0;
                h *= (type == kLowCut ? s * s : cd(1.0)) / d;
            }
        }
    }
    return 20.0 * std::log10(std::abs(h) + 1e-30);
}

int main() {
    const char* names[] = {"LowCut", "LowShelf", "Bell", "HighShelf", "HighCut"};
    int failures = 0;
    for (double fs : {44100.0, 48000.0, 96000.0}) {
        for (int type = 0; type < 5; ++type) {
            double worstMid = 0, worstHigh = 0;
            for (double fc : {30.0, 100.0, 1000.0, 3000.0, 8000.0, 12000.0}) {
                for (double g : {-15.0, -6.0, 6.0, 15.0}) {
                    for (double q : {0.5, 0.71, 1.0, 2.0, 5.0}) {
                        for (int slope = 0; slope < 4; ++slope) {
                            if ((type == kLowCut || type == kHighCut) == false && slope > 0) continue;
                            const auto set = designBand(type, fc, g, q, slope, fs);
                            for (int i = 0; i <= 300; ++i) {
                                const double f = 20.0 * std::pow(1000.0, i / 300.0);
                                if (f > 0.45 * fs) break;
                                const double an = analogDb(type, f / fc, g, q, slope);
                                if (an < -40) continue;
                                const double e = std::abs(set.dB(2 * kPi * f / fs) - an);
                                if (f <= 5000) worstMid = std::max(worstMid, e);
                                else if (f <= 16000) worstHigh = std::max(worstHigh, e);
                            }
                            // stability: impulse response must decay
                            std::vector<BiquadState> st((size_t) set.n);
                            double tail = 0;
                            for (int n = 0; n < 200000; ++n) {
                                double x = n == 0 ? 1.0 : 0.0;
                                for (int k = 0; k < set.n; ++k) x = st[(size_t) k].process(x, set.s[(size_t) k]);
                                if (n > 190000) tail = std::max(tail, std::abs(x));
                            }
                            if (!(tail < 1e-6)) { ++failures; std::printf("UNSTABLE %s fc=%g g=%g q=%g\n", names[type], fc, g, q); }
                        }
                    }
                }
            }
            std::printf("fs=%6.0f %-9s  max err <=5k: %5.2f dB   5k-16k: %5.2f dB\n", fs, names[type], worstMid, worstHigh);
            if (worstMid > 1.0) ++failures;
        }
    }
    std::printf(failures ? "FAILURES: %d\n" : "ALL OK\n", failures);
    return failures ? 1 : 0;
}
