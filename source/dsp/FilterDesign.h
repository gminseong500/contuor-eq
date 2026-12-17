// Contour EQ - filter design
//
// Analog-matched second-order sections.
//  * Bell / shelves: matched-z transform of the analog prototype (poles AND zeros mapped with
//    z = exp(sT)), then the overall gain is locked at DC. This avoids the "cramping" of the
//    bilinear transform near Nyquist, so the curve keeps its analog shape up high.
//  * High-pass: matched poles + double zero at DC, magnitude matched at the cutoff (Vicanek, 2016).
//  * Low-pass : matched poles, numerator fitted at DC and at the cutoff (Vicanek, 2016).
//  * Cut slopes 12/24/36/48 dB/oct are Butterworth cascades; the user Q is spread over the sections.
//
// Header-only and JUCE-free so it can be unit tested offline.
#pragma once

#include <array>
#include <cmath>
#include <complex>
#include <algorithm>

namespace ceq::dsp {

constexpr double kPi = 3.14159265358979323846;

struct Biquad {
    double b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0;

    // |H(e^jw)|^2
    double magSq(double w) const {
        const std::complex<double> z1 = std::polar(1.0, -w), z2 = z1 * z1;
        const auto num = b0 + b1 * z1 + b2 * z2;
        const auto den = 1.0 + a1 * z1 + a2 * z2;
        return std::norm(num) / std::max(1e-300, std::norm(den));
    }
};

// Transposed direct form II, double precision state.
struct BiquadState {
    double s1 = 0, s2 = 0;
    inline double process(double x, const Biquad& c) noexcept {
        const double y = c.b0 * x + s1;
        s1 = c.b1 * x - c.a1 * y + s2;
        s2 = c.b2 * x - c.a2 * y;
        return y;
    }
    void reset() noexcept { s1 = s2 = 0; }
};

enum FilterType { kLowCut = 0, kLowShelf, kBell, kHighShelf, kHighCut };
constexpr int kMaxSections = 4;

struct SectionSet {
    std::array<Biquad, kMaxSections> s{};
    int n = 0;

    double magSq(double w) const {
        double m = 1.0;
        for (int i = 0; i < n; ++i) m *= s[(size_t) i].magSq(w);
        return m;
    }
    double dB(double w) const { return 10.0 * std::log10(std::max(1e-30, magSq(w))); }
};

namespace detail {
// Denominator 1 + a1 z^-1 + a2 z^-2 whose roots are exp(s_k T) for the analog pair
// s^2 + s*wp/Qp + wp^2  (wp already in digital rad/sample).
inline void matchedPair(double wp, double qp, double& a1, double& a2) {
    const double zeta = 1.0 / (2.0 * std::max(qp, 1e-4));
    const double e = std::exp(-zeta * wp);
    if (zeta <= 1.0) a1 = -2.0 * e * std::cos(std::sqrt(1.0 - zeta * zeta) * wp);
    else             a1 = -2.0 * e * std::cosh(std::sqrt(zeta * zeta - 1.0) * wp);
    a2 = e * e;
}

inline void phis(double w, double& p0, double& p1, double& p2) {
    p1 = std::sin(w * 0.5); p1 *= p1;
    p0 = 1.0 - p1;
    p2 = 4.0 * p0 * p1;
}

// Matched-z: zeros at (wz, qz), poles at (wp, qp) (both relative to w0), gain set at DC.
inline Biquad mzt(double w0, double wz, double qz, double wp, double qp, double dcGain) {
    double c1, c2, a1, a2;
    matchedPair(wz * w0, qz, c1, c2);
    matchedPair(wp * w0, qp, a1, a2);
    const double numDC = 1.0 + c1 + c2, denDC = 1.0 + a1 + a2;
    const double k = dcGain * denDC / numDC;
    return {k, k * c1, k * c2, a1, a2};
}

inline Biquad matchedHighPass(double w0, double q) {
    double a1, a2, p0, p1, p2;
    matchedPair(w0, q, a1, a2);
    phis(w0, p0, p1, p2);
    const double A0 = (1 + a1 + a2) * (1 + a1 + a2), A1 = (1 - a1 + a2) * (1 - a1 + a2), A2 = -4 * a2;
    const double b0 = q * std::sqrt(std::max(0.0, A0 * p0 + A1 * p1 + A2 * p2)) / (4.0 * p1);
    return {b0, -2 * b0, b0, a1, a2};
}

inline Biquad matchedLowPass(double w0, double q) {
    double a1, a2, p0, p1, p2;
    matchedPair(w0, q, a1, a2);
    phis(w0, p0, p1, p2);
    const double A0 = (1 + a1 + a2) * (1 + a1 + a2), A1 = (1 - a1 + a2) * (1 - a1 + a2), A2 = -4 * a2;
    const double R1 = (A0 * p0 + A1 * p1 + A2 * p2) * q * q;
    const double B0 = A0, B1 = std::max(0.0, (R1 - B0 * p0) / p1);
    const double b0 = 0.5 * (std::sqrt(B0) + std::sqrt(B1));
    const double b1 = std::sqrt(B0) - b0;
    return {b0, b1, 0.0, a1, a2};
}

// RBJ band-pass (0 dB peak) - used only for band solo monitoring.
inline Biquad rbjBandPass(double w0, double q) {
    const double alpha = std::sin(w0) / (2 * q), a0 = 1 + alpha;
    return {alpha / a0, 0, -alpha / a0, -2 * std::cos(w0) / a0, (1 - alpha) / a0};
}
} // namespace detail

inline double clampFreq(double f, double fs) { return std::clamp(f, 10.0, 0.47 * fs); }

// Butterworth section Q for an N=2m cascade, scaled by the user's Q.
inline double cascadeQ(int k, int m, double userQ) {
    const double bw = 1.0 / (2.0 * std::cos((2.0 * k + 1.0) * kPi / (4.0 * m)));
    return bw * std::pow(userQ / 0.70710678118, 1.0 / m);
}

// type: FilterType, slopeIdx: 0..3 => 12/24/36/48 dB/oct (cuts only)
inline SectionSet designBand(int type, double f, double gainDb, double q, int slopeIdx, double fs) {
    SectionSet out;
    const double w0 = 2.0 * kPi * clampFreq(f, fs) / fs;
    q = std::clamp(q, 0.05, 30.0);
    const double A = std::pow(10.0, gainDb / 40.0), sA = std::sqrt(A);

    switch (type) {
        case kBell:
            out.s[0] = detail::mzt(w0, 1.0, q / A, 1.0, q * A, 1.0);
            out.n = 1;
            break;
        case kLowShelf:
            out.s[0] = detail::mzt(w0, sA, q, 1.0 / sA, q, A * A);
            out.n = 1;
            break;
        case kHighShelf:
            out.s[0] = detail::mzt(w0, 1.0 / sA, q, sA, q, 1.0);
            out.n = 1;
            break;
        case kLowCut:
        case kHighCut: {
            const int m = std::clamp(slopeIdx, 0, 3) + 1;
            for (int k = 0; k < m; ++k) {
                const double qk = cascadeQ(k, m, q);
                out.s[(size_t) k] = type == kLowCut ? detail::matchedHighPass(w0, qk) : detail::matchedLowPass(w0, qk);
            }
            out.n = m;
            break;
        }
        default:
            out.n = 0;
            break;
    }
    return out;
}

// Solo/audition filter: band-pass for bells, low/high-pass for the shelving & cut types.
inline Biquad designSolo(int type, double f, double q, double fs) {
    const double w0 = 2.0 * kPi * clampFreq(f, fs) / fs;
    switch (type) {
        case kLowCut:
        case kLowShelf:  return detail::matchedLowPass(w0, 0.70710678118);
        case kHighCut:
        case kHighShelf: return detail::matchedHighPass(w0, 0.70710678118);
        default:         return detail::rbjBandPass(w0, std::clamp(q, 0.2, 30.0));
    }
}

} // namespace ceq::dsp
