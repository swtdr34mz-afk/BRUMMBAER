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
/* a finger that rocks on a string, as it was measured on 25 recorded notes: the note stands first; then the finger pulls it up and lets it back, a hair below the note.
   No two swings are alike: each has its own height and its own time; the first are the highest and a little slower. 1 is as far as it goes at most */
struct Rock {
    static constexpr int EVERY = STEP; int age = 1 << 28, wait = 0, n = 0, len = 1, swing = 0; float a = 0, b = 0, at = 0, own = 1; bool going = false, up = false;
    void still(int w) { wait = w; n = 0; len = 1; swing = 0; a = b = at = 0; going = up = false; }
    void next(uint32_t &r)
    {
        up = !up; a = b; n = 0; const float hz = (4.0f + .7f * (1 - std::exp(-.5f * swing))) * own * (1 + .13f * rnd(r));
        if (up) { b = (.70f + .28f * std::exp(-.35f * std::max(0, swing - 2))) * (1 + .30f * rnd(r)); swing++; } else b = -.20f * (1 + .35f * rnd(r));
        len = std::max(EVERY, (int)(SR * (up ? .54f : .46f) / hz));
    }
    void tick(uint32_t &r, bool wanted)
    {
        if (age < 1 << 28) age += EVERY; if (!going) { if (wait > 0) wait -= EVERY; else if (wanted) { going = true; next(r); } return; }
        n += EVERY; while (n >= len) { const int over = n - len; next(r); n = over; } at = a + (b - a) * (.5f - .5f * (float)std::cos(PI * n / len));
    }
};
struct Player {
    struct Knobs { int mode = 0, pickup = 0; float tone = 1, mute = 0, synth = 0, space = 0, comp = 0, drive = 0, wow = 0, noise = .5f, human = .4f; bool sponge = false, legato = false, slide = false, mpe = false, pick = false, mono = false, latch = false; int oct = 0; /* 1: eighths, 2: sixteenths */ } k;
    struct Slot { int note = -1, from = -1 /* the key that holds it */, ch = 1; bool key = false, ped = false; long long when = 0; float hz = 41; } slot[NS];
    String s[NS]; Under u[NS]; Board board; Sound sound; bool pedal = false, slideKey = false, dead = false; float wheel = 0, bendAll = 1, bendCh[17]; int hand = 5, muteKey = -1; long long clock = 0; float keyMute = -1; uint32_t seed = 3; const float *semis = nullptr;
    Rock press[17]; float pd[17] {}, pdTo[17] {}; uint32_t rs = 11;      /* a key pressed harder rocks the string: with MPE its own (by channel), without it all of them (1) */
    std::atomic<float> loud[4] {}, fret[4] {}; std::atomic<float> muteNow { 0 }, level { 0 };
    /* the song: beats at the next STEP, set by the plugin while it plays */
    double beat = 0, bpm = 120; bool rolling = false;
    bool octKey = false, going = false, high = false, up = false, ghost = false; int root = -1, rootCh = 1; float rootVel = .8f; long long next = 0, ticks = 0, struck = -1000000, cutAt[NS] {}; float cutBy[NS] {}, arm = 0, drift = 0, late = 0; int strokes = 0;
    void prepare() { for (int i = 0; i < NS; i++) { s[i].init(i & 3); u[i] = Under(); slot[i] = Slot(); } for (auto &b : bendCh) b = 1; for (auto &q : press) q = Rock(); std::fill(pd, pd + 17, 0.f); std::fill(pdTo, pdTo + 17, 0.f); board.prepare(); pedal = slideKey = dead = false; keyMute = -1; hand = 5; held = 0; wheel = 0; bendAll = 1; std::fill(key, key + 128, UP); octKey = going = up = ghost = false; for (auto &c : cutAt) c = -1; }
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
    /* the first bit of the way is only a finger that lies on the key */
    void fingerOn(int n, int ch) { for (auto &q : slot) if (q.key && q.note == n) q.ch = ch; }      /* the key n is played on this channel */
    void pressAt(int ch, float x) { pdTo[ch] = .48f * std::max(0.f, (x - .06f) / .94f); }
    void rock() { for (int c = 1; c < 17; c++) { pd[c] += (pdTo[c] - pd[c]) * .0096f; if (pd[c] < 1e-4f && pdTo[c] <= 0 && pd[c] > 0) { pd[c] = 0; press[c].still(0); } press[c].tick(rs, pdTo[c] > .005f); } }
    void down(int n, float v, int ch)
    {
        if (ch > 1) press[ch].still((int)(SR * .10f));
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
    void begin(int n)      /* the key sounds when it is pressed; the next stroke is the song's */
    {
        const bool moved = going && std::abs(n - root) >= 2; root = n; if (!going) { arm = drift = 0; strokes = 0; } going = true; high = false; if (!rolling) beat = 0; const double g = grid(); next = (long long)std::floor(g) + (rolling && g - std::floor(g) > .7 ? 2 : 1);      /* (a little early: that was the stroke of the next step) */
        for (int j = 0; j < NS; j++) if (slot[j].key || slot[j].ped) cut(j, 0, 42); const int i = jump(next - 1); if (moved && i >= 0) s[i].squeak = std::max(0.f, .22f + .22f * rnd(seed));      /* the hand moves along the winding */
    }
    void cut(int i, float ms, float how) { cutAt[i] = ticks + (long long)(ms * .001f * SR / STEP); cutBy[i] = how; }
    /* One stroke by somebody who has done this in small rooms with bad beer. No two are alike: the arm gets tired and angry again
     * (arm, over some bars), the first beat gets more, the octave is snapped and let go early, the low note often rings into it, now
     * and then a stroke lands on a string the left hand holds dead. He pushes a little ahead of the song and wavers (drift). */
    int jump(long long step)
    {
        const int per = octaves() == 2 ? 4 : 2, in = (int)(((step % (per * 4)) + per * 4) % (per * 4)); const bool h = high; const int n = h && root + 12 <= 108 ? root + 12 : root; clock++; up = h; strokes++;
        arm += -.10f * arm + .075f * rnd(seed); float v = rootVel * (1 + arm + .09f * rnd(seed)) * (h ? .80f + .11f * rnd(seed) : in == 0 ? 1.05f : in == per * 2 ? 1.02f : .95f) * (strokes == 1 ? .72f : 1.f /* (after a rest SQUEEZE lets the first one through) */); const float luck = .5f + .5f * rnd(seed);
        if (luck < .10f && strokes > 2) v = rootVel * 1.13f;      /* a dig */
        const bool chk = h && luck > .93f && strokes > 6 && !ghost && !dead; ghost = chk; if (chk) v *= .72f; v = std::max(.22f, std::min(1.12f, v));
        const int i = strike(n, root, v, rootCh, !h); s[i].to = s[i].f *= 1 + .0016f * rnd(seed) + .0009f * v; if (held == 0 && slot[i].key) { slot[i].key = false; slot[i].ped = true; }
        const float len = stepMs(); cutAt[i] = -1; if (chk) cut(i, 0, 75); else if (!dead) cut(i, len * (h ? .66f + .20f * rnd(seed) : 1.f + .15f * rnd(seed)), h ? 58 + 16 * rnd(seed) : 40 + 10 * rnd(seed));
        for (int j = 0; j < NS; j++) if (j != i && (slot[j].key || slot[j].ped) && cutAt[j] < 0) cut(j, 12, 42);
        drift += -.22f * drift + 2.6f * rnd(seed); const float most = std::min(13.f, .16f * len); late = std::max(-most, std::min(most, -2.2f + drift + 2.8f * rnd(seed) + (h ? 0.f : 2.4f))) / len;      /* of the next stroke, in steps */
        high = !high; return i;
    }
    void time()
    {
        ticks++; if (!k.latch) unlatch(); if (octaves() == 0) { if (going) for (auto &c : cutAt) c = -1; going = false; } else if (!going && held > 0) { going = true; high = false; arm = drift = late = 0; strokes = 0; root = order[held - 1]; if (!rolling) beat = 0; next = (long long)std::floor(grid()) + 1; }
        if (going) { const double g = grid(); if (g > (double)next + 1.2 || g < (double)next - 2.2) { const double fl = std::floor(g); next = (long long)fl + (g - fl < .3 && (float)(ticks - struck) * STEP / SR * 1000 > .5f * stepMs() ? 0 : 1); }      /* the song jumped (a loop) */
            if (g >= (double)next + late) { jump(next); next++; } }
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
    void quiet() { std::fill(pdTo, pdTo + 17, 0.f); std::fill(key, key + 128, UP); held = 0; pedal = slideKey = dead = octKey = going = false; for (int i = 0; i < NS; i++) { slot[i].key = slot[i].ped = false; s[i].rel = 60; } }
    float pulled(int i) const { const int ch = k.mpe ? slot[i].ch : 1; return bendAll * (ch > 1 ? bendCh[ch] : 1.f); }      /* by the wheel or sideways on an MPE key: the finger moves along on the picture */
    float bendOf(int i) const
    {
        const int ch = k.mpe ? slot[i].ch : 1, c = pd[ch] > pd[1] ? ch : 1; const float sh = pd[c] * press[c].at;
        return bendAll * (ch > 1 ? bendCh[ch] : 1.f) * (sh != 0 ? std::pow(2.f, sh / 12) : 1.f);
    }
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
        knobs(); time(); rock(); float d[STEP] {}; const float syn = k.mode == 2 ? .42f + .58f * k.synth : k.synth; float top = 0;
        for (int i = 0; i < NS; i++) { if (slot[i].note >= 0) if (const float now = hz(slot[i].note); std::fabs(now - slot[i].hz) > slot[i].hz * 1e-5f) { slot[i].hz = now; s[i].to = now; s[i].glide = .3f; }      /* a new scale: also what already sounds */
            s[i].bend = bendOf(i); s[i].run(sound, d); top = std::max(top, s[i].loud); }
        for (auto &x : d) x *= k.mode == 1 ? .30f : k.mode == 2 ? .52f : .50f;
        board.run(d, L, R); for (int i = 0; i < NS; i++) u[i].run(s[i].f * s[i].bent, s[i].loud, slot[i].key || slot[i].ped, syn * .85f, L, R); board.room(L, R);
        for (int j = 0; j < 4; j++) { const int i = s[j + 4].loud > s[j].loud ? j + 4 : j; loud[j] = s[i].loud; fret[j] = std::max(0.f, 12 * std::log2(s[i].f * pulled(i) / s[i].open)); } level = top;
    }
};
}
