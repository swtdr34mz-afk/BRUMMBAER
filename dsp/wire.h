/* SPDX-License-Identifier: MPL-2.0
 * One bass string, calculated: 64 partials in two planes, plucked by a finger that has a width, read by pickups at their places along
 * the string, stopped by frets, by the left hand and by a piece of felt or sponge that is pushed under it near the bridge. */
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
namespace bb
{
constexpr int NM = 64, STEP = 32; constexpr float SR = 48000.f, PI = 3.14159265f;
/* how fast the finger lets go: a hard stroke, and what a soft one takes longer; how far it pulls */
constexpr float LET = .0005f, SOFT = .0012f, FAR = 1.4f;
/* the same for a pick, and its click on the winding */
constexpr float PICKLET = .00016f, PICKCLICK = .30f;
inline float rnd(uint32_t &s) { s = s * 1664525u + 1013904223u; return (float)(int32_t)s / 2147483648.f; }
/* what the string is and how it is heard; the same for all strings */
struct Sound { int mode = 0, pickup = 0; float tone = 1, damp = 0, sponge = 0, noise = .5f; };
struct String {
    float re[2][NM] {}, im[2][NM] {}, cr[2][NM] {}, ci[2][NM] {}, hit[NM] {}, hear[NM] {}, comb[NM] {};
    float open = 41.2f, stiff = 9e-5f, f = 41.2f, to = 41.2f, glide = 1, bend = 1, bent = 1, rel = 300, relNow = 300, touch = 0, touchNow = 0, damp = 0, sharp = 0, vel = 0, phase = 9, thump = 0, squeak = 0, nz = 0, loud = 0, slack = 0, pull = 0, far = 0, lean[2] {}; int n = NM, idle = 1 << 20; bool dirty = true; uint32_t seed = 77;
    float edge = 0;      /* 0: a finger, 1: a pick - thin and hard, nearer to the bridge, gone at once */
    float at = .13f, fMade = 0, dMade = -1, rMade = -1, tMade = -1;
    /* the tone of the instrument: measured, in dB over frequency (tools/sound) */
    static float db(float hz, int mode)
    {
        static const float F[] = { 30, 60, 120, 240, 340, 480, 680, 960, 1360, 1900, 2500, 4000, 8000 };
        static const float V[] = { -3, -2, -5.7f, -11.9f, -15.6f, -18.4f, -22, -24, -23, -20.5f, -19, -25, -35 }, M[] = { -4, 0, -2, -7, -9.5f, -11.5f, -12, -10.5f, -8, -7, -7, -12, -22 }, O[] = { 0, 0, -4, -11, -15, -19, -23, -26, -27, -27, -28, -34, -44 };
        const float *t = mode == 0 ? V : mode == 1 ? M : O; if (hz <= F[0]) return t[0]; for (int i = 1; i < 13; i++) if (hz < F[i]) return t[i - 1] + (t[i] - t[i - 1]) * std::log(hz / F[i - 1]) / std::log(F[i] / F[i - 1]); return t[12] - 12 * std::log2(hz / F[12]);
    }
    /* a pick near the bridge takes the lows away and quacks: a player with a pick digs in and turns the bass up. In dB: weight below, less quack, the click stays */
    static float weight(float hz)
    {
        static const float F[] = { 45, 110, 200, 420, 800, 1700, 3000, 6000 }, D[] = { 6, 5.5f, 2.5f, -2, -5.5f, -5, 2.5f, 3 }; if (hz <= F[0]) return D[0]; for (int i = 1; i < 8; i++) if (hz < F[i]) return D[i - 1] + (D[i] - D[i - 1]) * std::log(hz / F[i - 1]) / std::log(F[i] / F[i - 1]); return D[7];
    }
    void init(int s) { static const float o[4] = { 41.2034f, 55.f, 73.4162f, 97.9989f }, b[4] = { 9e-5f, 6e-5f, 4e-5f, 3e-5f }; open = f = to = o[s & 3]; stiff = b[s & 3]; seed = 77u + (uint32_t)s * 7919u; quiet(); }
    void quiet() { for (int p = 0; p < 2; p++) for (int m = 0; m < NM; m++) re[p][m] = im[p][m] = 0; rel = relNow = 300; phase = 9; thump = squeak = pull = 0; loud = 0; idle = 1 << 20; dirty = true; }
    void pluck(float hz, float v, float human, int pick = 0)      /* pick 1: a stroke down, 2: up, a little lighter and thinner */
    {
        if (pick == 2) v *= .93f; edge = pick ? 1.f : 0.f;  to = f = hz; glide = 1; rel = 0; touch = 0; vel = v; phase = 0; pull = far = FAR * v * (.65f + .35f * v); thump = .05f * v; at = pick ? (pick == 2 ? .086f : .098f) + .028f * human * rnd(seed) : (.125f + .035f * human * rnd(seed)); if (pick) thump = PICKCLICK * v * (1 + 1.2f * human * rnd(seed)); sharp = .0045f * v * v; idle = 0; slack = human * rnd(seed); dirty = true;
    }
    void slur(float hz, float v, float seconds) { const float way = std::fabs(12 * std::log2(hz / f)); to = hz; glide = 1 - std::exp(-(float)STEP / SR / std::max(.0015f, seconds * .35f)); rel = 0; touch = 0; if (seconds < .03f) thump = .22f * v; else squeak = std::min(1.f, .25f + .06f * way); idle = 0; }
    void make(const Sound &k)
    {
        const float now = f * bent * (1 + sharp), L = open / f; const bool moved = std::fabs(now - fMade) > fMade * 2e-5f || dirty; if (!moved && std::fabs(damp - dMade) < 1e-4f && std::fabs(relNow - rMade) < .02f && std::fabs(touchNow - tMade) < .1f) return;
        const float B = stiff / (L * L), xd = (k.sponge > .5f ? .06f : .042f) / L, wd = (k.sponge > .5f ? .035f : .012f) / L, much = damp * (k.sponge > .5f ? 260.f : 210.f), hf = k.mode == 0 ? 4.2e-7f : k.mode == 1 ? 1.1e-7f : 3.0e-7f, low = k.mode == 2 ? .30f : .42f; n = NM;
        for (int m = 0; m < NM; m++) {
            const float h = (float)(m + 1), fr = h * now * std::sqrt(1 + B * h * h); if (fr > 9500) { n = m; break; }
            const float a = h * PI * xd, b = h * PI * wd, sb = b > 1e-5f ? std::sin(b) / b : 1, s2 = .5f * (1 - std::cos(2 * a) * sb), t = std::sin(h * PI * at);
            const float sg = low + .16f * std::sqrt(fr * .01f) + fr * fr * hf + much * (.018f + s2 / (1 + 1.6f * s2)) + relNow + touchNow * (.35f + t * t);
            for (int p = 0; p < 2; p++) { const float r = std::exp(-(p ? .55f : 1.5f) * sg / SR), w = 2 * PI * fr * (p ? 1.0009f : 1.f) / SR; cr[p][m] = r * std::cos(w); ci[p][m] = r * std::sin(w); }
        }
        for (int m = n; m < NM; m++) for (int p = 0; p < 2; p++) cr[p][m] = ci[p][m] = 0;
        if (moved) hearing(k, L, now);
        if (phase < 1) for (int p = 0; p < 2; p++) { lean[p] = 0; for (int m = 0; m < n; m++) { const float x = 1 - cr[p][m], y = ci[p][m]; lean[p] += x / (x * x + y * y) * hit[m] * hear[m]; } }
        fMade = now; dMade = damp; rMade = relNow; tMade = touchNow; dirty = false;
    }
    /* where the finger plucks and where the pickups listen */
    void hearing(const Sound &k, float L, float now)
    {
        const float wide = edge > .5f ? .0028f : k.mode == 1 ? .007f : .012f, soft = .55f + .45f * vel, cut = 260 * std::pow(40.f, k.tone); float a = 1, b = 0; if (k.pickup == 1) b = .8f; else if (k.pickup == 2) { a = 0; b = 1.5f; } else if (k.pickup == 3) { a = .75f; b = -1.2f; }
        for (int m = 0; m < NM; m++) {
            const float h = (float)(m + 1), fr = h * now, wf = h * PI * wide / (L * soft), wp = h * PI * .011f / L; hit[m] = m < n ? std::sin(h * PI * at / L) * std::sin(wf) / wf * (edge > .5f ? std::pow(10.f, .05f * weight(fr)) : 1.f) : 0;
            const float q = a * std::sin(h * PI * .19f / L) + b * std::sin(h * PI * .085f / L), lp = 1 / std::sqrt(1 + (fr / cut) * (fr / cut) * (fr / cut) * (fr / cut));
            hear[m] = m < n ? (fr / 55.f) * q * (std::sin(wp) / wp) * lp * std::pow(10.f, .05f * db(fr, k.mode)) : 0;
        }
    }
    /* STEP samples, added to out */
    void run(const Sound &k, float *out)
    {
        if (idle > 48000 / STEP * 2) return;
        f += (to - f) * glide; bent += (bend - bent) * .25f; damp += (k.damp - damp) * .10f; relNow += (rel - relNow) * .30f; touchNow += (touch - touchNow) * .55f; sharp *= .90f; if (sharp < 1e-6f) sharp = 0; make(k);
        const int c = (n + 7) & ~7; float peak = 0; const float push = .02f * (f / 55.f), nl = k.mode == 1 ? .10f : .16f;
        /* a new note begins where the finger lets go: the string already stands pulled aside (the rest position under a steady
         * force, i e / (1 - c) for each partial). Pulling it in real time cost 14 ms and swelled. */
        if (pull > 0) { for (int p = 0; p < 2; p++) for (int m = 0; m < n; m++) { const float x = 1 - cr[p][m], y = -ci[p][m], q = pull * push * (p ? .55f : 1.f) * hit[m] / (x * x + y * y); re[p][m] += q * y; im[p][m] += q * x; } pull = 0; }
        const float let = 1 / (SR * (edge > .5f ? PICKLET + .0004f * (1 - vel) : LET + SOFT * (1 - vel))), grain = edge > .5f ? .85f : .35f, fade = edge > .5f ? .9915f : .9965f;
        for (int i = 0; i < STEP; i++) {
            float F = 0; if (phase < 1) { phase += let; F = phase < 1 ? far * (.5f + .5f * std::cos(PI * phase)) : 0; }
            nz += (rnd(seed) - nz) * grain; thump *= fade; squeak *= .9997f; const float e = (F * (1 + nz * .024f * k.noise) + thump * nz * .5f * k.noise + squeak * nz * .10f * k.noise) * push;
            float y = 0; for (int p = 0; p < 2; p++) { float *R = re[p], *I = im[p]; const float *A = cr[p], *Q = ci[p], g = p ? .8f : 1.f, eh = p ? .55f * e : e; float s = 0; for (int m = 0; m < c; m++) { const float r = R[m] * A[m] - I[m] * Q[m], j = R[m] * Q[m] + I[m] * A[m] + eh * hit[m]; R[m] = r; I[m] = j; s += j * hear[m]; } y += g * (s - lean[p] * (p ? .55f : 1.f) * F * push); }      /* (a string held still is silent) */
            y *= .9f; y += nl * y * y / (1 + std::fabs(y)); peak = std::max(peak, std::fabs(y)); out[i] += y;
        }
        loud += (peak - loud) * (peak > loud ? .6f : .08f); if (peak < 1e-5f && phase > 1) idle++; else idle = 0; if (!std::isfinite(peak)) quiet();
        if (idle == 48000 / STEP) for (int p = 0; p < 2; p++) for (int m = 0; m < NM; m++) re[p][m] = im[p][m] = 0;
    }
};
}
