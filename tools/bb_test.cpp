/* the plugin without a DAW: start values, tuning, the mute, slurs and slides, chords, levels, wild playing, the state; the window as a picture */
#include "../src/PluginEditor.h"
#include "../src/UserPresets.h"
#include "../src/WindowSize.h"
#include <iostream>
#include <cstdlib>
#include <new>
static thread_local bool playing = false; static thread_local int asked = 0;
void *operator new(std::size_t n) { if (playing) asked++; if (void *q = std::malloc(n ? n : 1)) return q; throw std::bad_alloc(); }
void *operator new[](std::size_t n) { return operator new(n); }
void operator delete(void *q) noexcept { std::free(q); }
void operator delete[](void *q) noexcept { std::free(q); }
void operator delete(void *q, std::size_t) noexcept { std::free(q); }
void operator delete[](void *q, std::size_t) noexcept { std::free(q); }
using namespace bbp; using MM = juce::MidiMessage;
int main(int argc, char **argv)
{
    juce::ScopedJuceInitialiser_GUI gui; int bad = 0; auto ok = [&](bool c, const juce::String &n) { std::cout << (c ? "ok   " : "FAIL ") << n << "\n"; if (!c) bad++; };
    BassProcessor p; double sr = 48000; p.setPlayConfigDetails(0, 2, sr, 256); p.prepareToPlay(sr, 256);
    for (int i = 0; i < NPARAM; i++) ok(std::abs(p.value(i) - DEF[i].def) < .01f, juce::String("start value ") + DEF[i].id);
    std::vector<float> rec, right; bool finite = true;
    auto run = [&](double s, juce::MidiBuffer m) { juce::AudioBuffer<float> b(2, 256); rec.clear(); right.clear(); float pk = 0; for (int i = 0; i < s * sr / 256; i++) { playing = true; p.processBlock(b, m); playing = false; m.clear(); for (int j = 0; j < 256; j++) { const float x = b.getSample(0, j), y = b.getSample(1, j); finite &= std::isfinite(x) && std::isfinite(y); pk = juce::jmax(pk, std::abs(x), std::abs(y)); rec.push_back(x); right.push_back(y); } } return pk; };
    auto one = [](std::initializer_list<MM> l) { juce::MidiBuffer b; for (auto &m : l) b.addEvent(m, 0); return b; }; auto on = [](int n, float v, int c = 1) { return MM::noteOn(c, n, v); }; auto off = [](int n, int c = 1) { return MM::noteOff(c, n); };
    auto rms = [&](double a, double b) { double e = 1e-14; size_t n = 1; for (size_t i = (size_t)(a * sr); i < rec.size() && (double)i < b * sr; i++, n++) e += rec[i] * rec[i]; return 10 * std::log10(e / (double)n); };
    auto set = [&](int q, float v) { p.param(q)->setValueNotifyingHost(p.param(q)->convertTo0to1(v)); }; auto fresh = [&](int prog = 0) { p.setCurrentProgram(prog); set(MPE, 0); set(VOL, 0); p.prepareToPlay(sr, 256); };
    /* the pitch: the best period near the wanted one */
    auto cents = [&](double note, double from) { const double T = sr / (440 * std::pow(2, (note - 69) / 12.0)); const size_t a = (size_t)(from * sr), n = (size_t)(sr * .3); double best = -1, at = 0; const int per = juce::jlimit(1, 6, (int)(sr * .12 / T));      /* (more periods: 60 cents would reach the next one) */ auto val = [&](double t) { const size_t k = (size_t)t; const double f = t - (double)k; double s = 0, e1 = 0, e2 = 0; for (size_t i = a; i < a + n && i + k + 1 < rec.size(); i++) { const double y = rec[i + k] * (1 - f) + rec[i + k + 1] * f; s += rec[i] * y; e1 += rec[i] * rec[i]; e2 += y * y; } return s / std::sqrt(e1 * e2 + 1e-20); };
        for (double c = -60; c <= 60; c += 2) { const double v = val(per * T * std::pow(2, c / 1200)); if (v > best) { best = v; at = c; } } return -at; };
    for (double rate : { 44100.0, 48000.0, 96000.0 }) { sr = rate; p.setPlayConfigDetails(0, 2, rate, 256); for (int n : { 28, 33, 40, 47, 55, 60 }) { fresh(); run(1.2, one({ on(n, .7f) })); const double c = cents(n, .5); ok(std::abs(c) < 6, juce::String((int)rate) + " Hz, key " + juce::String(n) + ": " + juce::String(c, 0) + " cents"); } }
    sr = 48000; p.setPlayConfigDetails(0, 2, sr, 256);
    /* the mute: each step shorter and duller, also on a note that already rings, for felt and sponge, in all modes */
    for (int mode = 0; mode < 3; mode++) for (int sp = 0; sp < 2; sp++) { double l[3]; for (int q = 0; q < 3; q++) { fresh(); set(MODE, (float)mode); set(SPACE, 0); set(SPONGE, (float)sp); set(MUTE, .5f * (float)q); run(.1, {}); run(1, one({ on(33, .8f) })); l[q] = rms(.5, .7) - rms(.02, .12); } ok(l[1] < l[0] - (mode == 2 ? 1 : 4) && l[2] < l[1] - (mode == 2 ? 1 : 6), shownAs(MODE, (float)mode) + (sp ? " sponge" : " felt") + ": OFF " + juce::String(l[0], 0) + ", LIGHT " + juce::String(l[1], 0) + ", HEAVY " + juce::String(l[2], 0) + " dB after 0.6 s"); }
    { fresh(); run(.5, one({ on(33, .8f) })); const double a = rms(.3, .5); run(.6, one({ MM::controllerEvent(1, 1, 127) })); const double b = rms(.4, .6); run(.1, one({ MM::controllerEvent(1, 1, 0) })); ok(b < a - 25, "the wheel mutes a ringing note: " + juce::String(a, 0) + " to " + juce::String(b, 0)); }
    { fresh(); run(.1, one({ on(14, .8f) })); const float h = p.player.muteNow; set(MUTE, .5f); run(.05, {}); const float l = p.player.muteNow; ok(h > .95f && std::abs(l - .33f) < .02f, "a low key sets the mute, the lever takes it back"); }
    /* bound: no new pluck, right pitch; a slide passes through what lies between; a first note never slides */
    for (int way = 0; way < 3; way++) { fresh(); if (way == 0) set(LEGATO, 1); else if (way == 1) set(SLIDE, 1); else run(.05, one({ on(16, .8f) })); run(.5, one({ on(33, .8f) })); const double c0 = cents(33, .15); run(.9, one({ on(38, .8f) })); const double c = cents(38, .5); int n = 0; for (auto &q : p.player.s) n += q.loud > 1e-3f; run(.8, one({ off(38) })); const double back = cents(33, .4); ok(n == 1 && std::abs(c0) < 8 && std::abs(c) < 8 && std::abs(back) < 8, juce::String(way == 0 ? "LEGATO" : way == 1 ? "SLIDE" : "E-1") + ": one string, " + juce::String(c0, 0) + " / " + juce::String(c, 0) + " / back " + juce::String(back, 0) + " cents"); }
    { fresh(); std::vector<int> ch { 28, 35, 40, 44, 47, 52, 56, 59 }; juce::MidiBuffer m; for (int n : ch) m.addEvent(on(n, .8f), 0); const float k = run(.8, m); int held = 0; for (int n : ch) for (auto &q : p.player.slot) held += q.key && q.note == n; ok(held == 8 && k < .97f, "eight keys, all sound: " + juce::String(k, 2)); }
    { fresh(); run(.4, one({ on(40, .8f) })); run(.6, one({ off(40) })); ok(rms(.3, .5) < -55, "let go: quiet, " + juce::String(rms(.3, .5), 0) + " dB"); fresh(); run(.4, one({ MM::controllerEvent(1, 64, 127), on(40, .8f) })); run(.5, one({ off(40) })); const double a = rms(.3, .5); run(.6, one({ MM::controllerEvent(1, 64, 0) })); ok(a > -40 && rms(.4, .6) < -55, "the pedal holds and lets go"); }
    { fresh(); set(MPE, 1); run(.2, one({ MM::pitchWheel(2, 8192 + 8192 * 2 / 48), on(33, .8f, 2), on(45, .8f, 3) })); float f1 = 0, f2 = 0; for (int i = 0; i < bb::NS; i++) if (p.player.slot[i].key) (p.player.slot[i].note == 33 ? f1 : f2) = 12 * std::log2(p.player.s[i].bent); ok(std::abs(f1 - 2) < .05f && std::abs(f2) < .01f, "MPE bends one string: " + juce::String(f1, 2) + " / " + juce::String(f2, 2)); }
    { fresh(); set(MODE, 2); run(1, one({ on(33, .9f) })); double a = 0, b = 0, d = 0; for (size_t i = 0; i < rec.size(); i++) { a += rec[i] * rec[i]; b += right[i] * right[i]; d += rec[i] * right[i]; } ok(std::abs(10 * std::log10(a / b)) < 1.5, "OFFWORLD stays in the middle: " + juce::String(10 * std::log10(a / b), 1) + " dB, likeness " + juce::String(d / std::sqrt(a * b), 2)); }
    /* how loud: every sound, soft and hard */
    for (int i = 0; i < p.getNumPrograms(); i++) { fresh(i); const float s = run(.6, one({ on(33, .35f) })); fresh(i); const float h = run(.6, one({ on(33, 1.f) })); ok(h < .74f && h > .15f && s < h * .75f, p.getProgramName(i) + ": soft " + juce::String(s, 2) + ", hard " + juce::String(h, 2)); }
    /* wild: every knob anywhere, keys everywhere */
    { juce::Random z(4); float pk = 0; fresh(); for (int i = 0; i < 260; i++) { juce::MidiBuffer m; for (int q = 0; q < 4; q++) { const int n = z.nextInt(100); m.addEvent(z.nextBool() ? on(n, z.nextFloat() * .99f + .01f) : off(n), z.nextInt(256)); } m.addEvent(MM::pitchWheel(1, z.nextInt(16384)), 9); m.addEvent(MM::controllerEvent(1, z.nextBool() ? 1 : 64, z.nextInt(128)), 5); const int q = z.nextInt(NPARAM); if (q != VOL) p.param(q)->setValueNotifyingHost(z.nextFloat()); pk = juce::jmax(pk, run(.06, m)); } ok(finite && pk <= .98f, "wild playing: " + juce::String(pk, 2)); juce::MidiBuffer m; m.addEvent(MM::allNotesOff(1), 0); m.addEvent(MM::controllerEvent(1, 64, 0), 0); run(.1, m); fresh(); run(.5, {}); ok(rms(0, .5) < -90, "and silent afterwards"); }
    ok(asked == 0, "no memory asked for while playing: " + juce::String(asked));
    { fresh(); const auto t0 = juce::Time::getMillisecondCounterHiRes(); set(MODE, 2); juce::MidiBuffer m; for (int n : { 28, 35, 40, 44 }) m.addEvent(on(n, .8f), 0); run(10, m); const double c = (juce::Time::getMillisecondCounterHiRes() - t0) / 100; ok(c < 25, "load, four notes in OFFWORLD: " + juce::String(c, 1) + " %"); }
    { fresh(3); set(MUTE, .3f); juce::MemoryBlock b; p.getStateInformation(b); BassProcessor q; q.setStateInformation(b.getData(), (int)b.getSize()); bool same = true; for (int i = 0; i < NPARAM; i++) same &= std::abs(q.value(i) - p.value(i)) < 1e-4f; ok(same && q.program == 3, "the project comes back"); }
    { bool same = true; for (int q : { TONE, MUTE, DRIVE, VOL }) for (float v : { 0.f, .3f, .5f, 1.f }) same &= std::abs(p.param(q)->getValueForText(p.param(q)->getText(v, 20)) - v) < .012f; ok(same, "a typed value means the same"); }
    if (argc > 1) {
        const juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile(argv[1]); dir.createDirectory(); fresh(); p.uiScale = 1; std::unique_ptr<BassEditor> e(dynamic_cast<BassEditor *>(p.createEditor())); if (auto *c = e->welcomeCard()) c->setVisible(false); e->setSize(1500, 1020); e->sharp();
        auto shot = [&](const juce::String &n, float s = 1) { for (int i = 0; i < 40; i++) e->panel.tick(.033f); auto im = e->createComponentSnapshot(e->getLocalBounds(), true, s); auto f = dir.getChildFile(n + ".png"); f.deleteFile(); juce::FileOutputStream o(f); juce::PNGImageFormat().writeImageToStream(im, o); };
        shot("panel"); run(.05, one({ on(28, .9f), on(40, .8f) })); set(MUTE, .5f); set(PICKUP, 1); set(MODE, 2); set(LEGATO, 1); run(.03, {}); shot("playing"); set(PICKUP, 3); set(MUTE, 1); set(SPONGE, 1); set(SLIDE, 1); set(MPE, 1); for (int q = 0; q < NPARAM; q++) if (!isChoice(q)) p.param(q)->setValueNotifyingHost(1); run(.03, {}); shot("all-up");
        /* no control lies on another, each is hit where it is seen */
        juce::Array<juce::Component *> all; for (auto *c : e->panel.controls) all.add(c); for (auto *c : e->panel.lamps) all.add(c); all.add(&e->panel.help); all.add(&e->panel.kofi); int wrong = 0; for (auto *c : all) { const auto m = c->getBounds().getCentre(); if (e->panel.getComponentAt(m) != c) { wrong++; std::cout << "covered: " << c->getTitle() << "\n"; } } ok(wrong == 0, "every control can be reached");
    }
    std::cout << (bad ? "FAILED " + juce::String(bad) : juce::String("all good")) << "\n"; return bad ? 1 : 0;
}
