#pragma once

#include <cmath>
#include <stdexcept>
#include <string>

namespace bs {

// ─── Option type ────────────────────────────────────────────────────────────
enum class OptionType { Call, Put };

// ─── Input parameters ───────────────────────────────────────────────────────
struct Params {
    double S;   // Spot price
    double K;   // Strike price
    double r;   // Risk-free rate (annualised, e.g. 0.05 = 5%)
    double q;   // Continuous dividend yield (0 if none)
    double sigma; // Volatility (annualised, e.g. 0.20 = 20%)
    double T;   // Time to expiry in years

    void validate() const {
        if (S  <= 0) throw std::invalid_argument("Spot price S must be > 0");
        if (K  <= 0) throw std::invalid_argument("Strike K must be > 0");
        if (sigma <= 0) throw std::invalid_argument("Volatility sigma must be > 0");
        if (T  <= 0) throw std::invalid_argument("Time to expiry T must be > 0");
    }
};

// ─── Output: price + full Greek set ─────────────────────────────────────────
struct Result {
    double price;
    double delta;
    double gamma;
    double theta;   // per calendar day
    double vega;    // per 1-point move in vol (i.e. per 100%)
    double rho;     // per 1-point move in rate
    double d1, d2;  // intermediate values, useful for debugging
};

// ─── Normal distribution helpers ────────────────────────────────────────────
namespace detail {

/// Standard normal CDF  Φ(x)
inline double N(double x) {
    return 0.5 * std::erfc(-x * M_SQRT1_2);
}

/// Standard normal PDF  φ(x)
inline double n(double x) {
    return std::exp(-0.5 * x * x) / std::sqrt(2.0 * M_PI);
}

} // namespace detail

// ─── Core pricing function ───────────────────────────────────────────────────
inline Result price(OptionType type, const Params& p) {
    p.validate();

    const double sqrtT = std::sqrt(p.T);
    const double d1 = (std::log(p.S / p.K) + (p.r - p.q + 0.5 * p.sigma * p.sigma) * p.T)
                      / (p.sigma * sqrtT);
    const double d2 = d1 - p.sigma * sqrtT;

    const double phi_d1  = detail::n(d1);
    const double disc    = std::exp(-p.r * p.T);
    const double fwdDisc = std::exp(-p.q * p.T);

    Result res{};
    res.d1 = d1;
    res.d2 = d2;

    if (type == OptionType::Call) {
        res.price = p.S * fwdDisc * detail::N(d1) - p.K * disc * detail::N(d2);
        res.delta = fwdDisc * detail::N(d1);
        res.rho   = p.K * p.T * disc * detail::N(d2) / 100.0;
    } else {
        res.price = p.K * disc * detail::N(-d2) - p.S * fwdDisc * detail::N(-d1);
        res.delta = -fwdDisc * detail::N(-d1);
        res.rho   = -p.K * p.T * disc * detail::N(-d2) / 100.0;
    }

    // Greeks shared between calls and puts
    res.gamma = fwdDisc * phi_d1 / (p.S * p.sigma * sqrtT);
    res.vega  = p.S * fwdDisc * phi_d1 * sqrtT / 100.0;

    // Theta: split into components for clarity
    double theta_common = -(p.S * fwdDisc * phi_d1 * p.sigma) / (2.0 * sqrtT);
    if (type == OptionType::Call) {
        res.theta = (theta_common - p.r * p.K * disc * detail::N(d2)
                     + p.q * p.S * fwdDisc * detail::N(d1)) / 365.0;
    } else {
        res.theta = (theta_common + p.r * p.K * disc * detail::N(-d2)
                     - p.q * p.S * fwdDisc * detail::N(-d1)) / 365.0;
    }

    return res;
}

// ─── Implied volatility (Brent's method) ────────────────────────────────────
/// Finds σ such that price(type, p_with_sigma) == market_price.
/// p.sigma is used as the initial bracket hint (ignored internally).
/// Returns the implied vol, or throws if it cannot converge.
inline double implied_vol(OptionType type, Params p, double market_price,
                          double tol = 1e-8, int max_iter = 200) {
    if (market_price <= 0)
        throw std::invalid_argument("Market price must be > 0");

    auto f = [&](double sigma) -> double {
        p.sigma = sigma;
        return price(type, p).price - market_price;
    };

    // Bracket the root
    double lo = 1e-6, hi = 10.0;
    if (f(lo) * f(hi) > 0)
        throw std::runtime_error("Implied vol: unable to bracket root – price may be outside arbitrage bounds");

    // Brent's method
    double a = lo, b = hi;
    double fa = f(a), fb = f(b);
    double c = a, fc = fa, d = b - a, e = d;

    for (int i = 0; i < max_iter; ++i) {
        if (fb * fc > 0) { c = a; fc = fa; d = e = b - a; }
        if (std::abs(fc) < std::abs(fb)) {
            a = b; b = c; c = a;
            fa = fb; fb = fc; fc = fa;
        }
        double tol1 = 2.0 * 2.2e-16 * std::abs(b) + 0.5 * tol;
        double xm   = 0.5 * (c - b);
        if (std::abs(xm) <= tol1 || fb == 0) return b;

        if (std::abs(e) >= tol1 && std::abs(fa) > std::abs(fb)) {
            double s = fb / fa, p2, q2, r2;
            if (a == c) {
                p2 = 2.0 * xm * s; q2 = 1.0 - s;
            } else {
                q2 = fa / fc; r2 = fb / fc;
                p2 = s * (2.0 * xm * q2 * (q2 - r2) - (b - a) * (r2 - 1.0));
                q2 = (q2 - 1.0) * (r2 - 1.0) * (s - 1.0);
            }
            if (p2 > 0) q2 = -q2; else p2 = -p2;
            if (2.0 * p2 < std::min(3.0 * xm * q2 - std::abs(tol1 * q2), std::abs(e * q2))) {
                e = d; d = p2 / q2;
            } else { d = xm; e = d; }
        } else { d = xm; e = d; }

        a = b; fa = fb;
        b += (std::abs(d) > tol1) ? d : (xm > 0 ? tol1 : -tol1);
        fb = f(b);
    }
    throw std::runtime_error("Implied vol: failed to converge after " + std::to_string(max_iter) + " iterations");
}

// ─── Put-Call Parity check ───────────────────────────────────────────────────
/// Returns |C - P - (S·e^{-qT} - K·e^{-rT})|; should be ≈ 0
inline double put_call_parity_error(const Params& p,
                                    double call_price, double put_price) {
    double fwd = p.S * std::exp(-p.q * p.T) - p.K * std::exp(-p.r * p.T);
    return std::abs(call_price - put_price - fwd);
}

} // namespace bs
