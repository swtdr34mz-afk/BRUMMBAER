/* SPDX-License-Identifier: GPL-3.0-or-later
 * Copyright (C) 2026 swtdr34mz (BRUMMBAER) */
#include "PluginEditor.h"
#include "SwtdGesture.h"
#include "WindowSize.h"
#include "UserPresets.h"
#include "TipsText.h"
#include "ManualText.h"
#include "Places.h"
using namespace bb_ui; using namespace bbp; using juce::Colour;
namespace {
const Colour ICE(0xffbff4ff), GLOW(0xff39d2f5), AMBER(0xffffa062), PRINT(0xffb4afa2);
constexpr int AT[11] = { VOL, TONE, PICKUP, MODE, COMP, DRIVE, SYNTH, SPACE, WOW, NOISE, SWING }, LEVER = 11;
const juce::Rectangle<int> DISPLAY(562, 879, 376, 42), PREV(562, 879, 34, 42), NEXT(904, 879, 34, 42), NAME(596, 879, 308, 42), SAVE(442, 885, 76, 30);
juce::Point<float> pt(places::At a) { return { a.x, a.y }; }
void glowText(juce::Graphics &g, const juce::String &t, juce::Rectangle<float> r, Colour c, Colour halo, juce::Justification j = juce::Justification::centred) { for (int i = 0; i < 8; i++) { const float q = (float)i * juce::MathConstants<float>::pi / 4; g.setColour(halo.withAlpha(.07f)); g.drawText(t, r.translated(2.2f * std::cos(q), 2.2f * std::sin(q)), j, false); } g.setColour(c); g.drawText(t, r, j, false); }
}

Control::Control(Panel &p, int pr, int i) : param(pr), at(i), panel(p) { setMouseCursor(juce::MouseCursor::UpDownResizeCursor); setTitle(DEF[pr].name); }
float Control::now() const { return at == LEVER ? leverOf(juce::jlimit(0.0f, 1.0f, panel.proc.player.muteNow.load())) : panel.proc.param(param)->getValue(); }
bool Control::hitTest(int x, int y) { if (at == LEVER) return juce::Rectangle<int>(getLocalBounds().reduced(16, 14)).contains(x, y); const float c = (float)getWidth() * .5f; return juce::Point<float>((float)x + .5f, (float)y + .5f).getDistanceFrom({ c, c }) < places::CAPR[at] + 7; }
void Control::paint(juce::Graphics &g)
{
    const float v = drawn = now();
    if (at == LEVER) {
        const auto c = pt(places::SLIDE0) + (pt(places::SLIDE1) - pt(places::SLIDE0)) * v - getPosition().toFloat();
        for (int i = 4; i > 0; i--) { g.setColour(juce::Colours::black.withAlpha(.10f)); g.fillRoundedRectangle(c.x - 17 - (float)i, c.y - 8 - (float)i * .6f + 3, 34 + 2 * (float)i, 19 + 1.6f * (float)i, 6); }
        if (panel.lever.isValid()) { g.setOpacity(1); g.setImageResamplingQuality(juce::Graphics::highResamplingQuality); g.drawImage(panel.lever, juce::Rectangle<float>(45.33f, 45.33f).withCentre(c)); }
        if (learning) { g.setColour(GLOW); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(15, 13), 6, 2); }
        return;
    }
    const auto c = pt(places::CAP[at]) - getPosition().toFloat(); const float a = (-135 + 270 * v) * juce::MathConstants<float>::pi / 180, r = places::CAPR[at];
    auto line = [&](float r0, float r1, float w, Colour q) { juce::Path p; p.startNewSubPath(c.x + r0 * std::sin(a), c.y - r0 * std::cos(a)); p.lineTo(c.x + r1 * std::sin(a), c.y - r1 * std::cos(a)); g.setColour(q); g.strokePath(p, juce::PathStrokeType(w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); };
    line(r * .24f, r * .60f, 10, GLOW.withAlpha(.10f)); line(r * .24f, r * .60f, 7, GLOW.withAlpha(.20f)); line(r * .24f, r * .60f, 4.6f, ICE); line(r * .27f, r * .57f, 2.2f, juce::Colours::white);
    if (learning) { g.setColour(GLOW); g.drawEllipse(juce::Rectangle<float>(2 * r + 12, 2 * r + 12).withCentre(c), 2.2f); }
}
void Control::tick() { const bool l = panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex()); if (std::abs(now() - drawn) > 1e-4f || l != learning) { learning = l; repaint(); if (isMouseOver() || open) panel.show(param); } }
void Control::mouseEnter(const juce::MouseEvent &) { panel.show(param); }
void Control::mouseExit(const juce::MouseEvent &) { if (!open) panel.show(-1); }
void Control::mouseDown(const juce::MouseEvent &e)
{
    auto *p = panel.proc.param(param); if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, p); return; }
    if (e.mods.isCommandDown()) return;      /* (typing a value: swtd::ValueEntry) */
    if (at == LEVER) panel.proc.letGoOfMuteKey(); start = p->getValue(); open = true; swtd::gestureBegin(p); panel.show(param);
}
void Control::mouseDrag(const juce::MouseEvent &e)
{
    if (!open) return; auto *p = panel.proc.param(param); const float d = (float)e.getDistanceFromDragStartY(); float v;
    if (at == LEVER) { v = juce::jlimit(0.0f, 1.0f, start + d / (e.mods.isShiftDown() ? 400.0f : places::SLIDE1.y - places::SLIDE0.y)); if (!e.mods.isShiftDown()) for (float q : { 0.0f, .5f, 1.0f }) if (std::abs(v - q) < .07f) v = q; }      /* it catches at OFF, LIGHT, HEAVY; SHIFT: it does not */
    else v = juce::jlimit(0.0f, 1.0f, start - d / (e.mods.isShiftDown() ? 1100.0f : isChoice(param) ? 130.0f : 240.0f));
    const float to = p->convertTo0to1(p->convertFrom0to1(v)); if (std::abs(to - p->getValue()) > 1e-6f) p->setValueNotifyingHost(to);
}
void Control::mouseUp(const juce::MouseEvent &e)
{
    if (!open) return; open = false; auto *p = panel.proc.param(param);
    if (!e.mouseWasDraggedSinceMouseDown() && isChoice(param)) { const int n = (int)DEF[param].hi + 1; p->setValueNotifyingHost(p->convertTo0to1((float)((panel.proc.choice(param) + 1) % n))); }      /* a click: the next one */
    if (!e.mouseWasDraggedSinceMouseDown() && at == LEVER) { const float t = juce::jlimit(0.0f, 1.0f, ((float)(e.y + getY()) - places::SLIDE0.y) / (places::SLIDE1.y - places::SLIDE0.y)); p->setValueNotifyingHost(t < .25f ? 0.0f : t < .75f ? .5f : 1.0f); }
    swtd::gestureEnd(p); if (!isMouseOver()) panel.show(-1);
}
void Control::mouseDoubleClick(const juce::MouseEvent &e) { if (e.mods.isPopupMenu() || isChoice(param) || at == LEVER) return; auto *p = panel.proc.param(param); swtd::gestureTouch(this, p); p->setValueNotifyingHost(p->getDefaultValue()); start = p->getValue(); }
void Control::mouseWheelMove(const juce::MouseEvent &, const juce::MouseWheelDetails &w)
{
    const int s = swtd::wheelSteps(this, w); if (s == 0) return; auto *p = panel.proc.param(param); if (at == LEVER) panel.proc.letGoOfMuteKey();
    const float v = juce::jlimit(0.0f, 1.0f, p->getValue() + (float)s * (at == LEVER ? -.05f : isChoice(param) ? 1.0f / DEF[param].hi : .02f)); if (std::abs(v - p->getValue()) < 1e-6f) return; swtd::gestureTouch(this, p); p->setValueNotifyingHost(v);
}

Lamp::Lamp(Panel &p, int pr) : param(pr), panel(p) { setMouseCursor(juce::MouseCursor::PointingHandCursor); setTitle(DEF[pr].name); }
void Lamp::tick(float dt) { const float to = panel.proc.value(param) > .5f || (param == SLIDE && panel.proc.player.slideKey) || (param == OCTAVE && panel.proc.player.octKey) ? 1.0f : 0.0f; glow = glow < 0 ? to : glow + (to - glow) * juce::jmin(1.0f, dt * 14); if (std::abs(glow - to) < .01f) glow = to; const bool l = panel.proc.midiLearn.isLearning(panel.proc.param(param)->getParameterIndex()); if (std::abs(glow - shown) > .004f || l != learning || step != now()) { step = now(); learning = l; repaint(); } }
/* OCTAVE goes round through five: off, 1/8 and 1/16 up, 1/8 and 1/16 down (two parameters, so that old automation stays right) */
int Lamp::now() const { const int i = panel.proc.choice(param); return param == OCTAVE && i > 0 && panel.proc.choice(OCTDOWN) > 0 ? i + 2 : i; }
juce::String Lamp::text() const { const int i = param == OCTAVE ? now() : 0; return i > 0 ? "OCT " + shownAs(OCTAVE, (float)((i - 1) % 2 + 1)) + (i > 2 ? " DOWN" : " UP") : juce::String(DEF[param].name); }
void Lamp::paint(juce::Graphics &g)
{
    shown = glow; const float k = juce::jmax(0.0f, glow), y = (float)getHeight() * .5f; const juce::Point<float> c(13, y);
    if (k > 0) { juce::ColourGradient h(AMBER.withAlpha(.42f * k), c, AMBER.withAlpha(0.0f), c.translated(13, 0), true); g.setGradientFill(h); g.fillEllipse(juce::Rectangle<float>(26, 26).withCentre(c)); }
    g.setColour(Colour(0xff08090a)); g.fillEllipse(juce::Rectangle<float>(11, 11).withCentre(c)); g.setColour(Colour(0xff6d6f72)); g.drawEllipse(juce::Rectangle<float>(11, 11).withCentre(c), 1.1f);
    { juce::ColourGradient d(Colour(0xff3a1a0c).interpolatedWith(Colour(0xfffff0dc), k), c.translated(-1, -1.4f), Colour(0xff1c0c06).interpolatedWith(Colour(0xffff7a2a), k), c.translated(4, 4), true); g.setGradientFill(d); g.fillEllipse(juce::Rectangle<float>(7.6f, 7.6f).withCentre(c)); }
    g.setFont(panel.font(14.5f, .07f)); g.setColour(PRINT.interpolatedWith(Colour(0xffffd9bd), k)); g.drawText(text(), getLocalBounds().toFloat().withTrimmedLeft(25), juce::Justification::centredLeft, false);
    if (learning) { g.setColour(GLOW); g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(1), 5, 1.8f); }
}
void Lamp::mouseDown(const juce::MouseEvent &e) { if (e.mods.isPopupMenu()) { swtd::MidiLearn::showMenuFor(*this, panel.proc.param(param)); return; } if (param == OCTAVE) { const int i = (now() + 1) % 5; if (i > 0) panel.set(OCTDOWN, i > 2 ? 1.f : 0.f); panel.set(OCTAVE, (float)(i > 2 ? i - 2 : i)); panel.say("OCTAVE   " + shownAs(OCTAVE, (float)(i > 2 ? i - 2 : i)) + (i > 2 ? " DOWN" : i > 0 ? " UP" : "")); return; }
    panel.set(param, (float)((panel.proc.choice(param) + 1) % ((int)DEF[param].hi + 1))); panel.say(juce::String(DEF[param].name) + "   " + shownAs(param, panel.proc.value(param))); }

Shine::Shine(Panel &p, int w) : which(w), panel(p) { setInterceptsMouseClicks(false, false); }
void Shine::tick(float dt)
{
    const int u = panel.proc.choice(PICKUP); const float l = std::pow(juce::jlimit(0.0f, 1.0f, panel.proc.player.level.load() * 2.4f), .6f), to = which == 0 ? (u != 2 ? 1.0f : 0.0f) : which == 1 ? (u != 0 ? 1.0f : 0.0f) : .22f + .78f * l;
    glow += (to - glow) * juce::jmin(1.0f, dt * (to > glow ? 16.0f : 4.0f)); if (std::abs(glow - to) < .004f) glow = to; if (std::abs(glow - shown) > .012f || (glow == to && shown != to)) repaint();
}
void Shine::paint(juce::Graphics &g) { shown = glow; if (glow <= .004f || !im.isValid()) return; g.setOpacity(juce::jmin(1.0f, glow)); g.drawImage(im, getLocalBounds().toFloat()); }

Strings::Strings(Panel &p) : panel(p) { setInterceptsMouseClicks(false, false); }
void Strings::tick(float dt)
{
    due += dt; if (due < .031f) return; dt = due; due = 0; phase += dt; bool any = false; auto &p = panel.proc.player;
    for (int s = 0; s < 4; s++) { const float l = std::pow(juce::jlimit(0.0f, 1.0f, p.loud[s].load() * 2.0f), .6f); swing[s] += (l - swing[s]) * juce::jmin(1.0f, dt * (l > swing[s] ? 40.0f : 10.0f)); if (swing[s] < .02f) swing[s] = 0; else any = true; fret[s] = p.fret[s]; }
    if (any || was) repaint(); was = any;
}
void Strings::paint(juce::Graphics &g)
{
    for (int s = 0; s < 4; s++) {
        if (swing[s] <= 0) continue; const auto o = getPosition().toFloat(), b = pt(places::STR[s][0]) - o, t = pt(places::STR[s][1]) - o; const auto way = (t - b) * 2.0f;      /* the 12th fret is half the string */
        const auto q = b + way * std::pow(2.0f, -fret[s] / 12.0f); const float amp = swing[s] * (11.0f - 1.6f * (float)s), wob = std::sin(phase * (29 + 5 * (float)s));
        for (int k = -4; k <= 4; k++) { const float off = amp * ((float)k / 4 * .9f + wob * .3f); juce::Path c; c.startNewSubPath(b); const auto m = (b + q) * .5f; c.quadraticTo(m.x, m.y + 2 * off, q.x, q.y); const auto ink = Colour(0xfff3e6d6).withAlpha((std::abs(k) == 4 ? .34f : .16f) * juce::jmin(1.0f, swing[s] * 1.6f)); juce::ColourGradient g0(ink.withAlpha(0.0f), b, ink.withAlpha(0.0f), q, false); g0.addColour(.12, ink); g0.addColour(.9, ink); g.setGradientFill(g0); g.strokePath(c, juce::PathStrokeType(2.4f - .3f * (float)s)); }
        if (fret[s] > .4f && q.x < (float)getWidth() + 20) { const auto p2 = b + way * std::pow(2.0f, -(fret[s] - .45f) / 12.0f); const float r = 24, l = juce::jmin(1.0f, swing[s] * 1.5f); juce::ColourGradient h(AMBER.withAlpha(.62f * l), p2, AMBER.withAlpha(0.0f), p2.translated(r, 0), true); g.setGradientFill(h); g.fillEllipse(juce::Rectangle<float>(2 * r, 2 * r).withCentre(p2)); }
    }
}

Panel::Panel(BassProcessor &p) : proc(p), strings(*this)
{
    setSize(W, H); setOpaque(true); { const auto m = pics::data("BarlowSemiBold_ttf"); face = juce::Typeface::createSystemTypefaceFor(m.getData(), m.getSize()); }
    for (int i = 0; i < 4; i++) { auto *q = shines.add(new Shine(*this, i)); const auto *r = places::LIT[i]; q->setBounds(r[0], r[1], r[2], r[3]); addAndMakeVisible(q); }
    strings.setBounds(330, 250, W - 330, 260); addAndMakeVisible(strings);
    for (int i = 0; i < 11; i++) { auto *q = controls.add(new Control(*this, AT[i], i)); q->setBounds(juce::Rectangle<int>(96, 96).withCentre(pt(places::CAP[i]).roundToInt())); addAndMakeVisible(q); }
    { auto *q = controls.add(new Control(*this, MUTE, LEVER)); const auto a = pt(places::SLIDE0), b = pt(places::SLIDE1); q->setBounds(juce::roundToInt(a.x) - 38, juce::roundToInt(a.y) - 30, 80, juce::roundToInt(b.y - a.y) + 60); addAndMakeVisible(q); }
    { /* two rows of four in fixed columns, from the left edge of SAVE to the right edge of the display, the same gap everywhere */
        const int pr[8] = { PICK, OCTAVE, LATCH, MONO, LEGATO, SLIDE, SPONGE, MPE }; float w[4], all = 0; auto wide = [this](int p) { return 18 + juce::GlyphArrangement::getStringWidth(font(14.5f, .07f), DEF[p].name); }; for (int i = 0; i < 4; i++) all += w[i] = juce::jmax(wide(pr[i]), wide(pr[i + 4]));
        const float gap = ((float)DISPLAY.getRight() - SAVE.getX() - all) / 3; float x = (float)SAVE.getX() - 7; for (int i = 0; i < 4; i++) { for (int row = 0; row < 2; row++) { auto *a = lamps.add(new Lamp(*this, pr[i + 4 * row])); a->setBounds(juce::roundToInt(x), 935 + 26 * row, juce::roundToInt(pr[i + 4 * row] == OCTAVE ? 18 + 14 + juce::GlyphArrangement::getStringWidth(font(14.5f, .07f), "OCT 1/16 DOWN") : w[i] + 14), 26); addAndMakeVisible(a); } x += w[i] + gap; } }
    help.withManual(kManual, "BRUMMBAER"); help.withZoom(); help.setBounds(984, 885, 30, 30); addAndMakeVisible(help); kofi.setBounds(1026, 885, 30, 30); addAndMakeVisible(kofi);
    entry.setBounds(NAME.reduced(3, 4)); entry.setFont(font(20)); entry.setJustification(juce::Justification::centred); entry.setInputRestrictions(24); entry.setSelectAllWhenFocused(true); entry.setTextToShowWhenEmpty("NAME", ICE.withAlpha(.4f));
    entry.setColour(juce::TextEditor::backgroundColourId, Colour(0xff061014)); entry.setColour(juce::TextEditor::outlineColourId, GLOW.withAlpha(.5f)); entry.setColour(juce::TextEditor::focusedOutlineColourId, GLOW); entry.setColour(juce::TextEditor::textColourId, ICE);
    entry.onReturnKey = [this] { done(true); }; entry.onEscapeKey = [this] { done(false); }; addChildComponent(entry); startTimerHz(60);
}
std::vector<szoom::Section> Panel::sections() { return { { { 215, 520, 860, 170 }, { 1010, 548, 60, 18 } }, { { 72, 852, 356, 148 }, { 330, 871, 70, 18 } }, { { 1072, 852, 356, 148 }, { 1100, 871, 70, 18 } } }; }
/* the lit picture cut to one light, its border soft so that no edge is seen */
static juce::Image cut(const pics::Rgb &a, juce::Rectangle<int> r, float feather)
{
    juce::Image im(juce::Image::ARGB, r.getWidth(), r.getHeight(), true, juce::SoftwareImageType()); const juce::Image::BitmapData b(im, juce::Image::BitmapData::writeOnly);
    for (int y = 0; y < r.getHeight(); y++) for (int x = 0; x < r.getWidth(); x++) { const int sx = r.getX() + x, sy = r.getY() + y; if (sx < 0 || sy < 0 || sx >= a.w || sy >= a.h) continue; const uint8_t *c = &a.p[(size_t)((sy * a.w + sx) * 3)]; const float k = juce::jlimit(0.0f, 1.0f, (float)juce::jmin(juce::jmin(x, r.getWidth() - 1 - x), juce::jmin(y, r.getHeight() - 1 - y)) / feather); ((juce::PixelARGB *)b.getPixelPointer(x, y))->setARGB((uint8_t)(255 * k), (uint8_t)((float)c[0] * k), (uint8_t)((float)c[1] * k), (uint8_t)((float)c[2] * k)); }
    return im;
}
void Panel::fit(double s, double near)
{
    s = juce::jlimit(.3, 1.6, juce::jmax(s, near)); if (std::abs(s - made) < 1e-4) return; made = s; const int w = juce::roundToInt(W * s), h = juce::roundToInt(H * s); pics::Rgb a[2]; pics::each(2, [&](int i) { a[i] = pics::sized(i ? "lit_jpg" : "dark_jpg", w, h); });
    picture = pics::finished(pics::image(a[0])); for (int i = 0; i < 4; i++) { const auto r = shines[i]->getBounds(); const auto q = juce::Rectangle<int>::leftTopRightBottom(juce::roundToInt(r.getX() * s), juce::roundToInt(r.getY() * s), juce::roundToInt(r.getRight() * s), juce::roundToInt(r.getBottom() * s)); shines[i]->im = pics::finished(cut(a[1], q, (float)(7 * s))); }
    lever = pics::finished(pics::load("lever_png")); { const auto t = pics::load("swtdr34mztag_png"); tag = pics::finished(pics::clear("swtdr34mztag_png", juce::roundToInt(114 * s), juce::roundToInt(114 * s * t.getHeight() / t.getWidth()))); } repaint();
}
void Panel::paint(juce::Graphics &g)
{
    g.setImageResamplingQuality(juce::Graphics::mediumResamplingQuality); if (picture.isValid()) g.drawImage(picture, getLocalBounds().toFloat()); else g.fillAll(juce::Colours::black);
    const juce::String t = shown >= 0 ? juce::String(DEF[shown].name) + "   " + shownAs(shown, shown == MUTE ? leverOf(proc.player.muteNow) : proc.value(shown)) + (shown == SWING && proc.choice(OCTAVE) == 0 && !proc.player.octKey ? "   (OCTAVE IS OFF)" : "") : note.isNotEmpty() ? note : soundName();
    { auto f = font(21, .05f); if (const float w = juce::GlyphArrangement::getStringWidth(f, t), room = (float)NAME.getWidth() - 8; w > room) f = f.withHeight(juce::jmax(12.0f, 21 * room / w)); g.setFont(f); } glowText(g, t, NAME.toFloat(), ICE, GLOW);
    auto arrow = [&](juce::Rectangle<int> b, float d) { const auto c = b.getCentre().toFloat(); juce::Path p; p.addTriangle(c.x - d * 4, c.y - 7, c.x - d * 4, c.y + 7, c.x + d * 7, c.y); g.setColour(GLOW.withAlpha(.9f)); g.fillPath(p); }; arrow(PREV, -1); arrow(NEXT, 1);
    { const auto b = SAVE.toFloat().reduced(1); g.setColour(Colour(0xff060809).withAlpha(.75f)); g.fillRoundedRectangle(b, 5); g.setColour(PRINT.withAlpha(.7f)); g.drawRoundedRectangle(b, 5, 1.2f); g.setFont(font(15, .08f)); g.setColour(Colour(0xffe2dccd)); g.drawText(entry.isVisible() ? "OK" : "SAVE", b, juce::Justification::centred, false); }
    { if (tag.isValid()) { g.setOpacity(.72f); g.drawImage(tag, juce::Rectangle<float>(963, 954, 114, 14), juce::RectanglePlacement::centred); } g.setOpacity(1); }
}
void Panel::show(int p) { shown = p; repaint(DISPLAY.expanded(2)); }
void Panel::say(const juce::String &t, double ms) { note = t; noteEnd = juce::Time::getMillisecondCounterHiRes() + ms; repaint(DISPLAY.expanded(2)); }
void Panel::set(int p, float v) { auto *q = proc.param(p); const float to = q->convertTo0to1(v); if (std::abs(to - q->getValue()) < 1e-6f) return; swtd::gestureTouch(this, q); q->setValueNotifyingHost(to); }
/* the row: the built-in sounds, then the player's own */
void Panel::step(int d)
{
    done(false); const auto own = userpresets::names(); const int f = proc.getNumPrograms(), n = f + own.size(); const auto u = proc.userName(); const int at = u.isNotEmpty() && own.contains(u) ? f + own.indexOf(u) : proc.program.load(), to = (at + d + n) % n;
    if (to < f) proc.setCurrentProgram(to); else userpresets::load(proc, own[to - f]);
}
void Panel::askName() { entry.setText(proc.userName(), false); entry.setVisible(true); entry.grabKeyboardFocus(); repaint(DISPLAY); }
void Panel::done(bool keep)
{
    if (!entry.isVisible()) return;
    const auto t = entry.getText(); if (keep && t.trim().isEmpty()) return;
    entry.setVisible(false); repaint(DISPLAY); if (keep) say(userpresets::save(proc, t, proc.userName()).isNotEmpty() ? "SAVED" : "NOT SAVED");
}
void Panel::menu()
{
    enum { ASK = 1, OVER, DEL, OPEN, FACTORY = 100, OWN = 1000 }; const auto u = proc.userName(); const auto own = userpresets::names(); juce::PopupMenu m;
    for (int i = 0; i < proc.getNumPrograms(); i++) m.addItem(FACTORY + i, proc.getProgramName(i), true, u.isEmpty() && i == proc.program);
    if (!own.isEmpty()) { m.addSectionHeader("YOUR SOUNDS"); for (int i = 0; i < own.size(); i++) m.addItem(OWN + i, own[i], true, own[i] == u); }
    m.addSeparator(); if (u.isNotEmpty()) m.addItem(OVER, "Save \"" + u + "\""); m.addItem(ASK, "Save as..."); if (u.isNotEmpty() && own.contains(u)) { juce::PopupMenu d; d.addItem(DEL, "Yes, delete it"); m.addSubMenu("Delete \"" + u + "\"", d); } m.addItem(OPEN, "Open the folder");
    juce::Component::SafePointer<Panel> me(this);
    m.showMenuAsync(juce::PopupMenu::Options().withTargetComponent(this).withTargetScreenArea(localAreaToGlobal(DISPLAY)), [me, own, u](int r) {
        if (me == nullptr || r == 0) return;
        auto &p = me->proc;
        if (r >= OWN) userpresets::load(p, own[r - OWN]); else if (r >= FACTORY) p.setCurrentProgram(r - FACTORY); else if (r == ASK) me->askName();
        else if (r == OVER) me->say(userpresets::save(p, u, u).isNotEmpty() ? "SAVED" : "NOT SAVED"); else if (r == DEL) { userpresets::file(u).moveToTrash(); p.setCurrentProgram(p.program); }
        else if (r == OPEN) { userpresets::folder().createDirectory(); userpresets::folder().startAsProcess(); }
    });
}
juce::String Panel::at(juce::Point<int> p) const { return SAVE.contains(p) ? "SAVE" : NAME.contains(p) ? "THE DISPLAY" : ""; }
void Panel::mouseDown(const juce::MouseEvent &e)
{
    const auto q = e.getPosition(); if (SAVE.contains(q)) { if (entry.isVisible()) done(true); else askName(); } else if (PREV.contains(q)) step(-1); else if (NEXT.contains(q)) step(1); else if (DISPLAY.contains(q)) menu(); else done(false);
}
void Help::paint(juce::Graphics &g)
{
    const auto c = getLocalBounds().toFloat().reduced(1); const bool over = isMouseOver(); g.setColour(Colour(0xff080b0a).withAlpha(over ? 1.0f : 0.85f)); g.fillEllipse(c); g.setColour(PRINT.withAlpha(over ? 1.0f : 0.85f)); g.drawEllipse(c.reduced(0.6f), 1.2f);
    g.setFont(juce::Font(juce::FontOptions(c.getWidth() * 0.68f, juce::Font::bold))); g.drawText("?", c.translated(0, -0.3f), juce::Justification::centred);
}
void Panel::tick(float dt)
{
    for (auto *k : controls) k->tick(); for (auto *k : lamps) k->tick(dt); for (auto *k : shines) k->tick(dt); strings.tick(dt);
    if (note.isNotEmpty() && juce::Time::getMillisecondCounterHiRes() > noteEnd) { note = {}; repaint(DISPLAY); }
    if (const auto now = soundName(); seen != now) { seen = now; repaint(DISPLAY); }
}
void Panel::timerCallback() { const double now = juce::Time::getMillisecondCounterHiRes(); const float dt = last > 0 ? (float)juce::jlimit(0.001, 0.05, (now - last) * 0.001) : 0.016f; last = now; tick(dt); }

BassEditor::BassEditor(BassProcessor &p) : AudioProcessorEditor(p), panel(p), zoom(*this, panel, Panel::W, Panel::H, GLOW, GLOW), proc(p)
{
    addAndMakeVisible(panel); zoomable(); panel.help.onChange = [this] { zoomable(); };
    setResizable(true, true); setResizeLimits(Panel::W * 2 / 5, Panel::H * 2 / 5, Panel::W * 2, Panel::H * 2); getConstrainer()->setFixedAspectRatio((double)Panel::W / Panel::H);
    const bool kept = proc.uiScale > 0.1; double s = kept ? proc.uiScale : winsize::last(0);
    if (auto *d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) { const auto a = d->userArea; const double part = s > 0.1 ? 0.92 : 0.70, most = juce::jmin(a.getWidth() * part / Panel::W, a.getHeight() * part / Panel::H); s = s > 0.1 ? juce::jmin(s, most) : juce::jmin(1.0, most); }
    if (s <= 0.1) s = 0.8;
    s = juce::jlimit(0.4, 2.0, s); setSize(juce::roundToInt(Panel::W * s), juce::roundToInt(Panel::H * s)); ready = true; sharp();
    tips = std::make_unique<swtd::Tips>(this, "brummbaer", kTips);
    tips->setFinder([this](juce::Component &c, juce::Point<int> at) {
        swtd::Found f; if (auto *k = dynamic_cast<Control *>(&c)) { f.param = proc.param(k->param); f.label = DEF[k->param].name; }
        else if (auto *a = dynamic_cast<Lamp *>(&c)) f.label = DEF[a->param].name; else if (&c == &panel) f.label = panel.at(at);
        return f; });
    values = std::make_unique<swtd::ValueEntry>(this, *tips);
    welcome::firstRun("BRUMMBAER", false);
    if (welcome::pending("BRUMMBAER")) {
        welcome::Card::Info i; i.plugin = "BRUMMBAER"; i.title = juce::String::fromUTF8("BRUMMB\xc3\x84" "R"); i.signature = { "BASEMENT 66", "LAST TRAIN", "ORANGE SKY" }; i.glow = GLOW;
        card = std::make_unique<welcome::Card>(i); card->onClose = [me = juce::Component::SafePointer<BassEditor>(this)] { if (me != nullptr) me->card.reset(); }; addAndMakeVisible(*card); card->setBounds(getLocalBounds());
    }
}
BassEditor::~BassEditor() { stopTimer(); if (proc.uiScale > 0.1) winsize::remember(proc.uiScale); }
double BassEditor::wanted() const
{
    double screen = 1; if (auto *d = juce::Desktop::getInstance().getDisplays().getDisplayForRect(getScreenBounds())) screen = d->scale;
    return juce::jlimit(0.3, 2.5, (double)getWidth() / Panel::W * screen * (double)juce::jmax(0.1f, juce::Component::getApproximateScaleFactorForComponent(this)));
}
void BassEditor::timerCallback()      /* also when the window moves to a screen with other pixels */
{
    const double s = wanted(), near = zoom.zoomedSection() < 0 ? 0.0 : s * panel.getTransform().mat00 * Panel::W / juce::jmax(1, getWidth());
    if (std::abs(near - nearBefore) < 1e-4) panel.fit(s, near);      /* (under way to a section: wait) */
    nearBefore = near; startTimer(150);
}
/* the names of the sections are only to be clicked with "Section zoom" on (the ? menu) */
void BassEditor::zoomable() { zoom.setPanelSize(Panel::W, Panel::H); zoom.setSections(swtd::HelpSettings::zoom() ? Panel::sections() : std::vector<szoom::Section>()); if (getWidth() > 0) resized(); }
void BassEditor::resized()
{
    const float s = (float)getWidth() / (float)Panel::W; panel.setTopLeftPosition(0, 0); zoom.resized(); if (card != nullptr) card->setBounds(getLocalBounds());
    if (ready) { proc.uiScale = s; startTimer(160); }       /* while it is drawn larger the pictures only stretch */
}
