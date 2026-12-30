/* SPDX-License-Identifier: MPL-2.0
 * What comes after the strings: compressor, drive that leaves the lows alone, a synthesizer that breathes with the strings, tape, a hall. */
#pragma once
#include "wire.h"
#include "swtd_hall.h"
#include <vector>
namespace bb
{
struct Lp { float z = 0; float run(float x, float k) { z += (x - z) * k; return z; } static float k(float hz, float sr = SR) { return 1 - std::exp(-2 * PI * hz / sr); } };
struct Board {
    struct Knobs { float comp = 0, drive = 0, space = 0, wow = 0; } want, k;
    Lp lowA, lowB, preHi, post1, post2, env, hp; std::vector<float> tape; int w = 0; float ph1 = 0, ph2 = 0, drift = 0; uint32_t seed = 5; swtd::Hall hall; float dc = 0, dcx = 0, lastX = 0, lastF = 0; int asleep = 0;
    void prepare() { hall.prepare(SR, 1.6f); tape.assign(4096, 0.f); w = 0; lowA = lowB = preHi = post1 = post2 = env = hp = Lp(); ph1 = ph2 = drift = 0; dc = dcx = lastX = lastF = 0; k = want; }
    static float lncosh(float x) { const float a = std::fabs(x); return a > 12 ? a - .69314718f : std::log(std::cosh(a)); }
    void run(const float *in, float *L, float *R)
    {
        for (int i = 0; i < STEP; i++) {
            const float g = .002f; k.comp += (want.comp - k.comp) * g; k.drive += (want.drive - k.drive) * g; k.space += (want.space - k.space) * g; k.wow += (want.wow - k.wow) * g; float x = in[i];
            { const float lv = std::sqrt(env.run(x * x, x * x > env.z ? .0014f : .00025f) + 1e-9f), th = .30f - .22f * k.comp, over = lv > th ? std::pow(th / lv, .30f + .40f * k.comp) : 1.f; x *= over * (1 + 1.5f * k.comp); }
            if (k.drive > .001f) {      /* below 110 Hz clean, above it a tube; antialiased by its integral */
                const float lo = lowB.run(lowA.run(x, .0143f), .0143f), hi = x - lo, d = 1 + 26 * k.drive * k.drive, u = preHi.run(hi, .30f) * d + .12f * k.drive, F = lncosh(u); float y = std::fabs(u - lastX) > 1e-3f ? (F - lastF) / (u - lastX) : std::tanh(.5f * (u + lastX)); lastX = u; lastF = F;
                y = post2.run(post1.run(y, .30f), .34f); dc += (y - dc) * .0008f; y = (y - dc) * (.42f / std::pow(d, .22f)); const float mx = std::min(1.f, 4 * k.drive); x = lo * (1 + .1f * k.drive) + hi * (1 - mx) + y * mx;
            } else { lowA.z = lowB.z = preHi.z = post1.z = post2.z = dc = 0; lastX = x; lastF = lncosh(x); }
            if (k.wow > .001f) {        /* an old tape machine: slow and quick wavering, a second head beside it for the highs only */
                ph1 += .55f / SR; ph1 -= std::floor(ph1); ph2 += 5.3f / SR; ph2 -= std::floor(ph2); drift += (rnd(seed) - drift) * .00006f; tape[(size_t)w] = x; auto rd = [&](float ds) { const float p = (float)w - ds + 4096.f; const int a = (int)p; const float q = p - (float)a; auto at = [&](int j) { return tape[(size_t)(j & 4095)]; }; const float c0 = at(a), c1 = .5f * (at(a + 1) - at(a - 1)), c2 = at(a - 1) - 2.5f * at(a) + 2 * at(a + 1) - .5f * at(a + 2), c3 = .5f * (at(a + 2) - at(a - 1)) + 1.5f * (at(a) - at(a + 1)); return ((c3 * q + c2) * q + c1) * q + c0; };
                x = x * (1 - std::min(1.f, 8 * k.wow)) + std::min(1.f, 8 * k.wow) * rd(40 + 170 * k.wow + 150 * k.wow * (std::sin(2 * PI * ph1) + 30 * drift) + 5 * k.wow * std::sin(2 * PI * ph2)); w = (w + 1) & 4095;
            } else { tape[(size_t)w] = x; w = (w + 1) & 4095; }
            L[i] = R[i] = x;
        }
    }
    bool wet = false;      /* switched off it forgets its tail: an old one must not come back later */
    /* the hall hears the strings and the synthesizer, but not their lows */
    void room(float *L, float *R) { if (k.space < .001f && want.space < .001f) { if (wet) { hall.clear(); hp.z = 0; wet = false; } return; } wet = true; hall.flush(); for (int i = 0; i < STEP; i++) { const float m = .5f * (L[i] + R[i]), h = m - hp.run(m, .0235f); float a, b; hall.run(h, 1.4f + 5.5f * k.space * k.space, 2600, a, b, 1.5f, .030f); const float v = 1.15f * k.space; L[i] += v * a; R[i] += v * b; } }
};
/* two saws, a sub and a filter that opens with the string: one voice for each string */
struct Under {
    float p1 = 0, p2 = .37f, p3 = 0, lfo = 0, z[4] {}, y[4] {}, amp = 0, bright = 0; uint32_t seed = 9;
    static float blep(float t, float d) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0; }
    void quiet() { amp = bright = 0; for (auto &q : z) q = 0; for (auto &q : y) q = 0; }
    void run(float f, float loud, bool held, float much, float *L, float *R)
    {
        const float to = much < .002f ? 0 : std::min(1.f, std::pow(loud * 3.2f, .45f)) * (held ? 1.f : .0f); if (amp < 1e-4f && to < 1e-4f) { quiet(); return; }
        for (int i = 0; i < STEP; i++) {
            amp += (to - amp) * (to > amp ? .0006f : held ? .00004f : .00011f); bright += (std::min(1.f, loud * 2.2f) - bright) * .0003f; lfo += .31f / SR; lfo -= std::floor(lfo); const float dr = .0022f * std::sin(2 * PI * lfo), d1 = f * (1.0035f + dr) / SR, d2 = f * (.9965f - dr) / SR, d3 = f * .5f / SR;
            p1 += d1; p1 -= std::floor(p1); p2 += d2; p2 -= std::floor(p2); p3 += (f < 60 ? 2 * d3 : d3); p3 -= std::floor(p3); const float a = 2 * p1 - 1 - blep(p1, d1), b = 2 * p2 - 1 - blep(p2, d2), sub = std::sin(2 * PI * p3), cut = std::min(6000.f, 110 + f * 1.6f + 1500 * bright * bright), g = 1 - std::exp(-2 * PI * cut / SR);
            /* the two saws lean left and right, the sub stays in the middle */
            for (int c = 0; c < 2; c++) { float &z0 = z[c * 2], &z1 = z[c * 2 + 1]; float v = c ? .35f * a + .65f * b : .65f * a + .35f * b; v = std::tanh(v - .9f * (z1 - z0) * .5f); z0 += g * (v - z0); z1 += g * (z0 - z1); y[c] += g * 1.6f / (1 + g) * (z1 - y[c]); (c ? R : L)[i] += much * amp * (.34f * y[c] + .13f * sub); }
        }
    }
};
}
