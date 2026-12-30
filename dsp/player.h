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
    struct Knobs { int mode = 0, pickup = 0; float tone = 1, mute = 0, synth = 0, space = 0, comp = 0, drive = 0, wow = 0, noise = .5f, human = .4f; bool sponge = false, legato = false, slide = false, mpe = false, pick = false; int oct = 0; /* 1: eighths, 2: sixteenths */ } k;
    struct Slot { int note = -1, from = -1 /* the key that holds it */, ch = 1; bool key = false, ped = false; long long when = 0; float hz = 41; } slot[NS];
    String s[NS]; Under u[NS]; Board board; Sound sound; bool pedal = false, slideKey = false, dead = false; float wheel = 0, bendAll = 1, bendCh[17]; int hand = 5, muteKey = -1; long long clock = 0; float keyMute = -1; uint32_t seed = 3; const float *semis = nullptr;
    std::atomic<float> loud[4] {}, fret[4] {}; std::atomic<float> muteNow { 0 }, level { 0 };
    /* the song: beats at the next STEP, set by the plugin while it plays */
    double beat = 0, bpm = 120; bool rolling = false;
    bool octKey = false, going = false, high = false, skip = false, up = false; int root = -1, rootCh = 1; float rootVel = .8f; long long seen = 0, ticks = 0, struck = -1000000;
    void prepare() { for (int i = 0; i < NS; i++) { s[i].init(i & 3); u[i] = Under(); slot[i] = Slot(); } for (auto &b : bendCh) b = 1; board.prepare(); pedal = slideKey = dead = false; keyMute = -1; hand = 5; held = 0; wheel = 0; bendAll = 1; octKey = going = up = false; }
    float hz(int n) const { return 440.f * std::pow(2.f, ((float)n + (semis != nullptr ? semis[n & 127] : 0.f) - 69) / 12.f); }
    static float fretOf(int st, int n) { static const int o[4] = { 28, 33, 38, 43 }; return (float)(n - o[st]); }
    /* the string with the least way for the hand that is free; then the spare ones (chords on keys may have more notes than a bass has strings) */
    int place(int n)
    {
        int best = -1; float cost = 1e9f; for (int i = 0; i < NS; i++) { const float fr = fretOf(i & 3, n); float c = fr < 0 ? (i & 3 ? 1000.f - fr * 50 : 40.f - fr) : std::fabs(fr - (float)hand) + (fr > 12 ? 3 * (fr - 12) : 0) + (fr < .5f ? 1.5f : 0); if (i > 3) c += 60; if (slot[i].key || slot[i].ped) c += 5000 + (float)(slot[i].when - clock) * 1e-6f; if (c < cost) { cost = c; best = i; } } return best;
    }
    int newest() const { int b = -1; for (int i = 0; i < NS; i++) if (slot[i].key && (b < 0 || slot[i].when > slot[b].when)) b = i; return b; }
    int order[16] {}, held = 0;      /* the keys that are down, for LEGATO */
    void on(int n, float v, int ch)
    {
        if (n < LOWEST) { low(n, true); return; } if (n > 96) return; v = .30f + .70f * v;
        if (held < 16) order[held++] = n; if (octaves() > 0) { rootVel = v; rootCh = ch; begin(n); return; }
        clock++; if (k.human > 0) v *= 1 + .06f * k.human * rnd(seed); const bool bind = k.legato || k.slide || slideKey, sl = k.slide || slideKey; const int b = newest();
        if (bind && b >= 0 && s[b].loud > 1e-4f && !dead) { auto &q = slot[b]; q.note = q.from = n; q.ch = ch; q.when = clock; q.hz = hz(n); const float way = std::fabs(12 * std::log2(q.hz / s[b].f)); s[b].slur(q.hz, v, sl ? .06f + .012f * way : .008f); return; }
        up = k.pick && ticks - struck < (long long)(.4f * SR / STEP) && !up; strike(n, n, v, ch);
    }
    /* one stroke: `from` is the key that holds it */
    int strike(int n, int from, float v, int ch, bool move = true)
    {
        const int i = place(n); auto &q = slot[i]; q.note = n; q.from = from; q.ch = ch; q.key = true; q.ped = false; struck = ticks; q.when = clock; q.hz = hz(n); const float fr = fretOf(i & 3, n); if (fr >= 1 && move) hand = std::max(1, std::min(14, (int)std::lround(.6f * (float)hand + .4f * fr)));
        s[i].bend = s[i].bent = bendOf(i); s[i].pluck(q.hz * (1 + .0007f * k.human * rnd(seed)), v, k.human, k.pick ? (up ? 2 : 1) : 0); if (dead) { s[i].rel = 55; s[i].relNow = 55; q.key = false; } return i;
    }
    int octaves() const { return k.oct > 0 ? k.oct : octKey ? 1 : 0; }
    double grid() const { return beat * (octaves() == 2 ? 4 : 2); }
    void begin(int n)      /* the key sounds when it is pressed; the next stroke is the song's */
    {
        root = n; going = true; high = false; if (!rolling) beat = 0; const double g = grid(); seen = (long long)std::floor(g); skip = rolling && g - (double)seen > .7; jump();      /* (a little early: that was the stroke of the next step) */
    }
    void jump()
    {
        const int n = high && root + 12 <= 108 ? root + 12 : root; clock++; up = high; float v = rootVel * (high ? .93f : 1.f); if (k.human > 0) v *= 1 + .05f * k.human * rnd(seed);
        const int i = strike(n, root, v, rootCh, !high); if (held == 0 && slot[i].key) { slot[i].key = false; slot[i].ped = true; }
        for (int j = 0; j < NS; j++) if (j != i && (slot[j].key || slot[j].ped)) { slot[j].key = slot[j].ped = false; s[j].rel = 38; } high = !high;      /* the hand mutes the string it leaves */
    }
    void time()
    {
        ticks++; if (octaves() == 0) going = false; else if (!going && held > 0) { going = true; high = false; skip = false; root = order[held - 1]; if (!rolling) beat = 0; seen = (long long)std::floor(grid()); }
        if (going) { const double g = grid(); const long long now = (long long)std::floor(g); if (now != seen && !(now == seen - 1 && g - (double)now > .8)) { seen = now; if (skip) skip = false; else jump(); } }
        beat += (double)STEP / SR * bpm / 60;
    }
    void off(int n)
    {
        if (n < LOWEST) { low(n, false); return; } for (int i = 0; i < held; i++) if (order[i] == n) { for (int j = i; j + 1 < held; j++) order[j] = order[j + 1]; held--; break; }
        if (going) { if (n != root) return; if (held > 0) { root = order[held - 1]; for (auto &q : slot) if (q.from == n) q.from = root; return; } if (!pedal) going = false; }
        for (int i = 0; i < NS; i++) if (slot[i].key && slot[i].from == n) {
            const bool sl = k.slide || slideKey; if ((k.legato || sl) && held > 0 && octaves() == 0) { const int m = order[held - 1]; slot[i].note = slot[i].from = m; slot[i].hz = hz(m); const float way = std::fabs(12 * std::log2(slot[i].hz / s[i].f)); s[i].slur(slot[i].hz, .5f, sl ? .06f + .012f * way : .008f); return; }
            slot[i].key = false; if (pedal) slot[i].ped = true; else s[i].rel = 26; }
    }
    void low(int n, bool d) { if (n == K_OFF || n == K_LIGHT || n == K_HEAVY) { if (d) keyMute = n == K_OFF ? 0.f : n == K_LIGHT ? .33f : 1.f; } else if (n == K_SLIDE) slideKey = d; else if (n == K_DEAD) dead = d; else if (n == K_OCT) octKey = d; }
    void hold(bool d) { pedal = d; if (!d && held == 0) going = false; if (!d) for (int i = 0; i < NS; i++) if (slot[i].ped) { slot[i].ped = false; if (!slot[i].key) s[i].rel = 26; } }
    void quiet() { held = 0; pedal = slideKey = dead = octKey = going = false; for (int i = 0; i < NS; i++) { slot[i].key = slot[i].ped = false; s[i].rel = 60; } }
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
