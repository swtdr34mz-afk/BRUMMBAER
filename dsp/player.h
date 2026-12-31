/* SPDX-License-Identifier: MPL-2.0
 * The player: which string takes which key, slurs and slides, the low keys that work the mute, dead notes, the pick,
 * and OCTAVE: one key held, and the bass jumps between it and its octave in the song's time. */
#pragma once
#include "board.h"
#include <atomic>
namespace bb
{
/* C-1 (MIDI 12) upwards: below every bass note */
enum Key { K_OFF = 12, K_LIGHT = 13, K_HEAVY = 14, K_SLIDE = 16, K_DEAD = 17, K_OCT = 19, K_END = 20 };
constexpr int NS = 8, LOWEST = 21;
struct Player {
    struct Knobs { int mode = 0, pickup = 0; float tone = 1, mute = 0, synth = 0, space = 0, comp = 0, drive = 0, wow = 0, noise = .5f, human = .4f; bool sponge = false, legato = false, slide = false, mpe = false, pick = false, mono = false, latch = false, down = false; float swing = 0; int oct = 0; /* 1: eighths, 2: sixteenths */ } k;
    struct Slot { int note = -1, from = -1 /* the key that holds it */, ch = 1; bool key = false, ped = false; long long when = 0; float hz = 41; } slot[NS];
    String s[NS]; Under u[NS]; Board board; Sound sound; bool pedal = false, slideKey = false, dead = false; float wheel = 0, bendAll = 1, bendCh[17]; int hand = 5, muteKey = -1; long long clock = 0; float keyMute = -1; uint32_t seed = 3; const float *semis = nullptr;
    std::atomic<float> loud[4] {}, fret[4] {}; std::atomic<float> muteNow { 0 }, level { 0 };
    /* the song: beats at the next STEP, set by the plugin while it plays */
    double beat = 0, bpm = 120; bool rolling = false;
    bool octKey = false, going = false, high = false, up = false, ghost = false; int root = -1, rootCh = 1; float rootVel = .8f; long long next = 0, ticks = 0, struck = -1000000, cutAt[NS] {}; float cutBy[NS] {}, arm = 0, drift = 0, late = 0; int strokes = 0;
    void prepare() { for (int i = 0; i < NS; i++) { s[i].init(i & 3); u[i] = Under(); slot[i] = Slot(); } for (auto &b : bendCh) b = 1; board.prepare(); pedal = slideKey = dead = false; keyMute = -1; hand = 5; held = 0; wheel = 0; bendAll = 1; std::fill(key, key + 128, UP); octKey = going = up = ghost = false; for (auto &c : cutAt) c = -1; }
    float hz(int n) const { return 440.f * std::pow(2.f, ((float)n + (semis != nullptr ? semis[n & 127] : 0.f) - 69) / 12.f); }
    static float fretOf(int st, int n) { static const int o[4] = { 28, 33, 38, 43 }; return (float)(n - o[st]); }
    /* the string with the least way for the hand that is free; then the spare ones (chords on keys may have more notes than a bass has strings) */
    int place(int n)
    {
        int best = -1; float cost = 1e9f; for (int i = 0; i < NS; i++) { const float fr = fretOf(i & 3, n); float c = fr < 0 ? (i & 3 ? 1000.f - fr * 50 : 40.f - fr) : std::fabs(fr - (float)hand) + (fr > 12 ? 3 * (fr - 12) : 0) + (fr < .5f ? 1.5f : 0); if (i > 3) c += 60; if (slot[i].key || slot[i].ped) c += 5000 + (float)(slot[i].when - clock) * 1e-6f; if (c < cost) { cost = c; best = i; } } return best;
    }
    int newest() const { int b = -1; for (int i = 0; i < NS; i++) if (slot[i].key && (b < 0 || slot[i].when > slot[b].when)) b = i; return b; }
    int order[16] {}, held = 0;      /* the keys that are down, for LEGATO */
    /* LATCH: a key that is let go stays down until the next one is pressed (with nothing else held). The same one again: another
     * pluck, a line may repeat a note; only OCTAVE, which goes on for ever, is stopped by it */
    enum Key : char { UP, DOWN, LATCHED, STOPPED }; Key key[128] {};
    bool any(Key w) const { for (int i = LOWEST; i <= 96; i++) if (key[i] == w) return true; return false; }
    void unlatch(int but = -1) { for (int i = LOWEST; i <= 96; i++) if (key[i] == LATCHED && i != but) { key[i] = UP; lift(i); } }
    void on(int n, float v, int ch)
    {
        if (n < LOWEST) { low(n, true); return; } if (n > 96) return;
        if (!k.latch) unlatch();
        const bool fresh = !any(DOWN); if (key[n] == LATCHED) { const bool stop = octaves() > 0 && going; key[n] = stop ? STOPPED : UP; lift(n); if (stop) { if (fresh) unlatch(); return; } }
        key[n] = DOWN; down(n, v, ch); if (fresh) unlatch(n);      /* (the new one first: the line goes on, LEGATO binds) */
    }
    void off(int n)
    {
        if (n < LOWEST) { low(n, false); return; } if (n > 96) return; const bool was = key[n] == DOWN; if (was && k.latch) { key[n] = LATCHED; return; } key[n] = UP; if (was) lift(n);
    }
    void down(int n, float v, int ch)
    {
        v = .30f + .70f * v;
        if (held < 16) order[held++] = n; if (octaves() > 0) { rootVel = v; rootCh = ch; begin(n); return; }
        clock++; if (k.human > 0) v *= 1 + .06f * k.human * rnd(seed); const bool bind = k.legato || k.slide || slideKey, sl = k.slide || slideKey; const int b = newest();
        if (bind && b >= 0 && s[b].loud > 1e-4f && !dead) { auto &q = slot[b]; q.note = q.from = n; q.ch = ch; q.when = clock; q.hz = hz(n); const float way = std::fabs(12 * std::log2(q.hz / s[b].f)); s[b].slur(q.hz, v, sl ? .06f + .012f * way : .008f); return; }
        if (k.mono) for (int j = 0; j < NS; j++) { if (slot[j].key || slot[j].ped || s[j].rel > 0) s[j].rel = 70; slot[j].key = slot[j].ped = false; }      /* one note at a time, every one plucked: the hand mutes the last */
        up = k.pick && ticks - struck < (long long)(.4f * SR / STEP) && !up; strike(n, n, v, ch);
    }
    /* one stroke: `from` is the key that holds it */
    int strike(int n, int from, float v, int ch, bool move = true)
    {
        const int i = place(n); auto &q = slot[i]; q.note = n; q.from = from; q.ch = ch; q.key = true; q.ped = false; struck = ticks; cutAt[i] = -1; q.when = clock; q.hz = hz(n); const float fr = fretOf(i & 3, n); if (fr >= 1 && move) hand = std::max(1, std::min(14, (int)std::lround(.6f * (float)hand + .4f * fr)));
        s[i].bend = s[i].bent = bendOf(i); s[i].pluck(q.hz * (1 + .0007f * k.human * rnd(seed)), v, k.human, k.pick ? (up ? 2 : 1) : 0); if (dead) { s[i].rel = 55; s[i].relNow = 55; q.key = false; } return i;
    }
    int octaves() const { return k.oct > 0 ? k.oct : octKey ? 1 : 0; }
    double grid() const { return beat * (octaves() == 2 ? 4 : 2); }
    float stepMs() const { return (float)(60000 / bpm / (octaves() == 2 ? 4 : 2)); }
    /* SWING: every second step of the grid comes late, by up to half a step (75 %) */
    double at(long long n) const { return (double)n + (n & 1 ? .5 * k.swing : 0.); }
    long long after(double g) const { const long long n = (long long)std::floor(g) + 1; return at(n - 1) > g ? n - 1 : n; }
    void begin(int n)      /* the key sounds when it is pressed; the next stroke is the song's */
    {
        const bool moved = going && std::abs(n - root) >= 2; root = n; if (!going) { arm = drift = 0; strokes = 0; } going = true; high = false; if (!rolling) beat = 0; const double g = grid(); next = after(g); if (rolling && at(next) - g < .3) next++;      /* (a little early: that was the stroke of the next step) */
        for (int j = 0; j < NS; j++) if (slot[j].key || slot[j].ped) cut(j, 0, 42); const int i = jump(next - 1); if (moved && i >= 0) s[i].squeak = std::max(0.f, .22f + .22f * rnd(seed));      /* the hand moves along the winding */
    }
    void cut(int i, float ms, float how) { cutAt[i] = ticks + (long long)(ms * .001f * SR / STEP); cutBy[i] = how; }
    /* One stroke by somebody who has done this in small rooms with bad beer. No two are alike: the arm gets tired and angry again
     * (arm, over some bars), the first beat gets more, the octave is snapped and let go early, the low note often rings into it, now
     * and then a stroke lands on a string the left hand holds dead. He pushes a little ahead of the song and wavers (drift). */
    int jump(long long step)
    {
        const int per = octaves() == 2 ? 4 : 2, in = (int)(((step % (per * 4)) + per * 4) % (per * 4)); const bool h = high, low = k.down && root - 12 >= 23 /* the low B: a bass has nothing under it */, top = h != low; const int n = !h ? root : low ? root - 12 : root + 12 <= 108 ? root + 12 : root; clock++; up = h; strokes++;
        arm += -.10f * arm + .075f * rnd(seed); float v = rootVel * (1 + arm + .09f * rnd(seed)) * (h ? (low ? .92f : .80f) + .11f * rnd(seed) : in == 0 ? 1.05f : in == per * 2 ? 1.02f : .95f) * (strokes == 1 ? .72f : 1.f /* (after a rest SQUEEZE lets the first one through) */); const float luck = .5f + .5f * rnd(seed);
        if (luck < .10f && strokes > 2) v = rootVel * 1.13f;      /* a dig */
        const bool chk = h && luck > .93f && strokes > 6 && !ghost && !dead; ghost = chk; if (chk) v *= .72f; v = std::max(.22f, std::min(1.12f, v));
        const int i = strike(n, root, v, rootCh, !h); s[i].to = s[i].f *= 1 + .0016f * rnd(seed) + .0009f * v; if (held == 0 && slot[i].key) { slot[i].key = false; slot[i].ped = true; }
        const float len = stepMs(), gap = len * (float)(at(step + 1) - at(step)); cutAt[i] = -1; if (chk) cut(i, 0, 75); else if (!dead) cut(i, gap * (top ? .66f + .20f * rnd(seed) : 1.f + .15f * rnd(seed)), top ? 58 + 16 * rnd(seed) : 40 + 10 * rnd(seed));
        for (int j = 0; j < NS; j++) if (j != i && (slot[j].key || slot[j].ped) && cutAt[j] < 0) cut(j, 12, 42);
        drift += -.22f * drift + 2.6f * rnd(seed); const float most = std::min(13.f, .16f * len); late = std::max(-most, std::min(most, -2.2f + drift + 2.8f * rnd(seed) + (h ? 0.f : 2.4f))) / len;      /* of the next stroke, in steps */
        high = !high; return i;
    }
    void time()
    {
        ticks++; if (!k.latch) unlatch(); if (octaves() == 0) { if (going) for (auto &c : cutAt) c = -1; going = false; } else if (!going && held > 0) { going = true; high = false; arm = drift = late = 0; strokes = 0; root = order[held - 1]; if (!rolling) beat = 0; next = after(grid()); }
        if (going) { const double g = grid(); if (g > at(next) + 1.2 || g < at(next) - 2.2) { next = after(g); if (g - at(next - 1) < .3 && (float)(ticks - struck) * STEP / SR * 1000 > .5f * stepMs()) next--; }      /* the song jumped (a loop) */
            if (g >= at(next) + late) { jump(next); next++; } }
        for (int i = 0; i < NS; i++) if (cutAt[i] >= 0 && ticks >= cutAt[i]) { cutAt[i] = -1; if (slot[i].key || slot[i].ped) { slot[i].key = slot[i].ped = false; s[i].rel = cutBy[i]; } }
        beat += (double)STEP / SR * bpm / 60;
    }
    void lift(int n)
    {
        for (int i = 0; i < held; i++) if (order[i] == n) { for (int j = i; j + 1 < held; j++) order[j] = order[j + 1]; held--; break; }
        if (going) { if (n != root) return; if (held > 0) { root = order[held - 1]; for (auto &q : slot) if (q.from == n) q.from = root; return; } if (!pedal) going = false; }
        for (int i = 0; i < NS; i++) if (slot[i].key && slot[i].from == n) {
            const bool sl = k.slide || slideKey; if ((k.legato || sl || k.mono) && held > 0 && octaves() == 0) { const int m = order[held - 1]; slot[i].note = slot[i].from = m; slot[i].hz = hz(m); const float way = std::fabs(12 * std::log2(slot[i].hz / s[i].f)); s[i].slur(slot[i].hz, .5f, sl ? .06f + .012f * way : .008f); return; }
            slot[i].key = false; if (pedal) slot[i].ped = true; else s[i].rel = 26; }
    }
    void low(int n, bool d) { if (n == K_OFF || n == K_LIGHT || n == K_HEAVY) { if (d) keyMute = n == K_OFF ? 0.f : n == K_LIGHT ? .33f : 1.f; } else if (n == K_SLIDE) slideKey = d; else if (n == K_DEAD) dead = d; else if (n == K_OCT) octKey = d; }
    void hold(bool d) { pedal = d; if (!d && held == 0) going = false; if (!d) for (int i = 0; i < NS; i++) if (slot[i].ped) { slot[i].ped = false; if (!slot[i].key) s[i].rel = 26; } }
    void quiet() { std::fill(key, key + 128, UP); held = 0; pedal = slideKey = dead = octKey = going = false; for (int i = 0; i < NS; i++) { slot[i].key = slot[i].ped = false; s[i].rel = 60; } }
    float bendOf(int i) const { return bendAll * (k.mpe && slot[i].ch > 1 ? bendCh[slot[i].ch & 15] : 1.f); }
    bool sounding() const { for (auto &q : s) if (q.idle < 48000 / STEP * 2) return true; return false; }
    void knobs()
    {
        const int m = k.mode; auto lift = [](float v, float from) { return from + (1 - from) * v; };
        const Sound was = sound; sound.mode = m; sound.pickup = k.pickup; sound.tone = k.tone; sound.sponge = k.sponge ? 1.f : 0.f; sound.noise = k.noise * 2; sound.damp = std::min(1.f, (keyMute >= 0 ? keyMute : k.mute) + wheel); muteNow = sound.damp;
        if (was.mode != m || was.pickup != k.pickup || was.sponge != sound.sponge || std::fabs(was.tone - k.tone) > 1e-4f) for (auto &q : s) q.dirty = true;
        board.want.comp = lift(k.comp, m == 1 ? .35f : 0); board.want.drive = lift(k.drive, m == 1 ? .16f : m == 2 ? .10f : 0); board.want.space = m == 2 ? lift(k.space, .30f) : k.space; board.want.wow = m == 2 ? lift(k.wow, .28f) : k.wow;
    }
    void run(float *L, float *R)      /* STEP samples */
    {
        knobs(); time(); float d[STEP] {}; const float syn = k.mode == 2 ? .42f + .58f * k.synth : k.synth; float top = 0;
        for (int i = 0; i < NS; i++) { if (slot[i].note >= 0) if (const float now = hz(slot[i].note); std::fabs(now - slot[i].hz) > slot[i].hz * 1e-5f) { slot[i].hz = now; s[i].to = now; s[i].glide = .3f; }      /* a new scale: also what already sounds */
            s[i].bend = bendOf(i); s[i].run(sound, d); top = std::max(top, s[i].loud); }
        for (auto &x : d) x *= k.mode == 1 ? .30f : k.mode == 2 ? .52f : .50f;
        board.run(d, L, R); for (int i = 0; i < NS; i++) u[i].run(s[i].f * s[i].bent, s[i].loud, slot[i].key || slot[i].ped, syn * .85f, L, R); board.room(L, R);
        for (int j = 0; j < 4; j++) { const int i = s[j + 4].loud > s[j].loud ? j + 4 : j; loud[j] = s[i].loud; fret[j] = std::max(0.f, 12 * std::log2(s[i].f / s[i].open)); } level = top;
    }
};
}
