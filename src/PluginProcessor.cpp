/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (BRUMMBAER) */
#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace bbp;
namespace { constexpr int RING = 8192, TAP = 32, PHASE = 512; constexpr float LEVEL = .34f; }

juce::String bbp::shownAs(int p, float v)
{
    const int i = juce::roundToInt(v);
    if (p == MODE) { const char *n[] = { "VINTAGE", "MODERN", "OFFWORLD" }; return n[juce::jlimit(0, 2, i)]; }
    if (p == PICKUP) { const char *n[] = { "NECK", "BOTH", "BRIDGE", "GROWL" }; return n[juce::jlimit(0, 3, i)]; }
    if (p == OCTAVE) { const char *n[] = { "OFF", "1/8", "1/16" }; return n[juce::jlimit(0, 2, i)]; }
    if (isChoice(p)) return v > .5f ? "ON" : "OFF";
    if (p == VOL) return (v > .05f ? "+" : "") + juce::String(v, 1) + " dB";
    if (p == MUTE) { if (v < .004f) return "OFF"; if (std::abs(v - .5f) < .004f) return "LIGHT"; if (v > .996f) return "HEAVY"; }
    return juce::String(10 * v, 1);
}
juce::AudioProcessorValueTreeState::ParameterLayout BassProcessor::layout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int p = 0; p < NPARAM; p++) {
        auto &d = DEF[p]; const juce::ParameterID id { d.id, 1 }; const auto name = juce::String(d.name).toLowerCase();
        if (isChoice(p)) { juce::StringArray a; for (int i = 0; i <= (int)d.hi; i++) a.add(shownAs(p, (float)i)); l.add(std::make_unique<juce::AudioParameterChoice>(id, name, a, (int)d.def)); continue; }
        l.add(std::make_unique<juce::AudioParameterFloat>(id, name, juce::NormalisableRange<float>(d.lo, d.hi), d.def, juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction([p](float v, int) { return shownAs(p, v); })
            .withValueFromStringFunction([p](const juce::String &t) { const auto u = t.trim().toUpperCase(); if (p == MUTE) { if (u == "OFF") return 0.f; if (u == "LIGHT") return .5f; if (u == "HEAVY") return 1.f; } return p == VOL ? t.getFloatValue() : t.getFloatValue() / 10; })));
    }
    return l;
}
BassProcessor::BassProcessor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)), apvts(*this, nullptr, "BRUMMBAER", layout())
{
    for (int p = 0; p < NPARAM; p++) { params[p] = apvts.getParameter(DEF[p].id); raw[p] = apvts.getRawParameterValue(DEF[p].id); } apvts.addParameterListener("mpe", &ear);
    player.prepare();
}
bool BassProcessor::isBusesLayoutSupported(const BusesLayout &l) const { auto o = l.getMainOutputChannelSet(); return o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo(); }
void BassProcessor::prepareToPlay(double sr, int)
{
    player.prepare(); controls(); same = std::abs(sr - 48000.0) < .5; stepBy = 48000.0 / sr; for (auto &r : ring) r.assign(RING, 0.f); wrote = 0; readAt = 0;
    const double cut = juce::jmin(1.0, sr / 48000.0) * .94; sincs.assign((PHASE + 1) * TAP, 0.f);
    for (int p = 0; p <= PHASE; p++) {
        double sum = 0;
        for (int t = 0; t < TAP; t++) { const double x = t - (TAP / 2 - 1) - (double)p / PHASE, y = juce::MathConstants<double>::pi * x * cut, w = .5 + .5 * std::cos(juce::MathConstants<double>::pi * juce::jlimit(-1.0, 1.0, x / (TAP / 2))); const double v = (std::abs(y) < 1e-9 ? 1.0 : std::sin(y) / y) * w; sincs[(size_t)(p * TAP + t)] = (float)v; sum += v; }
        for (int t = 0; t < TAP; t++) sincs[(size_t)(p * TAP + t)] /= (float)sum;
    }
    guard.prepare((float)sr, .74f); vol = juce::Decibels::decibelsToGain(value(VOL), -30.0f); asleep = 1 << 20; forget = false;
    setLatencySamples((int)(sr * .002) + (same ? 0 : (int)(TAP / 2 / stepBy)));
}
void BassProcessor::controls()
{
    auto &k = player.k; k.mode = choice(MODE); k.pickup = choice(PICKUP); k.tone = value(TONE); k.comp = value(COMP); k.drive = value(DRIVE); k.synth = value(SYNTH); k.space = value(SPACE); k.wow = value(WOW); k.noise = value(NOISE);
    k.sponge = value(SPONGE) > .5f; k.legato = value(LEGATO) > .5f; k.slide = value(SLIDE) > .5f; if (const bool on = mpe(); on != k.mpe) { k.mpe = on; std::fill(player.pdTo, player.pdTo + 17, 0.f); } k.pick = value(PICK) > .5f; k.oct = choice(OCTAVE); k.mono = value(MONO) > .5f; k.latch = value(LATCH) > .5f; const float m = value(MUTE); k.mute = feltOf(m); if (std::abs(m - muteWas) > 1e-5f || forget.exchange(false)) { muteWas = m; player.keyMute = -1; }
}
void BassProcessor::more()
{
    float L[bb::STEP] {}, R[bb::STEP] {}; controls(); if (player.sounding()) asleep = 0; else if (asleep < 1 << 20) asleep++;
    if (asleep < 1500 * 10) player.run(L, R); else { player.knobs(); player.level = 0; }
    bool sane = true; for (int i = 0; i < bb::STEP; i++) { const auto k = (size_t)((wrote + i) & (RING - 1)); sane &= std::isfinite(L[i]) && std::isfinite(R[i]); ring[0][k] = sane ? L[i] * LEVEL : 0; ring[1][k] = sane ? R[i] * LEVEL : 0; }
    wrote += bb::STEP; if (!sane) player.prepare();
}
/* an MPE keyboard was noticed while MPE was off: every finger that is down gets its own string, and its bend with it */
void BassProcessor::mpeFound()
{
    auto &p = player; p.bendAll = 1; p.pressAt(1, 0); for (int c = 2; c < 17; c++) { p.bendCh[c] = std::pow(2.f, 48 * ear.bend[c] / 12); if (ear.note[c] >= 0) p.fingerOn(ear.note[c], c); }
}
void BassProcessor::handle(const juce::MidiMessage &m)
{
    auto &p = player; const int ch = juce::jlimit(1, 16, m.getChannel()); const bool own = mpe() && ch > 1;
    if (m.isNoteOn()) { const int n = m.getNoteNumber(); if (n >= bb::LOWEST && tuning.skips(n)) return; asleep = 0; p.on(n, m.getFloatVelocity(), own ? ch : 1); }
    else if (m.isNoteOff()) p.off(m.getNoteNumber());
    else if (m.isPitchWheel()) { const float x = (float)(m.getPitchWheelValue() - 8192) / 8192.f; if (own) p.bendCh[ch] = std::pow(2.f, 48 * x / 12); else p.bendAll = std::pow(2.f, 2 * x / 12); }
    else if (m.isChannelPressure()) p.pressAt(own ? ch : 1, (float)m.getChannelPressureValue() / 127.f); else if (m.isAftertouch()) p.pressAt(own ? ch : 1, (float)m.getAfterTouchValue() / 127.f);
    else if (m.isAllSoundOff() || m.isAllNotesOff()) p.quiet();
    else if (m.isController()) { const float x = (float)m.getControllerValue() / 127.f; const int c = m.getControllerNumber(); if (c == 1) p.wheel = x; else if (c == 64 || c == 121) p.hold(c == 64 && x >= .5f); else if (c == 65 || c == 68) p.slideKey = x >= .5f; }
}
void BassProcessor::processBlock(juce::AudioBuffer<float> &buf, juce::MidiBuffer &midi)
{
    juce::ScopedNoDenormals nd; const int n = buf.getNumSamples(); tuning.update(); player.semis = tuning.semis; controls();
    float *l = buf.getNumChannels() > 0 ? buf.getWritePointer(0) : nullptr, *r = buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr; if (l == nullptr) return;
    const float to = juce::Decibels::decibelsToGain(value(VOL), -30.0f), kv = 1 - std::exp(-1.f / (.02f * (float)getSampleRate()));
    auto out = [&](int from, int till) {
        for (int i = from; i < till; i++) {
            float x, y; const auto k = (juce::int64)readAt;
            if (same) { while (wrote <= k) more(); x = ring[0][(size_t)(k & (RING - 1))]; y = ring[1][(size_t)(k & (RING - 1))]; readAt += 1; }
            else { while (wrote <= k + TAP) more(); const double f = (readAt - (double)k) * PHASE; const int p = (int)f; const float w = (float)(f - p); const float *a = &sincs[(size_t)(p * TAP)], *b = p < PHASE ? a + TAP : a; x = y = 0; for (int t = 0; t < TAP; t++) { const float c = a[t] + w * (b[t] - a[t]); const auto q = (size_t)((k + t) & (RING - 1)); x += c * ring[0][q]; y += c * ring[1][q]; } readAt += stepBy; }
            vol += (to - vol) * kv; x *= vol; y *= vol; guard.run(x, y); auto safe = [](float v) { return v > .9f ? .9f + .07f * std::tanh((v - .9f) / .07f) : v < -.9f ? -.9f + .07f * std::tanh((v + .9f) / .07f) : v; }; x = safe(x); y = safe(y);
            if (r != nullptr) { l[i] = x; r[i] = y; } else l[i] = .5f * (x + y);
        } };
    /* where the song is when the next stroke of the engine is heard */
    const bool rolled = player.rolling; player.rolling = false; if (auto *h = getPlayHead()) if (const auto at = h->getPosition()) { if (const auto b = at->getBpm(); b && *b > 1) player.bpm = juce::jlimit(20.0, 999.0, *b); if (const auto q = at->getPpqPosition(); q && at->getIsPlaying()) { player.rolling = true; player.beat = *q + ((double)wrote - readAt) / 48000.0 * player.bpm / 60; } }
    if (rolled && !player.rolling) player.unlatch();      /* the song stops: what LATCH holds stops too */
    int pos = 0; for (const auto meta : midi) { const int at = juce::jlimit(0, n, meta.samplePosition); if (at > pos) { out(pos, at); pos = at; } if (meta.numBytes > 3) continue; const auto m = meta.getMessage(); if (ear.hear(m, value(MPE) > .5f)) mpeFound(); if (!midiLearn.handle(m, *this, mpe() && m.getChannel() > 1)) handle(m); }
    if (pos < n) out(pos, n); for (int ch = 2; ch < buf.getNumChannels(); ch++) buf.clear(ch, 0, n);
}
void BassProcessor::setCurrentProgram(int i)
{
    if (i < 0 || i >= getNumPrograms()) return;
    program = i; setUserName({}); float v[NPARAM]; for (int p = 0; p < NPARAM; p++) v[p] = DEF[p].def; for (auto &s : presets()[(size_t)i].set) v[s.p] = s.v;
    for (int p = 0; p < NPARAM; p++) if (ofTheSound(p)) params[p]->setValueNotifyingHost(params[p]->convertTo0to1(v[p])); forget = true;
}
void BassProcessor::getStateInformation(juce::MemoryBlock &dest)
{
    auto st = apvts.copyState(); st.setProperty("uiScale", uiScale, nullptr); st.setProperty("program", program.load(), nullptr); st.setProperty("user", userName(), nullptr); st.setProperty("mpeEar", ear.willing(), nullptr); if (ear.tell) if (auto q = st.getChildWithProperty("id", "mpe"); q.isValid()) q.setProperty("value", 1.0f, nullptr); midiLearn.save(st, *this);
    if (auto x = st.createXml()) copyXmlToBinary(*x, dest);
}
void BassProcessor::setStateInformation(const void *data, int size)
{
    if (auto x = getXmlFromBinary(data, size)) if (x->hasTagName(apvts.state.getType())) { auto t = juce::ValueTree::fromXml(*x); uiScale = (double)t.getProperty("uiScale", 0.0); program = juce::jlimit(0, getNumPrograms() - 1, (int)t.getProperty("program", 0)); setUserName(t.getProperty("user", "").toString()); midiLearn.load(t, *this); for (int p = PICK; p < NPARAM; p++) if (!t.getChildWithProperty("id", DEF[p].id).isValid()) t.appendChild(juce::ValueTree("PARAM", { { "id", DEF[p].id }, { "value", DEF[p].def } }), nullptr); /* (a project from before 1.4) */ ear.begin(); apvts.replaceState(t); ear.end((bool)t.getProperty("mpeEar", false)); }
}
juce::AudioProcessorEditor *BassProcessor::createEditor() { return new BassEditor(*this); }
juce::AudioProcessor *JUCE_CALLTYPE createPluginFilter() { return new BassProcessor(); }
