/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (BRUMMBAER) */
#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <atomic>
#include "player.h"
#include "guard.h"
#include "SwtdMidiLearn.h"
#include "MpeEar.h"
#include "SwtdTuning.h"

namespace bbp {
enum Param { MODE, PICKUP, VOL, TONE, MUTE, COMP, DRIVE, SYNTH, SPACE, WOW, NOISE, SPONGE, LEGATO, SLIDE, MPE, PICK, OCTAVE, MONO, LATCH, NPARAM };
juce::String shownAs(int param, float value);
inline bool ofTheSound(int p) { return p != VOL && p != MPE; }
inline bool isChoice(int p) { return p <= PICKUP || p >= SPONGE; }
struct Def { const char *id, *name; float lo, hi, def; };
inline const Def DEF[NPARAM] = {
    { "mode", "MODE", 0, 2, 0 }, { "pickup", "PICKUP", 0, 3, 0 }, { "vol", "VOLUME", -30, 12, 0 }, { "tone", "TONE", 0, 1, 1 }, { "mute", "MUTE", 0, 1, 0 },
    { "comp", "SQUEEZE", 0, 1, 0 }, { "drive", "DRIVE", 0, 1, 0 }, { "synth", "SYNTH", 0, 1, 0 }, { "space", "SPACE", 0, 1, 0 }, { "wow", "WOW", 0, 1, 0 }, { "noise", "NOISE", 0, 1, .5f },
    { "sponge", "SPONGE", 0, 1, 0 }, { "legato", "LEGATO", 0, 1, 0 }, { "slide", "SLIDE", 0, 1, 0 }, { "mpe", "MPE", 0, 1, 0 }, { "pick", "PICK", 0, 1, 0 }, { "octave", "OCTAVE", 0, 2, 0 }, { "mono", "MONO", 0, 1, 0 }, { "latch", "LATCH", 0, 1, 0 } };
/* MUTE as the lever shows it (OFF 0, LIGHT in the middle, HEAVY 1) and as the string feels it */
inline float feltOf(float lever) { return lever < .5f ? .66f * lever : .33f + 1.34f * (lever - .5f); }
inline float leverOf(float felt) { return felt < .33f ? felt / .66f : .5f + (felt - .33f) / 1.34f; }
struct Set { int p; float v; };
struct Preset { const char *name; std::vector<Set> set; };
inline const std::vector<Preset> &presets()
{
    static const std::vector<Preset> p {
        { "INIT", {} },
        { "BASEMENT 66", { { PICKUP, 1 }, { TONE, .62f }, { MUTE, .5f }, { COMP, .42f }, { DRIVE, .14f }, { NOISE, .55f } } },
        { "LAST TRAIN", { { MODE, 1 }, { PICKUP, 1 }, { COMP, .30f }, { DRIVE, .20f }, { TONE, .88f }, { SPACE, .06f } } },
        { "ORANGE SKY", { { MODE, 2 }, { PICKUP, 0 }, { TONE, .80f }, { SYNTH, .34f }, { SPACE, .42f }, { WOW, .24f }, { COMP, .22f }, { NOISE, .30f } } } };
    return p;
}
}
class BassProcessor : public juce::AudioProcessor, public swtd::MidiLearnHost
{
public:
    swtd::MidiLearn midiLearn;
    swtd::MidiLearn &getMidiLearn() override { return midiLearn; }
    BassProcessor();
    ~BassProcessor() override { apvts.removeParameterListener("mpe", &ear); }
    void prepareToPlay(double, int) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout &) const override;
    void processBlock(juce::AudioBuffer<float> &, juce::MidiBuffer &) override;
    using AudioProcessor::processBlock;
    juce::AudioProcessorEditor *createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "BRUMMBAER"; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    bool supportsMPE() const override { return true; }
    double getTailLengthSeconds() const override { return 8.0; }
    int getNumPrograms() override { return (int)bbp::presets().size(); }
    int getCurrentProgram() override { return program; }
    void setCurrentProgram(int) override;
    const juce::String getProgramName(int i) override { return i >= 0 && i < getNumPrograms() ? bbp::presets()[(size_t)i].name : ""; }
    void changeProgramName(int, const juce::String &) override {}
    void getStateInformation(juce::MemoryBlock &) override;
    void setStateInformation(const void *, int) override;
    juce::RangedAudioParameter *param(int p) const { return params[p]; }
    float value(int p) const { return raw[p]->load(); }
    int choice(int p) const { return juce::roundToInt(value(p)); }
    void letGoOfMuteKey() { forget = true; }      /* the lever was moved: it counts again, not the low key */
    swtd::MpeEar ear; bool mpe() const { return value(bbp::MPE) > .5f || ear.found; }      /* the lamp, or an MPE keyboard that was noticed */
    juce::String userName() const { const juce::ScopedLock l(nameLock); return user; }
    void setUserName(const juce::String &n) { const juce::ScopedLock l(nameLock); user = n; }
    bb::Player player;
    double uiScale = 0.0;
    std::atomic<int> program { 0 };
    juce::AudioProcessorValueTreeState apvts;
private:
    swtd::Tuning tuning;                /* M1CR0 or another MTS-ESP master sets the scale */
    static juce::AudioProcessorValueTreeState::ParameterLayout layout();
    void handle(const juce::MidiMessage &); void mpeFound(); void more(); void controls();
    ss::Guard guard; int asleep = 1 << 20; std::atomic<bool> forget { false }; float muteWas = -1;
    /* the strings swing at 48 kHz; what the host wants is read from them with a 32 point filter */
    std::vector<float> ring[2], sincs; juce::int64 wrote = 0; double readAt = 0, stepBy = 1; bool same = true; float vol = 1;
    juce::RangedAudioParameter *params[bbp::NPARAM] {}; std::atomic<float> *raw[bbp::NPARAM] {};
    juce::CriticalSection nameLock; juce::String user;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BassProcessor)
};
