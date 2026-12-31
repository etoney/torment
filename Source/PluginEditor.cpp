#include "PluginEditor.h"
#include "BinaryData.h"
#include <map>

// Blood red, black and silver, after the Castle Danger crest. Every source and every effect has its own ring colour.
namespace pal
{
const juce::Colour bgDeep  { 0xff070405 }, bgMid { 0xff0f0709 }, bgRed { 0xff4a0a15 };
const juce::Colour panel   { 0xff120b0d }, card { 0xff170e11 }, pill { 0xff1f1215 }, track { 0xff2e1b20 }, well { 0xff0a0506 };
const juce::Colour line    { 0x2ae85064 }, lineSoft { 0x20e85064 }, lineHot { 0x70e85064 };
const juce::Colour text    { 0xffeee6e7 }, muted { 0xffa8979a }, dim { 0xff948387 }, silver { 0xffd4c6c9 }, rose { 0xfff06a7c };
const juce::Colour blood   { 0xffe8293f }, ink { 0xff120709 };
}

namespace fnt
{
struct Faces
{
    juce::Typeface::Ptr cinzel = juce::Typeface::createSystemTypefaceFor (BinaryData::CinzelSemiBold_ttf, BinaryData::CinzelSemiBold_ttfSize);
    juce::Typeface::Ptr inter  = juce::Typeface::createSystemTypefaceFor (BinaryData::InterRegular_ttf, BinaryData::InterRegular_ttfSize);
    juce::Typeface::Ptr interB = juce::Typeface::createSystemTypefaceFor (BinaryData::InterSemiBold_ttf, BinaryData::InterSemiBold_ttfSize);
    juce::Typeface::Ptr mono   = juce::Typeface::createSystemTypefaceFor (BinaryData::JetBrainsMonoRegular_ttf, BinaryData::JetBrainsMonoRegular_ttfSize);
};
static juce::Font make (juce::Typeface::Ptr f, float points, float tracking)
{
    return juce::Font (juce::FontOptions (f).withPointHeight (points)).withExtraKerningFactor (tracking);
}
static const Faces& faces() { static juce::SharedResourcePointer<Faces> f; return *f; }
static juce::Font title (float px, float tracking = 0.06f) { return make (faces().cinzel, px, tracking); }
static juce::Font ui (float px, float tracking = 0.0f)     { return make (faces().inter, px, tracking); }
static juce::Font bold (float px, float tracking = 0.0f)   { return make (faces().interB, px, tracking); }
static juce::Font mono (float px)                          { return make (faces().mono, px, 0.0f); }
static float width (const juce::Font& f, const juce::String& s) { return juce::GlyphArrangement::getStringWidth (f, s); }
}

static void drawPanel (juce::Graphics& g, juce::Rectangle<int> r, float radius = 16.0f)
{
    g.setColour (pal::panel); g.fillRoundedRectangle (r.toFloat(), radius);
    g.setColour (pal::line);  g.drawRoundedRectangle (r.toFloat().reduced (0.5f), radius, 1.0f);
}

static void drawArrow (juce::Graphics& g, float cx, float cy, juce::Colour c)
{
    juce::Path p; p.addTriangle (cx - 3.6f, cy - 2.2f, cx + 3.6f, cy - 2.2f, cx, cy + 3.0f);
    g.setColour (c); g.fillPath (p);
}

//==============================================================================
TormentLookAndFeel::TormentLookAndFeel()
{
    setColour (juce::Slider::textBoxTextColourId, pal::muted);
    setColour (juce::Slider::textBoxOutlineColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxBackgroundColourId, juce::Colours::transparentBlack);
    setColour (juce::Slider::textBoxHighlightColourId, pal::blood.withAlpha (0.5f));
    setColour (juce::Slider::rotarySliderFillColourId, pal::blood);
    setColour (juce::Label::textColourId, pal::text);
    setColour (juce::Label::textWhenEditingColourId, pal::text);
    setColour (juce::Label::backgroundWhenEditingColourId, pal::well);
    setColour (juce::Label::outlineWhenEditingColourId, pal::blood);
    setColour (juce::ComboBox::textColourId, pal::text);
    setColour (juce::ComboBox::focusedOutlineColourId, pal::blood);
    setColour (juce::PopupMenu::backgroundColourId, juce::Colour (0xff160c0f));
    setColour (juce::PopupMenu::textColourId, pal::text);
    setColour (juce::PopupMenu::headerTextColourId, pal::rose);
    setColour (juce::PopupMenu::highlightedBackgroundColourId, pal::blood);
    setColour (juce::PopupMenu::highlightedTextColourId, pal::ink);
    setColour (juce::TextButton::textColourOffId, pal::text);
    setColour (juce::TextButton::textColourOnId, pal::text);
    setColour (juce::TextEditor::backgroundColourId, pal::well);
    setColour (juce::TextEditor::textColourId, pal::text);
    setColour (juce::TextEditor::outlineColourId, pal::lineHot);
    setColour (juce::TextEditor::focusedOutlineColourId, pal::blood);
    setColour (juce::TextEditor::highlightColourId, pal::blood.withAlpha (0.5f));
    setColour (juce::CaretComponent::caretColourId, pal::rose);
    setColour (juce::TooltipWindow::backgroundColourId, juce::Colour (0xff241317));
    setColour (juce::TooltipWindow::textColourId, pal::text);
    setColour (juce::TooltipWindow::outlineColourId, pal::lineHot);
}

juce::Font TormentLookAndFeel::getComboBoxFont (juce::ComboBox& b)
{
    if (b.getProperties()["preset"]) return fnt::bold (14.0f);
    return fnt::ui (b.getProperties()["flat"] ? 11.0f : 12.0f);
}
juce::Font TormentLookAndFeel::getPopupMenuFont() { return fnt::ui (13.5f); }
juce::Font TormentLookAndFeel::getTextButtonFont (juce::TextButton& b, int) { if (b.getProperties()["hell"]) return fnt::title (13.5f, 0.12f); return b.getButtonText().length() == 1 ? fnt::bold (15.0f) : fnt::ui (11.0f, 0.12f); }

void TormentLookAndFeel::drawButtonBackground (juce::Graphics& g, juce::Button& b, const juce::Colour&, bool hi, bool down)
{
    const auto r = b.getLocalBounds().toFloat().reduced (1.0f);
    if (b.getProperties()["hell"])
    {
        g.setGradientFill (juce::ColourGradient (juce::Colour (hi ? 0xfff0364c : 0xffd8243b), 0, r.getY(), juce::Colour (hi ? 0xffa81428 : 0xff8e0f20), 0, r.getBottom(), false));
        g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        if (down) { g.setColour (pal::ink.withAlpha (0.35f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f); }
        g.setColour (juce::Colour (0xffff5a6e)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
        return;
    }
    const bool solid = b.getProperties()["solid"];
    if (solid) { g.setColour (pal::pill); g.fillRoundedRectangle (r, r.getHeight() * 0.5f); g.setColour (pal::lineHot); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f); }
    if (hi || down) { g.setColour (pal::blood.withAlpha (down ? 0.45f : 0.22f)); g.fillRoundedRectangle (r, r.getHeight() * 0.5f); }
}

void TormentLookAndFeel::drawComboBox (juce::Graphics& g, int w, int h, bool, int, int, int, int, juce::ComboBox& box)
{
    const auto r = juce::Rectangle<float> (0, 0, (float) w, (float) h).reduced (0.5f);
    const bool flat = box.getProperties()["flat"], preset = box.getProperties()["preset"], over = box.isMouseOver (true);
    if (! flat && ! preset)
    {
        g.setColour (pal::pill); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        g.setColour (over ? pal::blood : pal::lineHot.withMultipliedAlpha (0.7f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f);
    }
    else if (over) { g.setColour (pal::blood.withAlpha (0.16f)); g.fillRoundedRectangle (r, 6.0f); }
    drawArrow (g, (float) w - (flat ? 7.0f : 13.0f), (float) h * 0.5f, over ? pal::text : pal::muted);
}

void TormentLookAndFeel::positionComboBoxText (juce::ComboBox& box, juce::Label& l)
{
    const bool flat = box.getProperties()["flat"];
    l.setBounds (flat ? 0 : 10, 0, box.getWidth() - (flat ? 13 : 30), box.getHeight());
    l.setBorderSize ({});
    l.setFont (getComboBoxFont (box));
    l.setColour (juce::Label::textColourId, flat ? pal::muted : pal::text);
    l.setJustificationType (box.getProperties()["preset"] ? juce::Justification::centred : flat ? juce::Justification::centredRight : juce::Justification::centredLeft);
    l.setMinimumHorizontalScale (0.75f);
}

juce::Label* TormentLookAndFeel::createSliderTextBox (juce::Slider& s)
{
    auto* l = juce::LookAndFeel_V4::createSliderTextBox (s);
    const bool side = s.getProperties()["side"];
    l->setFont (fnt::mono (side ? 11.0f : 10.5f));
    l->setBorderSize ({});
    l->setMinimumHorizontalScale (0.7f);
    if (side) l->setJustificationType (juce::Justification::centredLeft);
    return l;
}

juce::Slider::SliderLayout TormentLookAndFeel::getSliderLayout (juce::Slider& s)
{
    juce::Slider::SliderLayout l;
    auto r = s.getLocalBounds();
    if (s.getProperties()["side"])
    {
        l.sliderBounds = r.removeFromLeft (r.getHeight());
        l.textBoxBounds = r.withTrimmedLeft (4).withTrimmedTop (r.getHeight() / 2).withHeight (15);
    }
    else // dial, then a gap for the name, then the value
    {
        l.textBoxBounds = r.removeFromBottom (13);
        r.removeFromBottom (13);
        l.sliderBounds = r;
    }
    return l;
}

void TormentLookAndFeel::drawRotarySlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider& s)
{
    const auto b = juce::Rectangle<float> ((float) x, (float) y, (float) w, (float) h);
    const float size = std::min (b.getWidth(), b.getHeight()), r = size * 0.5f - 3.5f, thick = size > 46.0f ? 3.4f : 3.0f;
    const auto c = b.getCentre();
    const float angle = startAngle + pos * (endAngle - startAngle);
    const bool over = s.isMouseOverOrDragging();
    const auto col = s.findColour (juce::Slider::rotarySliderFillColourId).withMultipliedBrightness (over ? 1.15f : 1.0f);
    const juce::PathStrokeType stroke (thick, juce::PathStrokeType::curved, juce::PathStrokeType::rounded);

    juce::Path t; t.addCentredArc (c.x, c.y, r, r, 0, startAngle, endAngle, true);
    g.setColour (pal::track); g.strokePath (t, stroke);
    // rings that have a centre (pitch, dB) fill from the middle, so "0" looks like nothing
    const auto range = s.getRange();
    const bool centred = range.getStart() < 0 && std::abs (range.getStart() + range.getEnd()) < 1.0e-6;
    const float from = centred ? 0.5f * (startAngle + endAngle) : startAngle;
    if (std::abs (angle - from) > 0.01f)
    {
        juce::Path v; v.addCentredArc (c.x, c.y, r, r, 0, std::min (from, angle), std::max (from, angle), true);
        g.setColour (col.withAlpha (over ? 0.32f : 0.18f)); g.strokePath (v, juce::PathStrokeType (thick + 4.0f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        g.setColour (col); g.strokePath (v, stroke);
    }
    const float br = r - thick - 2.5f;
    g.setGradientFill (juce::ColourGradient (juce::Colour (0xff2a181d), c.x, c.y - br, juce::Colour (0xff120a0c), c.x, c.y + br, false));
    g.fillEllipse (c.x - br, c.y - br, br * 2, br * 2);
    g.setColour (pal::line); g.drawEllipse (c.x - br, c.y - br, br * 2, br * 2, 1.0f);
    const auto dir = juce::Point<float> (std::sin (angle), -std::cos (angle));
    g.setColour (pal::text); g.drawLine ({ c + dir * (br * 0.25f), c + dir * (br * 0.88f) }, 2.2f);
}

//==============================================================================
void PowerButton::paintButton (juce::Graphics& g, bool hi, bool)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    const bool on = getToggleState();
    const auto label = getButtonText() == "ON" ? juce::String (on ? "ON" : "OFF") : getButtonText();
    g.setColour (on ? pal::blood : pal::track); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
    if (hi) { g.setColour (pal::rose); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f); }
    g.setColour (on ? pal::ink : pal::muted); g.setFont (fnt::bold (10.0f, 0.1f));
    g.drawText (label, r, juce::Justification::centred, false);
}

StatSlider::StatSlider (const juce::String& n) : juce::Slider (juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::NoTextBox), label (n)
{
    setMouseDragSensitivity (180);
    setMouseCursor (juce::MouseCursor::UpDownLeftRightResizeCursor);
    setRepaintsOnMouseActivity (true);
}
int StatSlider::idealWidth() const { return (int) (fnt::width (fnt::ui (11.0f), label) + fnt::width (fnt::bold (11.0f), label == "SMOOTH" ? "30.0 ms" : "100%")) + 14; }
void StatSlider::paint (juce::Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    if (isMouseOverOrDragging()) { g.setColour (pal::blood.withAlpha (0.2f)); g.fillRoundedRectangle (r, 6.0f); }
    r.removeFromLeft (4.0f);
    const auto f = fnt::ui (11.0f);
    g.setFont (f); g.setColour (pal::muted); g.drawText (label, r, juce::Justification::centredLeft, false);
    r.removeFromLeft (fnt::width (f, label) + 5.0f);
    g.setFont (fnt::bold (11.0f)); g.setColour (pal::text); g.drawText (getTextFromValue (getValue()), r, juce::Justification::centredLeft, false);
}

//==============================================================================
SoundStrip::SoundStrip (const juce::String& t, juce::Colour c) : title (t), colour (c)
{
    fader.setLookAndFeel (nullptr);
    fader.setColour (juce::Slider::trackColourId, c);
    fader.setLookAndFeel (&look);
    addAndMakeVisible (fader);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}
void SoundStrip::resized() { fader.setBounds (getLocalBounds().withTrimmedTop (46).withTrimmedBottom (26)); }
void SoundStrip::paint (juce::Graphics& g)
{
    const auto r = getLocalBounds().toFloat().reduced (0.5f);
    const float v = (float) fader.getValue();
    g.setColour (pal::card); g.fillRoundedRectangle (r, 12.0f);
    g.setColour (selected ? colour : pal::lineSoft); g.drawRoundedRectangle (r, 12.0f, selected ? 1.3f : 1.0f);
    const auto name = r.withHeight (34.0f).reduced (2.0f, 0).translated (0, 6.0f);
    if (selected) { g.setColour (colour); g.fillRoundedRectangle (name, 8.0f); }
    g.setColour ((selected ? pal::ink : colour)); g.setFont (fnt::bold (9.5f, 0.02f));
    g.drawFittedText (title.replaceCharacter (' ', '\n'), name.toNearestInt().reduced (2, 2), juce::Justification::centred, 2, 0.85f);
    g.setColour (v > 0.001f ? pal::text : pal::dim); g.setFont (fnt::mono (12.0f));
    g.drawText (juce::String (juce::roundToInt (v * 100.0f)) + "%", r.withTop (r.getBottom() - 25.0f), juce::Justification::centred, false);
}
void SoundStrip::FaderLook::drawLinearSlider (juce::Graphics& g, int x, int y, int w, int h, float pos, float, float, juce::Slider::SliderStyle, juce::Slider& s)
{
    const float cx = (float) x + (float) w * 0.5f, top = (float) y, bot = (float) (y + h);
    const auto col = s.findColour (juce::Slider::trackColourId);
    const auto t = juce::Rectangle<float> (cx - 3.5f, top - 4.0f, 7.0f, bot - top + 8.0f);
    g.setColour (pal::track); g.fillRoundedRectangle (t, 3.5f);
    if (pos < bot - 0.5f)
    {
        g.setColour (col.withAlpha (0.16f)); g.fillRoundedRectangle (t.withTop (pos).expanded (3.0f, 0), 5.0f);
        g.setColour (col); g.fillRoundedRectangle (t.withTop (pos), 3.5f);
    }
    const float r = s.isMouseOverOrDragging() ? 9.0f : 7.5f;
    g.setColour (pal::bgDeep.withAlpha (0.6f)); g.fillEllipse (cx - r - 1, pos - r, 2 * r + 2, 2 * r + 2);
    g.setColour (col); g.fillEllipse (cx - r, pos - r, 2 * r, 2 * r);
    g.setColour (juce::Colours::white.withAlpha (0.35f)); g.drawEllipse (cx - r + 0.5f, pos - r + 0.5f, 2 * r - 1, 2 * r - 1, 1.0f);
}

//==============================================================================
BlendRing::BlendRing() : crest (juce::ImageCache::getFromMemory (BinaryData::crest_png, BinaryData::crest_pngSize)) { setTooltip ("The mix. Click an arc to edit that source"); }

void BlendRing::setLevel (float level)
{
    const float t = juce::jlimit (0.0f, 1.0f, std::sqrt (level) * 1.3f);
    glow += (t - glow) * (t > glow ? 0.6f : 0.12f);
    if (std::abs (glow - shownGlow) > 0.015f) { shownGlow = glow; repaint(); }
}

int BlendRing::arcAt (juce::Point<float> p) const
{
    const auto d = p - getLocalBounds().toFloat().getCentre();
    const float r = d.getDistanceFromOrigin(), R = (float) std::min (getWidth(), getHeight()) * 0.5f;
    if (r < R * 0.68f || r > R) return -1;
    const int n = (int) arcs.size();
    const float a = std::atan2 (d.x, -d.y) / juce::MathConstants<float>::twoPi;
    return ((int) std::floor (a * (float) n + 0.5f) % n + n) % n;
}
void BlendRing::mouseDown (const juce::MouseEvent& e) { const int i = arcAt (e.position); if (i >= 0 && onSelect) onSelect (i); }
void BlendRing::mouseMove (const juce::MouseEvent& e) { setMouseCursor (arcAt (e.position) >= 0 ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }

void BlendRing::paint (juce::Graphics& g)
{
    const auto b = getLocalBounds().toFloat();
    const auto c = b.getCentre();
    const float R = std::min (b.getWidth(), b.getHeight()) * 0.5f - 5.0f;
    // light behind the crest, breathing with the sound
    juce::ColourGradient halo (juce::Colour (0xffc01a30).withAlpha (0.45f + 0.5f * glow), c.x, c.y, juce::Colours::transparentBlack, c.x, c.y - R, true);
    halo.addColour (0.55, juce::Colour (0xff5a0a16).withAlpha (0.3f + 0.45f * glow));
    g.setGradientFill (halo); g.fillEllipse (b.withSizeKeepingCentre (2 * R, 2 * R));
    g.setColour (pal::silver.withAlpha (0.45f)); g.drawEllipse (b.withSizeKeepingCentre (2 * R, 2 * R), 1.2f);

    const float r0 = R * 0.737f, r1 = R * 0.97f, half = juce::MathConstants<float>::pi / (float) arcs.size() - 0.028f;
    auto slice = [&] (float a, float outer)
    {
        juce::Path p;
        p.addCentredArc (c.x, c.y, outer, outer, 0, a - half, a + half, true);
        p.addCentredArc (c.x, c.y, r0, r0, 0, a + half, a - half, false);
        p.closeSubPath(); return p;
    };
    for (size_t i = 0; i < arcs.size(); ++i)
    {
        const float a = (float) i * juce::MathConstants<float>::twoPi / (float) arcs.size();
        const bool sel = (int) i == selected;
        const auto ghost = slice (a, r1);
        g.setColour (juce::Colour (0x14ff8090)); g.fillPath (ghost);
        g.setColour (sel ? pal::text.withAlpha (0.7f) : juce::Colour (0x3cff8090)); g.strokePath (ghost, juce::PathStrokeType (1.0f));
        const float v = arcs[i].amount;
        if (v < 0.004f) continue;
        const auto fill = slice (a, r0 + 3.0f + v * (r1 - r0 - 3.0f));
        g.setColour (arcs[i].colour.withAlpha (0.62f + 0.33f * v)); g.fillPath (fill);
        g.setColour (sel ? pal::text : arcs[i].colour); g.strokePath (fill, juce::PathStrokeType (sel ? 1.6f : 1.0f));
    }
    const float ch = R * 1.36f, cw = ch * (float) crest.getWidth() / (float) std::max (1, crest.getHeight());
    g.setOpacity (1.0f); g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (crest, b.withSizeKeepingCentre (cw, ch));
}

//==============================================================================
// STEP SEQUENCER lane editor
namespace
{
const char* const kLaneNames[StepLaneEditor::NumLanes] = { "GATE", "PAN", "FILTER", "PITCH", "DRONE", "CHANCE", "RATCHET", "REVERSE" };
const juce::Colour kLaneColours[StepLaneEditor::NumLanes] = {
    juce::Colour (0xffd9cfd1), juce::Colour (0xff4fd8e8), juce::Colour (0xff6be38a), juce::Colour (0xff9b6bff),
    juce::Colour (0xffe8293f), juce::Colour (0xffa9c46c), juce::Colour (0xfff5a524), juce::Colour (0xffc9d4e6) };
const char* const kLaneTips[StepLaneEditor::NumLanes] = {
    "GATE: lit steps play, dark steps drop the volume by DEPTH",
    "PAN: drag up for the right speaker, down for the left. Bounce the sound from side to side",
    "FILTER: a resonant low-pass per step. Drag down to close it for a talking, wah-like sweep; top = open",
    "PITCH: re-pitch the drone, sub and metal up to 12 semitones up or down on each step, for a melody out of one note",
    "DRONE: hand a step to another drone type. Empty steps play the type set on the Drone source",
    "CHANCE: how likely each step is to fire. A step that doesn't fire plays as an empty step in every lane",
    "RATCHET: retrigger the step 2, 3 or 4 times (s-s-s-stutter)",
    "REVERSE: lit steps play the moment just before them backwards" };
const char* const kLaneHints[StepLaneEditor::NumLanes] = {
    "Lit steps play, dark steps drop by DEPTH", "Up is right, down is left", "Drag down to close the filter", "Drag up or down, 12 semitones each way",
    "Click a step to pick its drone, drag to copy it", "How often each step fires", "Drag up for more repeats", "Lit steps play backwards" };
const char* const kLaneIdPrefix[StepLaneEditor::NumLanes] = { "gate", "seqPan", "seqCut", "seqPitch", "seqDrone", "seqChance", "seqRatchet", "seqRev" };
// short tags for the DRONE lane's steps (index = drone type)
const char* const kDroneTags[dread::kNumDroneTypes] = { "SAWS", "GRAVE", "PULSE", "HULL", "RUST", "MACHINE", "RITUAL", "CHOIR", "THROAT",
                                                         "WRAITH", "VOID", "FLUTE", "ABYSS", "DESCENT", "GLASS", "SWARM", "RADIO" };
// the drone types grouped by character (item order = parameter order)
struct DroneGroup { const char* heading; int first, last; };
constexpr DroneGroup kDroneGroups[] = { { "The original", 0, 0 }, { "Deep & heavy", 1, 3 }, { "Metal & machine", 4, 6 },
                                        { "Voices & spirits", 7, 11 }, { "Dissonance", 12, 14 }, { "Swarms & static", 15, 16 } };
}

//==============================================================================
TormentPanel::TormentPanel (TormentProcessor& p)
    : proc (p), keyboard (p.keyboardState, juce::MidiKeyboardComponent::horizontalKeyboard)
{
    setLookAndFeel (&lnf);
    addAndMakeVisible (ring);
    ring.onSelect = [this] (int i) { selectSound (i); };

    // ---- THE SOURCES
    using juce::Colour;
    {
        const Colour c (0xffe8293f);
        addSound ("DRONE", "droneLevel", c, "The bed under everything. 17 engines, from classic saws to a choir of the damned.",
                  { makeKnob ("droneDetune", "TWIST", c), makeKnob ("droneFold", "FOLD", c), makeKnob ("droneSub", "SUB", c) });
        droneMenu.box.getProperties().set ("flat", false);
        for (const auto& gr : kDroneGroups)
        {
            droneMenu.box.addSectionHeading (gr.heading);
            for (int t = gr.first; t <= gr.last; ++t) droneMenu.box.addItem (dread::droneTypeName (t), t + 1);
        }
        droneMenu.box.setTooltip ("DRONE TYPE: the engine behind the drone. Classic Saws is the original Torment drone");
        addAndMakeVisible (droneMenu.box);
        droneMenu.att = std::make_unique<Attach::ComboBoxAttachment> (proc.apvts, "droneType", droneMenu.box);
        for (auto* b : { &dronePrev, &droneNext }) { b->getProperties().set ("solid", true); addAndMakeVisible (*b); }
        dronePrev.onClick = [this] { stepDroneType (-1); };
        droneNext.onClick = [this] { stepDroneType (1); };
        dronePrev.setTooltip ("Previous drone type"); droneNext.setTooltip ("Next drone type");
        sounds.back().hasMenu = true;
    }
    {
        const Colour c (0xfff5a524);
        addSound ("BROKEN PIANO", "pianoLevel", c, "A real piano body falling apart. Each key is always wrong the same way. Use a short Attack so it sounds struck.",
                  { makeKnob ("pianoBreak", "BREAK", c) });
    }
    {
        const Colour c (0xffc9d4e6);
        addSound ("GHOST PIANO", "ghostLevel", c, "The original glassy piano, drifting out of tune. Layer it over the Broken Piano.",
                  { makeKnob ("ghostBreak", "BREAK", c) });
    }
    {
        const Colour c (0xff9b6bff);
        addSound ("TWISTED STRINGS", "symphonyLevel", c, "A bowed string section that sours from warm and clean to sinister.",
                  { makeKnob ("symphonyTwist", "SINISTER", c) });
    }
    {
        const Colour c (0xff3d8bff);
        addSound ("PIPE ORGAN", "organLevel", c, "A church organ going mad.",
                  { makeKnob ("organDement", "DEMENT", c), makeKnob ("organStops", "STOPS", c) });
    }
    {
        const Colour c (0xff8fb0c8);
        addSound ("METAL", "metalLevel", c, "A bow dragged across a cymbal or a rusty rail.",
                  { makeKnob ("metalResonance", "BOW", c), makeKnob ("metalTone", "TONE", c) });
    }
    {
        const Colour c (0xff4fd8e8);
        addSound ("AIR", "airLevel", c, "Wind. Motion also sets how fast the Demon Whispers talk.",
                  { makeKnob ("airMotion", "MOTION", c) });
    }
    {
        const Colour c (0xfff05fb0);
        addSound ("DEMON WHISPERS", "whisperLevel", c, "Whispered gibberish all around you. Air's Motion sets how fast they talk.",
                  { makeKnob ("whisperDemon", "DEMON", c) });
    }
    {
        const Colour c (0xffe8d468);
        addSound ("HELL'S BELLS", "bellLevel", c, "Church bells, from clean and well tuned to cursed. Set a long Release so they ring on.",
                  { makeKnob ("bellSinister", "SINISTER", c) });
    }
    {
        const Colour c (0xffa9c46c);
        addSound ("RUSTY CHAINS", "chainLevel", c, "Clinking, dragging links. Lower keys swing heavier chain.",
                  { makeKnob ("chainRattle", "RATTLE", c), makeKnob ("chainRust", "RUST", c) });
    }
    {
        const Colour c (0xffff8a65);
        addSound ("HEARTBEAT", "heartLevel", c, "A heart that speeds up the longer you hold the key.",
                  { makeKnob ("heartRate", "RATE", c), makeKnob ("heartPanic", "PANIC", c) });
    }

    tormentKnob = makeKnob ("dread", "TORMENT", pal::blood);
    crushKnob = makeKnob ("torment", "CRUSH", pal::silver);

    // ---- EFFECTS
    auto card = [this] (const char* title, std::vector<Knob*> ks, int span = 1, Menu* m = nullptr)
    {
        Card k; k.title = title; k.knobs = std::move (ks); k.span = span; if (m != nullptr) k.right = &m->box;
        cards.push_back (std::move (k));
    };
    makeMenu (distMenu, "distType", { "Tube", "Tape", "Fuzz", "Wavefold", "Bitcrush", "Blown Speaker" },
              "Tube (warm), Tape (soft), Fuzz (hard, octave-up buzz), Wavefold (metallic), Bitcrush (broken toy) or Blown Speaker (torn, cutting out)", true);
    makeMenu (delayMenu, "delayTime", { "1/4", "1/8.", "1/8", "1/16" }, "Echo time, locked to your song's tempo", true);
    makeMenu (stingMenu, "stingType", { "Slam", "Shriek Stabs", "Sub Boom", "Metal Crash" }, "The jumpscare that notes from C6 up play", true);
    makeMenu (rateMenu, "gateRate", { "1/8", "1/16", "1/32", "1/16T" }, "How long each step is, locked to your song's tempo", false);
    const Colour fc (0xff6be38a), ac (0xffc9d4e6), dc (0xffff6b2c), rc (0xffffc83d), wc (0xff25e0c0), ec (0xff4f86ff), vc (0xffd9b8ff), sc (0xffff4d78);
    card ("FILTER / AMP", { makeKnob ("cutoff", "CUTOFF", fc), makeKnob ("resonance", "RESO", fc), makeKnob ("envAmount", "ENV", fc),
                            makeKnob ("attack", "ATTACK", ac), makeKnob ("decay", "DECAY", ac), makeKnob ("sustain", "SUSTAIN", ac), makeKnob ("release", "RELEASE", ac) }, 2);
    card ("DISTORT", { makeKnob ("distDrive", "DRIVE", dc), makeKnob ("distTone", "TONE", dc), makeKnob ("distMix", "MIX", dc) }, 1, &distMenu);
    card ("RING MOD", { makeKnob ("ringMix", "MIX", rc), makeKnob ("ringFreq", "FREQ", rc) });
    card ("WOBBLE", { makeKnob ("wobble", "DEPTH", wc) });
    card ("DELAY", { makeKnob ("delayMix", "MIX", ec), makeKnob ("delayFeedback", "FEEDBACK", ec) }, 1, &delayMenu);
    card ("REVERB", { makeKnob ("reverbMix", "MIX", vc), makeKnob ("reverbSize", "SIZE", vc) });
    card ("STING", { makeKnob ("stingLevel", "LEVEL", sc) }, 1, &stingMenu);
    zoneButton.setTooltip ("On, notes from C6 up play the jumpscare. Off, they play normal notes");
    addAndMakeVisible (zoneButton);
    zoneAtt = std::make_unique<Attach::ButtonAttachment> (proc.apvts, "stingZone", zoneButton);
    cards.back().extra = &zoneButton;

    // ---- STEP SEQUENCER, OUTPUT
    seqButton.setTooltip ("Switch the step sequencer on (automatable)");
    addAndMakeVisible (seqButton);
    seqAtt = std::make_unique<Attach::ButtonAttachment> (proc.apvts, "seqOn", seqButton);
    const std::pair<StatSlider*, const char*> stats[] = { { &depth, "gateDepth" }, { &steps, "seqSteps" }, { &swing, "seqSwing" } };
    for (auto& [s, id] : stats)
    {
        addAndMakeVisible (*s); s->setTooltip (knobTip (id) + ". Drag to change, double-click to reset");
        statAtts.push_back (std::make_unique<Attach::SliderAttachment> (proc.apvts, id, *s));
        if (auto* prm = proc.apvts.getParameter (id)) s->setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    }
    laneEditor.setComponentID ("lanes");
    addAndMakeVisible (laneEditor);
    outKnob = makeKnob ("outputDb", "OUTPUT", pal::silver);
    outKnob->label.setVisible (false);

    // ---- presets
    presetBox.getProperties().set ("preset", true);
    presetBox.onPick = [this] (int id) { loadPreset (id - 1); };
    presetBox.onChange = [this] { loadPreset (presetBox.getSelectedId() - 1); };   // the < > arrows
    presetBox.onOpen = [this] { proc.rescanUserPresets(); rebuildPresetMenu(); };
    addAndMakeVisible (presetBox);
    prevButton.onClick = [this] { stepPreset (-1); };
    nextButton.onClick = [this] { stepPreset (1); };
    saveButton.onClick = [this] { promptSave(); };
    deleteButton.onClick = [this] { confirmDelete(); };
    openButton.onClick = [this] { openPresetFolder(); };
    prevButton.setTooltip ("Previous preset"); nextButton.setTooltip ("Next preset"); saveButton.setTooltip ("Save these settings as your own preset");
    deleteButton.setTooltip ("Delete this preset (only presets you saved yourself; it asks first)");
   #if JUCE_MAC
    openButton.setTooltip ("Open your user presets folder in Finder, to back up, share or add .dreadpreset files");
   #else
    openButton.setTooltip ("Open your user presets folder in Explorer, to back up, share or add .dreadpreset files");
   #endif
    for (auto* b : { &prevButton, &nextButton, &saveButton, &openButton, &deleteButton }) addAndMakeVisible (*b);
    hellButton.getProperties().set ("hell", true);
    hellButton.setTooltip ("Randomly (but musically) re-roll every effect for a new texture. Your sources stay as they are");
    hellButton.onClick = [this] { hellText = "Hell raised: " + proc.raiseHell().toLowerCase(); hellFade = 1.0f; repaint (soundsArea); };
    addAndMakeVisible (hellButton);
    proc.rescanUserPresets();
    rebuildPresetMenu();

    keyboard.setAvailableRange (24, 108);
    keyboard.setLowestVisibleKey (24);
    keyboard.setScrollButtonsVisible (false);
    keyboard.setOctaveForMiddleC (4);   // so the key labelled C6 is the first jumpscare key
    keyboard.setColour (juce::MidiKeyboardComponent::whiteNoteColourId, juce::Colour (0xffe4dcdd));
    keyboard.setColour (juce::MidiKeyboardComponent::blackNoteColourId, juce::Colour (0xff140b0d));
    keyboard.setColour (juce::MidiKeyboardComponent::keySeparatorLineColourId, juce::Colour (0xff5a464a));
    keyboard.setColour (juce::MidiKeyboardComponent::keyDownOverlayColourId, pal::blood.withAlpha (0.8f));
    keyboard.setColour (juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId, pal::blood.withAlpha (0.25f));
    keyboard.setColour (juce::MidiKeyboardComponent::shadowColourId, juce::Colours::black.withAlpha (0.5f));
    keyboard.setColour (juce::MidiKeyboardComponent::textLabelColourId, juce::Colour (0xff5a464a));
    addAndMakeVisible (keyboard);

    addChildComponent (updateBadge);
    updateBadge.setFont (fnt::bold (10.5f, 0.05f));
    setSize (kW, kH);
    selectLoudest();
    startTimerHz (30);
}

TormentPanel::~TormentPanel()
{
    for (auto& s : sounds) s.strip->fader.setLookAndFeel (nullptr);
    setLookAndFeel (nullptr);
}

juce::String TormentPanel::knobTip (const juce::String& id)
{
    static const std::map<juce::String, juce::String> tips {
        { "droneDetune", "Makes the drone more wrong in its own way: out of tune, sagging, stalling, beating" },
        { "droneFold", "Wavefolding: harsh, buzzy overtones" },
        { "droneSub", "A pure tone one octave below, for rumble" },
        { "pianoBreak", "From an in-tune piano to sour strings, buzzing, missing strings and dead keys" },
        { "ghostBreak", "Pulls keys out of tune, drops overtones, adds rattle and dead keys" },
        { "symphonyTwist", "From a clean, warm section to sliding, scratching players and clashing notes" },
        { "organDement", "Pulls the pipes out of tune, starves them of wind and lets a wrong pipe moan" },
        { "organStops", "Pulls out more ranks of pipes: low = soft flute, high = full organ with growling reeds" },
        { "metalResonance", "How long the metal rings: low = short and scraped, high = sings and sustains" },
        { "metalTone", "Low = dark and dull, high = bright and shrill" },
        { "airMotion", "How fast the gusts rise and fall, and how fast the Demon Whispers talk" },
        { "whisperDemon", "From people whispering to deep throats with a guttural growl" },
        { "bellSinister", "From a clean church bell to cursed tuning, a doom sub-octave and sinking pitch" },
        { "chainRattle", "Low = a few slow clinks, high = frantic shaking" },
        { "chainRust", "Low = bright, ringing links, high = dull, crusty links with scraping" },
        { "heartRate", "Beats per minute" },
        { "heartPanic", "How much the heart races, pounds and skips the longer you hold the key" },
        { "dread", "The \"make it worse\" knob: seasick drift, darker filter, ring mod, sub, whispers, wobble and a bigger room" },
        { "torment", "Adds low-end weight, then crushes everything with heavy saturation" },
        { "cutoff", "Brightness. Turn it down for a muffled, from-another-room sound" },
        { "resonance", "A whistling, nasal peak at the cutoff" },
        { "envAmount", "Opens the filter as each note starts, then closes it again" },
        { "attack", "Fade-in time: short = a hit, long = a swell" },
        { "decay", "How quickly the note drops to the sustain level" },
        { "sustain", "The level held while you keep the key down" },
        { "release", "How long the note rings after you let go" },
        { "distDrive", "Distortion amount (0 = off); pick the type in the menu" },
        { "distTone", "Darkens the distorted sound to tame harshness" },
        { "distMix", "Blend of clean and distorted sound" },
        { "ringMix", "Ring modulator amount: clangy, robotic" },
        { "ringFreq", "Ring mod speed: 20 to 60 Hz throbs, higher turns metallic" },
        { "wobble", "Warped-tape pitch warble" },
        { "delayMix", "Echo level. Echoes bounce left and right" },
        { "delayFeedback", "How many times the echo repeats" },
        { "reverbMix", "How much room you hear" },
        { "reverbSize", "How big the room is. High = huge, cavernous tails" },
        { "stingLevel", "How loud the jumpscares are" },
        { "outputDb", "Master volume" },
        { "gateDepth", "GATE lane: how far the dark (unlit) steps drop the volume" },
        { "seqSteps", "Pattern length for every lane (steps past it are dimmed)" },
        { "seqSwing", "Delays every second step for a shuffle: 0 = straight, about 67% = triplet swing" }
    };
    auto it = tips.find (id);
    return it != tips.end() ? it->second : juce::String();
}

TormentPanel::Knob* TormentPanel::makeKnob (const juce::String& id, const juce::String& text, juce::Colour c)
{
    auto k = std::make_unique<Knob>();
    k->slider.setColour (juce::Slider::rotarySliderFillColourId, c);
    k->slider.setMouseDragSensitivity (220);
    k->label.setText (text, juce::dontSendNotification);
    k->label.setJustificationType (juce::Justification::centred);
    k->label.setFont (fnt::ui (10.5f, 0.04f));
    k->label.setBorderSize ({});
    k->label.setMinimumHorizontalScale (0.75f);
    k->label.setInterceptsMouseClicks (false, false);
    addAndMakeVisible (k->slider); addAndMakeVisible (k->label);
    k->slider.lookAndFeelChanged(); // rebuild the value box in our own style
    k->att = std::make_unique<Attach::SliderAttachment> (proc.apvts, id, k->slider);
    k->slider.setTooltip (knobTip (id));
    k->slider.setTitle (text); k->slider.setComponentID (id);
    if (auto* prm = proc.apvts.getParameter (id))
        k->slider.setDoubleClickReturnValue (true, prm->convertFrom0to1 (prm->getDefaultValue()));
    knobs.push_back (std::move (k));
    return knobs.back().get();
}

void TormentPanel::makeMenu (Menu& m, const juce::String& id, const juce::StringArray& items, const juce::String& tip, bool flat)
{
    m.box.getProperties().set ("flat", flat);
    m.box.addItemList (items, 1);
    m.box.setTooltip (tip);
    addAndMakeVisible (m.box);
    m.att = std::make_unique<Attach::ComboBoxAttachment> (proc.apvts, id, m.box);
}

void TormentPanel::addSound (const juce::String& title, const juce::String& levelId, juce::Colour c, const juce::String& blurb, std::vector<Knob*> ks)
{
    const int index = (int) sounds.size();
    Sound s;
    s.title = title; s.blurb = blurb; s.colour = c; s.knobs = std::move (ks);
    s.strip = std::make_unique<SoundStrip> (title, c);
    s.strip->onSelect = [this, index] { selectSound (index); };
    auto& f = s.strip->fader;
    f.setTitle (s.title + " level");
    f.setTooltip ("How loud " + s.title + " is. Click its name for its own controls");
    s.att = std::make_unique<Attach::SliderAttachment> (proc.apvts, levelId, f);
    f.setDoubleClickReturnValue (true, 0.0);
    f.onDragStart = [this, index] { selectSound (index); };
    f.onValueChange = [this, index]
    {
        auto& snd = sounds[(size_t) index];
        snd.strip->repaint();
        if ((size_t) index < ring.arcs.size()) { ring.arcs[(size_t) index].amount = (float) snd.strip->fader.getValue(); ring.repaint(); }
        if (index == selected) repaint (editArea.withHeight (60));
    };
    addAndMakeVisible (*s.strip);
    ring.arcs.push_back ({ c, (float) f.getValue() });
    sounds.push_back (std::move (s));
}

void TormentPanel::selectSound (int index)
{
    selected = juce::jlimit (0, (int) sounds.size() - 1, index);
    for (int i = 0; i < (int) sounds.size(); ++i)
    {
        auto& s = sounds[(size_t) i];
        const bool on = i == selected;
        if (s.strip->selected != on) { s.strip->selected = on; s.strip->repaint(); }
        for (auto* k : s.knobs) { k->slider.setVisible (on); k->label.setVisible (on); }
    }
    const bool drone = sounds[(size_t) selected].hasMenu;
    droneMenu.box.setVisible (drone); dronePrev.setVisible (drone); droneNext.setVisible (drone);
    ring.selected = selected; ring.repaint();
    repaint (editArea);
}

// opens on (and presets jump to) the loudest source, so there's something to tweak
void TormentPanel::selectLoudest()
{
    int loudest = 0;
    for (int i = 1; i < (int) sounds.size(); ++i)
        if (sounds[(size_t) i].strip->fader.getValue() > sounds[(size_t) loudest].strip->fader.getValue() + 1e-6) loudest = i;
    selectSound (loudest);
}

void TormentPanel::stepDroneType (int delta)
{
    if (auto* p = proc.apvts.getParameter ("droneType"))
    {
        const int cur = (int) proc.apvts.getRawParameterValue ("droneType")->load();
        const int next = (cur + delta + dread::kNumDroneTypes) % dread::kNumDroneTypes;
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 ((float) next));
        p->endChangeGesture();
    }
}

void TormentPanel::placeKnob (Knob& k, juce::Rectangle<int> cell, int dial)
{
    if (k.slider.getProperties()["side"])
    {
        k.slider.setBounds (cell);
        k.label.setJustificationType (juce::Justification::centredLeft);
        k.label.setBounds (cell.withTrimmedLeft (cell.getHeight() + 4).withHeight (cell.getHeight() / 2));
        return;
    }
    const auto r = cell.withHeight (dial + 26);
    k.slider.setBounds (r);
    k.label.setBounds (r.withTrimmedTop (dial).withHeight (13));
}

void TormentPanel::resized()
{
    // header
    presetArea = { 392, 35, 490, 40 };
    {
        auto r = presetArea.reduced (4);
        prevButton.setBounds (r.removeFromLeft (32));
        deleteButton.setBounds (r.removeFromRight (70)); openButton.setBounds (r.removeFromRight (56)); saveButton.setBounds (r.removeFromRight (56));
        r.removeFromRight (8);
        nextButton.setBounds (r.removeFromRight (32));
        presetBox.setBounds (r);
    }
    hellButton.setBounds (896, 35, 156, 40);
    updateBadge.setBounds (896, 80, 156, 20);

    // the crest and macros, the source faders
    ringArea   = { 20, 106, 300, 316 };
    soundsArea = { 334, 106, 886, 316 };
    ring.setBounds (ringArea.getX() + 24, ringArea.getY() + 5, 252, 252);
    {
        auto r = ringArea.withTrimmedTop (260).withHeight (46).reduced (14, 0);
        const int w = r.getWidth() / 2;
        for (auto* k : { tormentKnob, crushKnob })
        {
            k->slider.getProperties().set ("side", true); k->slider.lookAndFeelChanged();
            k->label.setFont (fnt::title (12.0f, 0.06f));
            placeKnob (*k, r.removeFromLeft (w), 0);
        }
    }
    {
        auto r = soundsArea.reduced (16, 14).withTrimmedTop (32);
        const int n = (int) sounds.size(), gap = 6;
        const float w = (float) (r.getWidth() - gap * (n - 1)) / (float) n;
        for (int i = 0; i < n; ++i)
            sounds[(size_t) i].strip->setBounds (juce::Rectangle<float> ((float) r.getX() + (float) i * (w + (float) gap), (float) r.getY(), w, (float) r.getHeight()).toNearestInt());
    }

    // the selected source, effects
    editArea = { 20, 436, 300, 264 };
    fxArea   = { 334, 436, 886, 264 };
    for (auto& s : sounds)
    {
        auto r = editArea.reduced (16, 0).withTrimmedTop (s.hasMenu ? 98 : 70);
        const int w = r.getWidth() / 3;
        for (size_t i = 0; i < s.knobs.size(); ++i) placeKnob (*s.knobs[i], { r.getX() + (int) i * w, r.getY(), w, 80 }, s.hasMenu ? 48 : 54);
    }
    {
        auto r = editArea.reduced (16, 0).withTrimmedTop (62).withHeight (28);
        droneNext.setBounds (r.removeFromRight (30)); dronePrev.setBounds (r.removeFromRight (30)); r.removeFromRight (4);
        droneMenu.box.setBounds (r);
    }
    {
        auto r = fxArea.reduced (16, 0).withTrimmedTop (42).withTrimmedBottom (12);
        const float gap = 8.0f, w = ((float) r.getWidth() - 3 * gap) / 4.0f, h = ((float) r.getHeight() - gap) / 2.0f;
        int slot = 0;
        for (auto& c : cards)
        {
            c.bounds = juce::Rectangle<float> ((float) r.getX() + (float) (slot % 4) * (w + gap), (float) r.getY() + (float) (slot / 4) * (h + gap),
                                               w * (float) c.span + gap * (float) (c.span - 1), h).toNearestInt();
            slot += c.span;
            if (c.right != nullptr) c.right->setBounds (c.bounds.getRight() - 106, c.bounds.getY() + 5, 100, 18);
            auto k = c.bounds.reduced (6, 0).withTrimmedTop (27);
            if (c.extra != nullptr) c.extra->setBounds (k.removeFromRight (92).withHeight (24).translated (-8, 10));
            const int cw = k.getWidth() / (int) c.knobs.size();
            for (auto* kn : c.knobs) placeKnob (*kn, k.removeFromLeft (cw), 43);
        }
    }

    // sequencer, output, keyboard
    seqArea = { 20, 714, 886, 228 };
    outArea = { 920, 714, 300, 228 };
    {
        auto r = seqArea.reduced (16, 12);
        auto row = r.removeFromTop (24);
        row.removeFromLeft ((int) fnt::width (fnt::title (16.0f), "Step Sequencer") + 14);
        seqButton.setBounds (row.removeFromLeft (44)); row.removeFromLeft (10);
        rateMenu.box.setBounds (row.removeFromLeft (74));
        for (auto* s : { &swing, &steps, &depth }) { s->setBounds (row.removeFromRight (s->idealWidth())); row.removeFromRight (6); }
        r.removeFromTop (8);
        laneEditor.setBounds (r);
    }
    {
        auto r = outArea.reduced (16, 12);
        meterArea = r.removeFromRight (40);
        r.removeFromTop (30);
        placeKnob (*outKnob, r.withSizeKeepingCentre (130, 136), 110);
    }
    keyboard.setBounds (20, 956, 1200, 72);
    keyboard.setKeyWidth (1200.0f / 50.0f);
}

void TormentPanel::paint (juce::Graphics& g)
{
    {
        juce::ColourGradient bg (pal::bgRed, 200.0f, 230.0f, pal::bgDeep, 1180.0f, 560.0f, true);
        bg.addColour (0.5, pal::bgMid);
        g.setGradientFill (bg); g.fillAll();
    }
    // header
    g.setColour (pal::text); g.setFont (fnt::title (46.0f, 0.14f));
    g.drawText ("TORMENT", 21, 18, 360, 56, juce::Justification::centredLeft, false);
    const auto tag = fnt::ui (11.0f, 0.3f);
    g.setFont (tag); g.setColour (pal::rose);
    g.drawText ("HORROR TEXTURE DESIGNER", 24, 72, 300, 18, juce::Justification::centredLeft, false);
    g.setFont (fnt::ui (11.0f, 0.08f)); g.setColour (pal::dim);
    g.drawText ("v" + juce::String (JucePlugin_VersionString), 24 + (int) fnt::width (tag, "HORROR TEXTURE DESIGNER") + 6, 72, 80, 18, juce::Justification::centredLeft, false);

    g.setColour (pal::panel); g.fillRoundedRectangle (presetArea.toFloat(), 20.0f);
    g.setColour (pal::lineHot.withMultipliedAlpha (0.7f)); g.drawRoundedRectangle (presetArea.toFloat().reduced (0.5f), 20.0f, 1.0f);
    g.setColour (pal::line); g.fillRect (nextButton.getRight() + 3, presetArea.getY() + 10, 1, 20);

    g.setColour (pal::text); g.setFont (fnt::title (16.0f, 0.04f));
    g.drawText ("Castle Danger", 1070, 38, 150, 20, juce::Justification::centredRight, false);
    g.setColour (pal::muted); g.setFont (fnt::ui (9.5f, 0.28f));
    g.drawText ("MUSIC COMPANY", 1080, 57, 143, 14, juce::Justification::centredRight, false);

    for (auto& a : { ringArea, soundsArea, editArea, fxArea, seqArea, outArea }) drawPanel (g, a);
    auto heading = [&g] (const char* t, juce::Rectangle<int> a)
    {
        g.setColour (pal::silver); g.setFont (fnt::title (16.0f));
        g.drawText (t, a.getX() + 16, a.getY() + 12, a.getWidth() - 32, 24, juce::Justification::centredLeft, false);
        return a.getX() + 16 + (int) fnt::width (fnt::title (16.0f), t) + 14;
    };
    heading ("The Sources", soundsArea);
    {
        const auto r = soundsArea.withHeight (24).translated (-16, 12).toFloat();
        const float hell = juce::jlimit (0.0f, 1.0f, hellFade * 3.0f);   // holds, then fades
        if (hell > 0.0f) { g.setColour (pal::rose.withAlpha (hell)); g.setFont (fnt::title (14.0f, 0.04f)); g.drawText (hellText, r, juce::Justification::centredRight, false); }
        else             { g.setColour (pal::muted); g.setFont (fnt::ui (11.0f)); g.drawText ("Stack any of them. 0% is off. Click one to edit it.", r, juce::Justification::centredRight, false); }
    }
    {
        const int x = heading ("Effects", fxArea);
        g.setGradientFill (juce::ColourGradient (pal::lineHot, (float) x, 0, juce::Colours::transparentBlack, (float) fxArea.getRight() - 16.0f, 0, false));
        g.fillRect (x, fxArea.getY() + 24, fxArea.getRight() - 16 - x, 1);
    }
    heading ("Step Sequencer", seqArea); heading ("Output", outArea);

    // the selected source
    if (juce::isPositiveAndBelow (selected, (int) sounds.size()))
    {
        const auto& s = sounds[(size_t) selected];
        auto r = editArea.reduced (16, 12);
        g.setColour (pal::muted); g.setFont (fnt::ui (10.0f, 0.24f)); g.drawText ("EDITING", r.getX(), r.getY(), 100, 13, juce::Justification::centredLeft, false);
        const auto pct = juce::String (juce::roundToInt (s.strip->fader.getValue() * 100.0)) + "%";
        g.setFont (fnt::mono (12.0f)); g.setColour (pal::text); g.drawText (pct, r.getRight() - 40, r.getY() - 2, 40, 18, juce::Justification::centredRight, false);
        g.setColour (pal::muted); g.drawText ("LEVEL", r.getRight() - (int) fnt::width (fnt::mono (12.0f), pct) - 46, r.getY() - 2, 54, 18, juce::Justification::centredLeft, false);
        g.setColour (s.colour); g.setFont (fnt::title (21.0f, 0.0f)); g.drawFittedText (s.title, r.getX(), r.getY() + 15, r.getWidth(), 28, juce::Justification::centredLeft, 1, 0.8f);
        const int y = editArea.getY() + (s.hasMenu ? 184 : 166);
        g.setColour (pal::line); g.fillRect (r.getX(), y, r.getWidth(), 1);
        juce::AttributedString t; t.append (s.blurb, fnt::ui (12.5f), juce::Colour (0xffc9bcbf)); t.setLineSpacing (3.0f);
        t.draw (g, juce::Rectangle<int> (r.getX(), y + 11, r.getWidth(), editArea.getBottom() - y - 14).toFloat());
    }

    for (auto& c : cards)
    {
        const auto r = c.bounds.toFloat();
        g.setColour (pal::card); g.fillRoundedRectangle (r, 12.0f);
        g.setColour (pal::lineSoft); g.drawRoundedRectangle (r.reduced (0.5f), 12.0f, 1.0f);
        g.setColour (pal::text); g.setFont (fnt::bold (10.5f, 0.12f));
        g.drawText (c.title, c.bounds.getX() + 9, c.bounds.getY() + 7, 150, 14, juce::Justification::centredLeft, false);
    }

    // meters
    auto bar = [&g] (juce::Rectangle<float> b, float level, const char* name)
    {
        const auto lbl = b.removeFromBottom (13.0f);
        g.setColour (pal::muted); g.setFont (fnt::ui (8.5f)); g.drawText (name, lbl, juce::Justification::centredBottom, false);
        b = b.withSizeKeepingCentre (7.0f, b.getHeight());
        g.setColour (pal::track.withAlpha (0.6f)); g.fillRoundedRectangle (b, 3.5f);
        const float frac = juce::jlimit (0.0f, 1.0f, (juce::Decibels::gainToDecibels (level, -60.0f) + 48.0f) / 48.0f);
        if (frac < 0.01f) return;
        juce::ColourGradient m (juce::Colour (0xff2fd27a), 0, b.getBottom(), juce::Colour (0xffff3b4e), 0, b.getY(), false);
        m.addColour (0.7, juce::Colour (0xff2fd27a)); m.addColour (0.86, juce::Colour (0xffe8d44d));
        juce::Graphics::ScopedSaveState ss (g);
        g.reduceClipRegion (b.withTop (b.getBottom() - b.getHeight() * frac).getSmallestIntegerContainer());
        g.setGradientFill (m); g.fillRoundedRectangle (b, 3.5f);
    };
    auto m = meterArea.toFloat();
    bar (m.removeFromLeft (20.0f), meterL, "L"); bar (m, meterR, "R");
}

void TormentPanel::paintOverChildren (juce::Graphics& g)
{
    // the jumpscare keys
    if (! zoneButton.getToggleState() || dialog != nullptr) return;
    const auto k = keyboard.getBounds().toFloat();
    const auto z = k.withLeft (k.getX() + keyboard.getRectangleForKey (dread::Engine::kStingNote).getX());
    if (! g.getClipBounds().toFloat().intersects (z)) return;
    g.setColour (pal::blood.withAlpha (0.2f)); g.fillRect (z);
    g.setColour (pal::blood); g.fillRect (z.withWidth (2.0f));
}

void TormentPanel::timerCallback()
{
    const float l = proc.outLevelL.exchange (0.0f), r = proc.outLevelR.exchange (0.0f), pl = meterL, pr = meterR;
    meterL = std::max (l, meterL * 0.85f); meterR = std::max (r, meterR * 0.85f);
    if (std::abs (pl - meterL) + std::abs (pr - meterR) > 1.0e-4f) repaint (meterArea.expanded (6, 2));
    ring.setLevel (std::max (meterL, meterR));

    if (hellFade > 0.0f)
    {
        hellFade = hellFade > 0.004f ? hellFade - 1.0f / 135.0f : 0.0f;   // about 4.5 seconds
        repaint (soundsArea.withHeight (40));
    }
    const int current = proc.getCurrentProgram() + 1;
    if (dialog == nullptr && ! presetBox.isPopupActive() && (presetBox.getSelectedId() != current || presetBox.getText() != proc.getProgramName (current - 1)))
        rebuildPresetMenu();
    laneEditor.update (proc.getCurrentStep(), (int) proc.apvts.getRawParameterValue ("seqSteps")->load(), seqButton.getToggleState());
    if (zoneButton.getToggleState() != zoneShown) { zoneShown = ! zoneShown; repaint (keyboard.getBounds()); }
}

//==============================================================================
// Preset menu ids are program numbers + 1: factory presets first, then your own
void TormentPanel::rebuildPresetMenu()
{
    presetBox.clear (juce::dontSendNotification);
    const int f = proc.getNumFactoryPresets(), n = proc.getNumPrograms();
    presetBox.addSectionHeading ("Factory presets");
    for (int i = 0; i < f; ++i)
    {
        const auto name = proc.getProgramName (i);
        if (name == "Grave Pressure")   { presetBox.addSeparator(); presetBox.addSectionHeading ("Drone types"); }
        if (name == "Shifting Spirits") { presetBox.addSeparator(); presetBox.addSectionHeading ("Step sequencer"); }
        presetBox.addItem (name, i + 1);
    }
    presetBox.addSeparator();
    presetBox.addSectionHeading ("User presets");
    if (n == f) { presetBox.addItem ("(none saved yet)", 8999); presetBox.setItemEnabled (8999, false); }
    for (int i = f; i < n; ++i) presetBox.addItem (proc.getProgramName (i), i + 1);
    presetBox.setSelectedId (proc.getCurrentProgram() + 1, juce::dontSendNotification);
    deleteButton.setEnabled (proc.isUserPreset (proc.getCurrentProgram()));
}

void TormentPanel::loadPreset (int program)
{
    if (! juce::isPositiveAndBelow (program, proc.getNumPrograms())) return;
    proc.loadProgram (program);
    if (proc.getCurrentProgram() != program) { showMessage ("Couldn't load preset", "That preset file is missing or damaged."); return; }
    deleteButton.setEnabled (proc.isUserPreset (program));
    selectLoudest();
}

void TormentPanel::stepPreset (int delta)
{
    const int n = proc.getNumPrograms();
    presetBox.setSelectedId ((proc.getCurrentProgram() + delta + n) % n + 1, juce::sendNotificationSync);
}

void TormentPanel::openPresetFolder()
{
    auto folder = TormentProcessor::getUserPresetFolder();
    if (! folder.createDirectory() || ! folder.startAsProcess()) // opens the folder itself in Finder / Explorer
        showMessage ("Couldn't open the presets folder", "Your user presets live in:\n" + folder.getFullPathName());
}

void PresetMenu::showPopup()
{
    if (onOpen) onOpen();
    // same as ComboBox::showPopup, except the result is always reported, even when it's the item already selected
    auto* root = getRootMenu();
    if (root == nullptr || root->getNumItems() == 0) { juce::ComboBox::showPopup(); return; }
    juce::PopupMenu menu (*root);
    const int selected = getSelectedId();
    for (juce::PopupMenu::MenuItemIterator it (menu, true); it.next();)
        if (auto& item = it.getItem(); item.itemID != 0) item.isTicked = item.itemID == selected;
    menu.setLookAndFeel (&getLookAndFeel());
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)
                            .withItemThatMustBeVisible (selected).withInitiallySelectedItem (selected)
                            .withMinimumWidth (getWidth()).withMaximumNumColumns (1).withStandardItemHeight (getHeight()),
                        [safe = juce::Component::SafePointer<PresetMenu> (this)] (int result)
                        {
                            if (safe == nullptr) return;
                            safe->hidePopup(); // tells the ComboBox its list has closed; without this it never opens again
                            if (result == 0) return;
                            if (result == safe->getSelectedId()) { if (safe->onPick) safe->onPick (result); }
                            else safe->setSelectedId (result, juce::sendNotificationSync);
                        });
}

void TormentPanel::showDialog (const juce::String& title, const juce::String& message, bool withTextField, const juce::String& initialText,
                                  juce::StringArray buttons, std::function<void (int, const juce::String&)> onResult)
{
    juce::Component::SafePointer<TormentPanel> safe (this);
    dialog = std::make_unique<PresetDialog> (title, message, withTextField, initialText, buttons,
        [safe, onResult] (int index, const juce::String& text)
        {
            // close first, then act (the result may open another dialog)
            juce::MessageManager::callAsync ([safe, onResult, index, text]
            {
                if (safe == nullptr) return;
                safe->dialog.reset();
                if (onResult) onResult (index, text);
            });
        });
    addAndMakeVisible (*dialog);
    dialog->setBounds (getLocalBounds());
}

void TormentPanel::showMessage (const juce::String& title, const juce::String& text)
{
    showDialog (title, text, false, {}, { "OK" }, {});
}

void TormentPanel::promptSave()
{
    const int cur = proc.getCurrentProgram();
    juce::Component::SafePointer<TormentPanel> safe (this);
    auto doSave = [safe] (const juce::String& name)
    {
        if (safe == nullptr) return;
        if (! safe->proc.saveUserPreset (name))
            safe->showMessage ("Couldn't save preset", "Torment couldn't write the preset file to:\n" + TormentProcessor::getUserPresetFolder().getFullPathName());
        else safe->rebuildPresetMenu();
    };
    showDialog ("Save preset", "Name your preset:", true, proc.isUserPreset (cur) ? proc.getProgramName (cur) : juce::String(), { "Save", "Cancel" },
        [safe, doSave] (int button, const juce::String& text)
        {
            if (button != 0 || safe == nullptr) return;
            const auto name = text.trim();
            if (name.isEmpty()) { safe->showMessage ("Save preset", "Please enter a name for the preset."); return; }
            if (safe->proc.userPresetExists (name))
                safe->showDialog ("Replace preset?", "A preset named \"" + name + "\" already exists. Replace it with the current settings?",
                                  false, {}, { "Replace", "Cancel" }, [doSave, name] (int b, const juce::String&) { if (b == 0) doSave (name); });
            else doSave (name);
        });
}

void TormentPanel::confirmDelete()
{
    const int prog = proc.getCurrentProgram();
    if (! proc.isUserPreset (prog)) return;
    const auto name = proc.getProgramName (prog);
    juce::Component::SafePointer<TormentPanel> safe (this);
    showDialog ("Delete preset?", "Delete \"" + name + "\"? This can't be undone.", false, {}, { "Delete", "Cancel" },
                [safe, prog, name] (int b, const juce::String&)
                {
                    if (b != 0 || safe == nullptr || safe->proc.getProgramName (prog) != name) return;
                    safe->proc.deleteUserPreset (prog);
                    safe->rebuildPresetMenu();
                });
}

//==============================================================================
PresetDialog::PresetDialog (const juce::String& t, const juce::String& m, bool withTextField, const juce::String& initialText,
                            juce::StringArray names, std::function<void (int, const juce::String&)> cb)
    : title (t), message (m), hasField (withTextField), onClose (std::move (cb))
{
    setWantsKeyboardFocus (true);
    if (hasField)
    {
        field.setText (initialText, false);
        field.setInputRestrictions (60);
        field.setSelectAllWhenFocused (true);
        field.setFont (fnt::ui (14.0f));
        field.setIndents (10, 8);
        field.onReturnKey = [this] { finish (0); };
        field.onEscapeKey = [this] { finish ((int) buttons.size() - 1); };
        addAndMakeVisible (field);
    }
    for (int i = 0; i < names.size(); ++i)
    {
        auto* b = buttons.add (new juce::TextButton (names[i].toUpperCase()));
        b->getProperties().set ("solid", true);
        b->onClick = [this, i] { finish (i); };
        addAndMakeVisible (b);
    }
}

void PresetDialog::parentHierarchyChanged()
{
    if (isShowing())
        juce::MessageManager::callAsync ([sp = juce::Component::SafePointer<PresetDialog> (this)]
        {
            if (sp == nullptr) return;
            if (sp->hasField) sp->field.grabKeyboardFocus(); else sp->grabKeyboardFocus();
        });
}

void PresetDialog::finish (int index)
{
    if (onClose == nullptr) return;
    auto cb = std::move (onClose);
    onClose = nullptr;
    cb (index, field.getText());
}

bool PresetDialog::keyPressed (const juce::KeyPress& k)
{
    if (k == juce::KeyPress::returnKey) { finish (0); return true; }
    if (k == juce::KeyPress::escapeKey) { finish ((int) buttons.size() - 1); return true; }
    return true; // keep keys from leaking to the host while the dialog is open
}

void PresetDialog::resized()
{
    panel = getLocalBounds().withSizeKeepingCentre (420, hasField ? 200 : 170);
    auto r = panel.reduced (24, 20);
    r.removeFromTop (32); // title
    r.removeFromTop (hasField ? 24 : 52); // message
    if (hasField) r.removeFromTop (4);
    if (hasField) field.setBounds (r.removeFromTop (34));
    auto row = r.removeFromBottom (32);
    for (int i = (int) buttons.size() - 1; i >= 0; --i) { buttons[i]->setBounds (row.removeFromRight (100)); row.removeFromRight (8); }
}

void PresetDialog::paint (juce::Graphics& g)
{
    g.fillAll (pal::bgDeep.withAlpha (0.78f));
    drawPanel (g, panel);
    g.setColour (pal::blood.withAlpha (0.6f)); g.drawRoundedRectangle (panel.toFloat().reduced (0.5f), 16.0f, 1.0f);
    auto r = panel.reduced (24, 20);
    g.setColour (pal::silver); g.setFont (fnt::title (18.0f, 0.04f));
    g.drawText (title, r.removeFromTop (32), juce::Justification::centredLeft);
    g.setColour (pal::text); g.setFont (fnt::ui (13.0f));
    g.drawFittedText (message, r.removeFromTop (hasField ? 24 : 52), juce::Justification::topLeft, 3);
}

//==============================================================================
StepLaneEditor::StepLaneEditor (juce::AudioProcessorValueTreeState& s) : state (s)
{
    for (int l = 0; l < NumLanes; ++l)
        for (int i = 0; i < 16; ++i)
            params[(size_t) l][(size_t) i] = state.getParameter (kLaneIdPrefix[l] + juce::String (i));
    setRepaintsOnMouseActivity (false);
}

float StepLaneEditor::plain (int ln, int step) const
{
    auto* p = param (ln, step);
    return p != nullptr ? p->convertFrom0to1 (p->getValue()) : 0.0f;
}

void StepLaneEditor::setPlain (int ln, int step, float v)
{
    auto* p = param (ln, step);
    if (p == nullptr) return;
    const float norm = p->convertTo0to1 (p->getNormalisableRange().snapToLegalValue (v));
    if (std::abs (p->getValue() - norm) < 1.0e-6f) return;
    p->beginChangeGesture();
    p->setValueNotifyingHost (norm);
    p->endChangeGesture();
    repaint();
}

bool StepLaneEditor::laneUsed (int ln) const
{
    for (int i = 0; i < 16; ++i)
        if (auto* p = param (ln, i))
        {
            if (ln == Gate) { if (p->getValue() < 0.5f) return true; continue; }   // a dark step
            if (std::abs (p->getValue() - p->getDefaultValue()) > 1.0e-4f) return true;
        }
    return false;
}

void StepLaneEditor::resized()
{
    auto r = getLocalBounds();
    auto t = r.removeFromTop (26);
    for (int l = 0; l < NumLanes; ++l)
    {
        tabs[(size_t) l] = t.removeFromLeft ((int) fnt::width (fnt::bold (10.0f, 0.08f), kLaneNames[l]) + 22);
        t.removeFromLeft (4);
    }
    clearArea = t.removeFromRight (52);
    t.removeFromRight (4);
    readout = t;
    r.removeFromTop (8);
    labelCol = r.removeFromLeft (64);
    numbers = r.removeFromBottom (13);
    r.removeFromBottom (2);
    labelCol = labelCol.withBottom (r.getBottom());
    grid = r;
}

juce::Rectangle<float> StepLaneEditor::cellBounds (int step) const
{
    // 16 cells in four groups of four, with a slightly wider gap between groups
    const float groupGap = 4.0f, gw = ((float) grid.getWidth() - 3.0f * groupGap) / 16.0f;
    const float x = (float) grid.getX() + (float) step * gw + (float) (step / 4) * groupGap;
    return { x + 1.5f, (float) grid.getY(), gw - 3.0f, (float) grid.getHeight() };
}

int StepLaneEditor::stepAtX (float x) const
{
    for (int i = 0; i < 16; ++i)
    {
        const auto c = cellBounds (i).expanded (3.5f, 0);
        if (x >= c.getX() && x < c.getRight()) return i;
    }
    if (x < (float) grid.getX()) return 0;
    if (x >= (float) grid.getRight()) return 15;
    return -1;
}

float StepLaneEditor::valueForY (float y) const
{
    return juce::jlimit (0.0f, 1.0f, 1.0f - (y - (float) grid.getY()) / (float) std::max (1, grid.getHeight()));
}

juce::String StepLaneEditor::valueText (int ln, int step) const
{
    const float v = plain (ln, step);
    switch (ln)
    {
        case Gate:    return v > 0.5f ? "PLAYS" : "DROPS";
        case Reverse: return v > 0.5f ? "BACK" : "NORMAL";
        case Drone:
        {
            const int d = juce::roundToInt (v);
            if (d == 0) return "As set (" + juce::String (dread::droneTypeName (juce::roundToInt (state.getRawParameterValue ("droneType")->load()))) + ")";
            return juce::String (dread::droneTypeName (d - 1));
        }
        case Ratchet: return juce::String (juce::roundToInt (v)) + "x";
        default:      if (auto* p = param (ln, step)) return p->getText (p->getValue(), 16); return {};
    }
}

void StepLaneEditor::resetStep (int step)
{
    if (auto* p = param (lane, step)) setPlain (lane, step, p->convertFrom0to1 (p->getDefaultValue()));
    if (lane == Gate) setPlain (Gate, step, 1.0f); // reset = plays (the factory pattern is only a starting point)
}

void StepLaneEditor::showDroneMenu (int step)
{
    juce::PopupMenu m;
    m.setLookAndFeel (&getLookAndFeel());
    const int current = juce::roundToInt (plain (Drone, step));
    m.addSectionHeader ("Step " + juce::String (step + 1) + " drone");
    m.addItem (1, "As set (the Drone source's type)", true, current == 0);
    for (const auto& gr : kDroneGroups)
    {
        m.addSectionHeader (gr.heading);
        for (int t = gr.first; t <= gr.last; ++t) m.addItem (t + 2, dread::droneTypeName (t), true, current == t + 1);
    }
    juce::Component::SafePointer<StepLaneEditor> safe (this);
    m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (this)
                         .withTargetScreenArea (localAreaToGlobal (cellBounds (step).toNearestInt())),
                     [safe, step] (int result)
                     {
                         if (safe != nullptr && result > 0) safe->setPlain (Drone, step, (float) (result - 1));
                     });
}

void StepLaneEditor::paintAt (juce::Point<float> pos, bool first)
{
    const int step = stepAtX (pos.x);
    if (step < 0) return;
    const float t = valueForY (pos.y);
    switch (lane)
    {
        case Gate: case Reverse:
            if (first) dragValue = plain (lane, step) > 0.5f ? 0.0f : 1.0f;
            setPlain (lane, step, dragValue);
            break;
        case Drone:
            // a click opens the menu (on mouse up); dragging off the step copies its drone across
            if (first) { downStep = step; movedOff = false; dragValue = plain (Drone, step); }
            else if (step != downStep || movedOff) { movedOff = true; setPlain (Drone, step, dragValue); }
            break;
        case Pan:     { float v = t * 2.0f - 1.0f; if (std::abs (v) < 0.07f) v = 0.0f; setPlain (Pan, step, v); break; }
        case Filter:  setPlain (Filter, step, t > 0.97f ? 1.0f : t); break;
        case Pitch:   setPlain (Pitch, step, (float) juce::roundToInt (t * 24.0f - 12.0f)); break;
        case Chance:  setPlain (Chance, step, (float) juce::roundToInt (t * 20.0f) / 20.0f); break;
        case Ratchet: setPlain (Ratchet, step, (float) juce::jlimit (1, 4, 1 + (int) (t * 4.0f))); break;
        default: break;
    }
    hover = step;
}

void StepLaneEditor::mouseDown (const juce::MouseEvent& e)
{
    const auto pos = e.position;
    lastMouse = pos;
    for (int l = 0; l < NumLanes; ++l)
        if (tabs[(size_t) l].toFloat().contains (pos)) { setLane (l); return; }
    if (clearArea.toFloat().contains (pos))
    {
        for (int i = 0; i < 16; ++i) resetStep (i);
        return;
    }
    if (! grid.toFloat().expanded (4.0f, 0).contains (pos)) return;
    if (e.mods.isPopupMenu()) { const int st = stepAtX (pos.x); if (st >= 0) resetStep (st); return; }
    dragging = true;
    paintAt (pos, true);
}

void StepLaneEditor::mouseDrag (const juce::MouseEvent& e)
{
    lastMouse = e.position;
    if (dragging) paintAt (e.position, false);
}

void StepLaneEditor::mouseUp (const juce::MouseEvent&)
{
    if (dragging && lane == Drone && ! movedOff && downStep >= 0) showDroneMenu (downStep);
    dragging = false; downStep = -1;
}

void StepLaneEditor::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! grid.toFloat().contains (e.position) || lane == Gate || lane == Reverse || lane == Drone) return; // toggles / menu: a double-click is two clicks
    const int st = stepAtX (e.position.x);
    if (st >= 0) resetStep (st);
}

void StepLaneEditor::mouseMove (const juce::MouseEvent& e)
{
    lastMouse = e.position;
    const int h = grid.toFloat().expanded (4.0f, 0).contains (e.position) ? stepAtX (e.position.x) : -1;
    if (h != hover) { hover = h; repaint (readout); }
}

void StepLaneEditor::mouseExit (const juce::MouseEvent&) { if (hover != -1) { hover = -1; repaint (readout); } }

juce::String StepLaneEditor::getTooltip()
{
    for (int l = 0; l < NumLanes; ++l)
        if (tabs[(size_t) l].toFloat().contains (lastMouse)) return kLaneTips[l];
    if (clearArea.toFloat().contains (lastMouse)) return "Reset every step of this lane";
    if (grid.toFloat().contains (lastMouse)) return juce::String (kLaneTips[lane]) + ". Right-click a step to reset it";
    return {};
}

void StepLaneEditor::update (int currentStep, int numSteps, bool isRunning)
{
    juce::int64 h = (juce::int64) lane * 1000003 + (isRunning ? currentStep : -1) * 131 + numSteps * 7 + (isRunning ? 1 : 0);
    h = h * 31 + juce::roundToInt (state.getRawParameterValue ("droneType")->load());
    for (int l = 0; l < NumLanes; ++l)
        for (int i = 0; i < 16; ++i)
            if (auto* p = param (l, i))
                h = h * 31 + (juce::int64) juce::roundToInt (p->getValue() * 10000.0f);
    if (h == lastHash) return;
    lastHash = h; cur = currentStep; len = numSteps; running = isRunning;
    repaint();
}

void StepLaneEditor::paint (juce::Graphics& g)
{
    // ---- lane tabs; a lane that's been programmed shows a dot
    for (int l = 0; l < NumLanes; ++l)
    {
        const auto r = tabs[(size_t) l].toFloat().reduced (0.5f);
        const bool sel = l == lane; const auto c = kLaneColours[l];
        g.setColour (sel ? c : pal::pill); g.fillRoundedRectangle (r, r.getHeight() * 0.5f);
        if (! sel) { g.setColour (c.withAlpha (0.35f)); g.drawRoundedRectangle (r, r.getHeight() * 0.5f, 1.0f); }
        g.setColour (sel ? pal::ink : c); g.setFont (fnt::bold (10.0f, 0.08f));
        g.drawText (kLaneNames[l], r, juce::Justification::centred, false);
        if (laneUsed (l)) g.fillEllipse (juce::Rectangle<float> (4.0f, 4.0f).withCentre ({ r.getRight() - 6.5f, r.getY() + 6.5f }));
    }
    g.setColour (pal::muted); g.setFont (fnt::ui (10.0f, 0.1f));
    g.drawText ("CLEAR", clearArea, juce::Justification::centred, false);
    g.setColour (pal::lineHot.withMultipliedAlpha (0.6f)); g.drawRoundedRectangle (clearArea.toFloat().reduced (0.5f), 13.0f, 1.0f);
    if (hover < 0)
    {
        g.setColour (pal::dim); g.setFont (fnt::ui (10.5f));
        g.drawFittedText (kLaneHints[lane], readout.withTrimmedRight (8), juce::Justification::centredRight, 1, 0.7f);
    }
    else
    {
        g.setColour (pal::text); g.setFont (fnt::mono (10.5f));
        g.drawFittedText (juce::String (hover + 1) + ": " + valueText (lane, hover), readout.withTrimmedRight (8), juce::Justification::centredRight, 1, 0.7f);
    }

    // ---- scale down the left
    g.setFont (fnt::ui (9.5f, 0.04f)); g.setColour (pal::dim);
    const auto lc = labelCol.toFloat().withTrimmedRight (6.0f);
    auto label3 = [&] (const char* top, const char* mid, const char* bot)
    {
        g.drawText (top, lc.withHeight (12.0f), juce::Justification::centredLeft, false);
        g.drawText (mid, lc.withSizeKeepingCentre (lc.getWidth(), 12.0f), juce::Justification::centredLeft, false);
        g.drawText (bot, lc.withTrimmedTop (lc.getHeight() - 12.0f), juce::Justification::centredLeft, false);
    };
    const int asSet = juce::roundToInt (state.getRawParameterValue ("droneType")->load());
    switch (lane)
    {
        case Gate:    label3 ("", "PLAYS", ""); break;
        case Reverse: label3 ("", "BACK", ""); break;
        case Pan:     label3 ("RIGHT", "CENTRE", "LEFT"); break;
        case Filter:  label3 ("OPEN", "", "DARK"); break;
        case Pitch:   label3 ("+12 st", "0", "-12 st"); break;
        case Chance:  label3 ("ALWAYS", "50%", "NEVER"); break;
        case Ratchet:
            for (int k = 0; k < 4; ++k)
                g.drawText (juce::String (4 - k) + "x", lc.withY ((float) grid.getY() + (float) k * (float) grid.getHeight() / 4.0f).withHeight ((float) grid.getHeight() / 4.0f), juce::Justification::centredLeft, false);
            break;
        case Drone:   label3 ("", "TYPE", ""); break;
        default: break;
    }

    const auto col = kLaneColours[lane];
    for (int i = 0; i < 16; ++i)
    {
        const auto c = cellBounds (i);
        const float alpha = (i < len ? 1.0f : 0.3f) * (running ? 1.0f : 0.6f), v = plain (lane, i);
        g.setColour (pal::well); g.fillRoundedRectangle (c, 5.0f);
        g.setColour (pal::lineSoft); g.drawRoundedRectangle (c.reduced (0.5f), 5.0f, 1.0f);

        auto lit = [&] (juce::Rectangle<float> r, juce::Colour k)
        {
            if (r.getHeight() < 0.5f) return;
            g.setGradientFill (juce::ColourGradient (k.withAlpha (alpha), 0, r.getY(), k.withAlpha (alpha * 0.4f), 0, std::max (r.getBottom(), r.getY() + 30.0f), false));
            g.fillRoundedRectangle (r, 3.5f);
        };
        auto idle = [&] (juce::Rectangle<float> r) { g.setColour (col.withAlpha (0.13f * alpha)); g.fillRoundedRectangle (r, 3.5f); }; // left at its neutral setting
        auto tag = [&] (const juce::String& txt, float y)
        {
            g.setColour (pal::text.withAlpha (alpha)); g.setFont (fnt::mono (10.0f));
            g.drawText (txt, c.withY (y).withHeight (13.0f), juce::Justification::centred, false);
        };
        const auto in = c.reduced (1.5f);
        const float midY = in.getCentreY();
        switch (lane)
        {
            case Gate: if (v > 0.5f) lit (in, col); break;
            case Reverse:
                if (v > 0.5f)
                {
                    lit (in, col);
                    juce::Path tri; tri.addTriangle (in.getCentreX() - 8, midY, in.getCentreX() + 6, midY - 8, in.getCentreX() + 6, midY + 8);
                    g.setColour (pal::ink.withAlpha (alpha)); g.fillPath (tri);
                }
                break;
            case Pan: case Pitch:
            {
                const float n = lane == Pan ? v : v / 12.0f;
                g.setColour (pal::lineHot.withMultipliedAlpha (0.6f)); g.fillRect (in.getX() + 2, midY - 0.5f, in.getWidth() - 4, 1.0f);
                if (std::abs (n) > 1e-3f)
                {
                    const float h = std::abs (n) * in.getHeight() * 0.5f;
                    lit (n > 0 ? in.withTop (midY - h).withBottom (midY) : in.withTop (midY).withBottom (midY + h), col);
                    tag (lane == Pitch ? (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v)) : juce::String (v > 0 ? "R" : "L"), n > 0 ? midY + 2.0f : midY - 15.0f);
                }
                break;
            }
            case Filter: case Chance:
            {
                const auto b = in.withTop (in.getBottom() - juce::jlimit (0.0f, 1.0f, v) * in.getHeight());
                if (v > 0.995f) idle (b); else lit (b, col);
                if (lane == Chance && v < 0.995f) tag (juce::String (juce::roundToInt (v * 100.0f)), in.getY() + 1.0f);
                break;
            }
            case Ratchet:
            {
                const int n = juce::jlimit (1, 4, juce::roundToInt (v));
                const float ch = in.getHeight() / 4.0f;
                for (int k = 0; k < n; ++k)
                {
                    const auto block = juce::Rectangle<float> (in.getX(), in.getBottom() - (float) (k + 1) * ch + 1.0f, in.getWidth(), ch - 2.0f);
                    if (n > 1) lit (block, col); else idle (block);
                }
                break;
            }
            case Drone:
            {
                const int d = juce::roundToInt (v);
                if (d > 0) lit (in, col);
                g.setColour (d > 0 ? pal::text.withAlpha (alpha) : pal::dim.withMultipliedAlpha (alpha * 0.8f)); g.setFont (fnt::bold (8.5f));
                g.drawFittedText (kDroneTags[juce::jlimit (0, dread::kNumDroneTypes - 1, d > 0 ? d - 1 : asSet)], c.toNearestInt().reduced (2, 0), juce::Justification::centred, 1, 0.6f);
                break;
            }
            default: break;
        }
        const bool head = running && i == cur;
        if (head) { g.setColour (pal::text); g.drawRoundedRectangle (c.reduced (0.5f), 5.0f, 1.6f); }
        g.setColour (head ? pal::text : pal::dim.withMultipliedAlpha (i < len ? 1.0f : 0.4f)); g.setFont (fnt::mono (9.5f));
        g.drawText (juce::String (i + 1), c.withY ((float) numbers.getY()).withHeight ((float) numbers.getHeight()), juce::Justification::centred, false);
    }
}

//==============================================================================
// The window: resizable from 60% to 150% (drag the corner), opening at a size that fits the screen
TormentEditor::TormentEditor (TormentProcessor& p) : AudioProcessorEditor (&p), panel (p), proc (p)
{
    constexpr int W = TormentPanel::kW, H = TormentPanel::kH;
    addAndMakeVisible (panel);
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) W / (double) H);
    setResizeLimits (W * 6 / 10, H * 6 / 10, W * 3 / 2, H * 3 / 2);
    int w = proc.editorWidth.load();
    if (w <= 0)
    {
        w = W;
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) // leave room for the DAW's own title bar
            w = juce::jlimit (W * 6 / 10, W, juce::roundToInt ((d->userBounds.getHeight() - 90.0f) * (float) W / (float) H));
    }
    setSize (w, juce::roundToInt ((double) w * H / W));
    ready = true;
}

void TormentEditor::paint (juce::Graphics& g) { g.fillAll (pal::bgDeep); }

void TormentEditor::resized()
{
    panel.setBounds (0, 0, TormentPanel::kW, TormentPanel::kH);
    panel.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) TormentPanel::kW, (float) getHeight() / (float) TormentPanel::kH));
    if (ready) proc.editorWidth.store (getWidth());
}
