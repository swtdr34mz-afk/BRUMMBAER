/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (BRUMMBAER) */
/* A bass high above a city at night. It is one rendered 3D model in two pictures, dark and with its lights on, plus the lever of the mute (tools/design);
 * this code turns the marks on the knobs, moves the lever, lets the lights breathe with the sound and the strings swing. */
#pragma once
#include "../common/SwtdPicture.h"
#include "PluginProcessor.h"
#include "Pictures.h"
#include "SwtdKofi.h"
#include "SwtdHelp.h"
#include "SwtdWelcome.h"
#include "SectionZoom.h"

namespace bb_ui {
class Panel;
class Control : public juce::Component      /* a knob, or the lever of the mute */
{
public:
    Control(Panel &, int param, int at);
    void paint(juce::Graphics &) override; bool hitTest(int, int) override;
    void mouseDown(const juce::MouseEvent &) override; void mouseDrag(const juce::MouseEvent &) override; void mouseUp(const juce::MouseEvent &) override; void mouseDoubleClick(const juce::MouseEvent &) override;
    void mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &) override; void mouseEnter(const juce::MouseEvent &) override; void mouseExit(const juce::MouseEvent &) override;
    void tick(); const int param, at;
private:
    float now() const; Panel &panel; float start = 0, drawn = -1; bool open = false, learning = false;
};
class Lamp : public juce::Component       /* PICK, OCTAVE, LATCH, MONO, LEGATO, SLIDE, SPONGE, MPE */
{
public:
    Lamp(Panel &, int param); juce::String text() const; void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override; void tick(float dt); const int param;
private:
    Panel &panel; int step = 0; float glow = -1, shown = -1; bool learning = false;
};
class Shine : public juce::Component      /* a light on the bass: a pickup's strip, an opening */
{
public:
    Shine(Panel &, int which); void paint(juce::Graphics &) override; void tick(float dt); juce::Image im; const int which;
private:
    Panel &panel; float glow = 0, shown = -1;
};
class Strings : public juce::Component    /* what swings */
{
public:
    explicit Strings(Panel &); void paint(juce::Graphics &) override; void tick(float dt);
private:
    Panel &panel; float swing[4] {}, fret[4] {}, phase = 0, due = 0; bool was = false;
};
class Help : public swtd::HelpButton { public: using swtd::HelpButton::HelpButton; void paint(juce::Graphics &) override; };
class Panel : public juce::Component, private juce::Timer
{
public:
    static constexpr int W = 1500, H = 1020;
    explicit Panel(BassProcessor &);
    void paint(juce::Graphics &) override; void mouseDown(const juce::MouseEvent &) override;
    void step(int dir); void askName(); juce::String at(juce::Point<int>) const;
    juce::String soundName() const { const auto u = proc.userName(); return u.isNotEmpty() ? u : proc.getProgramName(proc.program); }
    void fit(double scale, double near = 0); static std::vector<szoom::Section> sections();
    void show(int p); void say(const juce::String &t, double ms = 1300); void set(int p, float v); void tick(float dt);
    juce::Font font(float h, float kern = .06f) const { return juce::Font(juce::FontOptions(face)).withHeight(h).withExtraKerningFactor(kern); }
    BassProcessor &proc; juce::Typeface::Ptr face; juce::Image lever;
    juce::OwnedArray<Control> controls; juce::OwnedArray<Lamp> lamps; juce::OwnedArray<Shine> shines; Strings strings; swtd::KofiButton kofi; Help help { "brummbaer" };
private:
    void timerCallback() override; void menu(); void done(bool keep); juce::Image picture, tag; double made = 0;
    juce::TextEditor entry; int shown = -1; juce::String seen, note; double noteEnd = 0, last = 0;
};
}
class BassEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit BassEditor(BassProcessor &);
    ~BassEditor() override;
    void paint(juce::Graphics &g) override { g.fillAll(juce::Colour(0xff060708)); }
    void resized() override;
    void sharp() { stopTimer(); timerCallback(); timerCallback(); }
    bb_ui::Panel panel;
    szoom::Driver zoom;                      /* (after the panel: gone before it) */
    juce::Component *welcomeCard() const { return card.get(); }
private:
    void timerCallback() override; double wanted() const; void zoomable();
    std::unique_ptr<swtd::Tips> tips; std::unique_ptr<swtd::ValueEntry> values; std::unique_ptr<welcome::Card> card;
    BassProcessor &proc; bool ready = false; double nearBefore = 0;
    swtd::SoftWindow softWindow { *this };      /* Windows: drawn in software (SwtdPicture.h) */
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(BassEditor)
};
