#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "PluginProcessor.h"
#include "CDUpdate.h"

class TormentLookAndFeel : public juce::LookAndFeel_V4
{
public:
    TormentLookAndFeel();
    // sliders: the ring is drawn in rotarySliderFillColourId. The property "side" puts the value to the right of the
    // dial instead of under it.
    void drawRotarySlider (juce::Graphics&, int x, int y, int w, int h, float pos, float startAngle, float endAngle, juce::Slider&) override;
    juce::Slider::SliderLayout getSliderLayout (juce::Slider&) override;
    juce::Label* createSliderTextBox (juce::Slider&) override;
    void drawComboBox (juce::Graphics&, int w, int h, bool down, int bx, int by, int bw, int bh, juce::ComboBox&) override;
    void positionComboBoxText (juce::ComboBox&, juce::Label&) override;
    juce::Font getComboBoxFont (juce::ComboBox&) override;
    juce::Font getPopupMenuFont() override;
    juce::Font getTextButtonFont (juce::TextButton&, int h) override;
    juce::Font getLabelFont (juce::Label& l) override { return l.getFont(); }
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool hi, bool down) override;
};

// A small pill switch. "ON" reads ON / OFF; any other label just lights up.
class PowerButton : public juce::ToggleButton
{
public:
    explicit PowerButton (const juce::String& label = "ON") : juce::ToggleButton (label) {}
    void paintButton (juce::Graphics&, bool highlighted, bool down) override;
};

// "STEPS 16": a value you drag, in the sequencer's title row. Double-click resets it.
class StatSlider : public juce::Slider
{
public:
    explicit StatSlider (const juce::String& n);
    void paint (juce::Graphics&) override;
    int idealWidth() const;
private:
    juce::String label;
};

// One sound source: its name (click to edit it), its fader and how much of it is in the mix
class SoundStrip : public juce::Component
{
public:
    SoundStrip (const juce::String& title, juce::Colour);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override { if (onSelect) onSelect(); }
    std::function<void()> onSelect;
    juce::Slider fader { juce::Slider::LinearVertical, juce::Slider::NoTextBox };
    juce::String title; juce::Colour colour;
    bool selected = false;
private:
    struct FaderLook : public juce::LookAndFeel_V4
    {
        void drawLinearSlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider::SliderStyle, juce::Slider&) override;
        int getSliderThumbRadius (juce::Slider&) override { return 9; }
    } look;
};

// The Castle Danger crest with one arc per source around it, each filling up with its fader. Click an arc to edit that source.
class BlendRing : public juce::Component, public juce::SettableTooltipClient
{
public:
    BlendRing();
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void setLevel (float);   // output level: the crest glows with the sound
    struct Arc { juce::Colour colour; float amount = 0; };
    std::vector<Arc> arcs; int selected = 0;
    std::function<void (int)> onSelect;
private:
    int arcAt (juce::Point<float>) const;
    juce::Image crest; float glow = 0, shownGlow = -1;
};

// The STEP SEQUENCER's lane editor: a row of lane tabs (GATE, PAN, FILTER, PITCH, DRONE, CHANCE, RATCHET, REVERSE)
// over 16 steps of the selected lane. Click or drag across the steps to paint values; double-click (or right-click)
// a step to reset it; CLEAR resets the whole lane. DRONE: click a step to pick its drone type from a menu, drag from
// a step to copy its drone across.
class StepLaneEditor : public juce::Component, public juce::TooltipClient
{
public:
    enum Lane { Gate, Pan, Filter, Pitch, Drone, Chance, Ratchet, Reverse, NumLanes };
    explicit StepLaneEditor (juce::AudioProcessorValueTreeState&);
    void paint (juce::Graphics&) override;
    void resized() override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override;
    juce::String getTooltip() override;
    // called by the editor's timer: repaints only when the playhead or a value changed
    void update (int currentStep, int numSteps, bool running);
    void setLane (int l) { lane = juce::jlimit (0, (int) NumLanes - 1, l); repaint(); }
    int getLane() const { return lane; }

private:
    juce::RangedAudioParameter* param (int ln, int step) const { return params[(size_t) ln][(size_t) step]; }
    float plain (int ln, int step) const;
    void setPlain (int ln, int step, float v);
    bool laneUsed (int ln) const;
    int stepAtX (float x) const;
    float valueForY (float y) const;   // 0 (bottom) .. 1 (top) inside the grid
    void paintAt (juce::Point<float>, bool first);
    void resetStep (int step);
    void showDroneMenu (int step);
    juce::Rectangle<float> cellBounds (int step) const;
    juce::String valueText (int ln, int step) const;

    juce::AudioProcessorValueTreeState& state;
    std::array<std::array<juce::RangedAudioParameter*, 16>, NumLanes> params {};
    int lane = Gate, cur = -1, len = 16, hover = -1, downStep = -1;
    bool running = false, dragging = false, movedOff = false;
    float dragValue = 0.0f;   // toggle lanes and DRONE: the value a drag paints
    juce::int64 lastHash = 0;
    juce::Rectangle<int> clearArea, readout, grid, labelCol, numbers;
    std::array<juce::Rectangle<int>, NumLanes> tabs;
    juce::Point<float> lastMouse;
};

// The preset menu. Picking the preset that's already showing loads it again (a plain ComboBox ignores that), so you can
// always get back to a preset's own settings after tweaking.
class PresetMenu : public juce::ComboBox
{
public:
    std::function<void (int)> onPick;
    std::function<void()> onOpen;   // just before the list drops down: picks up preset files added by hand
    void showPopup() override;
};

// In-window modal dialog (message, confirm, or text entry), drawn over the editor
class PresetDialog : public juce::Component
{
public:
    PresetDialog (const juce::String& title, const juce::String& message, bool withTextField,
                  const juce::String& initialText, juce::StringArray buttons,
                  std::function<void (int buttonIndex, const juce::String& text)> onClose);
    void paint (juce::Graphics&) override;
    void resized() override;
    bool keyPressed (const juce::KeyPress&) override;
    void parentHierarchyChanged() override;
    void mouseDown (const juce::MouseEvent&) override {} // swallow clicks behind the panel
    void setFieldText (const juce::String& t) { field.setText (t, false); }
private:
    void finish (int index);
    juce::String title, message;
    juce::TextEditor field;
    bool hasField;
    juce::OwnedArray<juce::TextButton> buttons;
    std::function<void (int, const juce::String&)> onClose;
    juce::Rectangle<int> panel;
};

// Everything in the window, laid out at 1240 x 1046; TormentEditor scales it to the window's size
class TormentPanel : public juce::Component, private juce::Timer
{
public:
    static constexpr int kW = 1240, kH = 1046;
    explicit TormentPanel (TormentProcessor&);
    ~TormentPanel() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void resized() override;
    void selectSound (int index);
    void tick() { timerCallback(); }   // headless snapshot tests

private:
    using Attach = juce::AudioProcessorValueTreeState;
    struct Knob
    {
        juce::Slider slider { juce::Slider::RotaryHorizontalVerticalDrag, juce::Slider::TextBoxBelow };
        juce::Label label;
        std::unique_ptr<Attach::SliderAttachment> att;
    };
    struct Menu { juce::ComboBox box; std::unique_ptr<Attach::ComboBoxAttachment> att; };
    struct Card { juce::String title; std::vector<Knob*> knobs; int span = 1; juce::Component* right = nullptr; juce::Component* extra = nullptr; juce::Rectangle<int> bounds; };
    struct Sound
    {
        juce::String title, blurb; juce::Colour colour;
        std::unique_ptr<SoundStrip> strip; std::unique_ptr<Attach::SliderAttachment> att;
        std::vector<Knob*> knobs; bool hasMenu = false;
    };

    Knob* makeKnob (const juce::String& id, const juce::String& text, juce::Colour);
    void makeMenu (Menu&, const juce::String& id, const juce::StringArray& items, const juce::String& tip, bool flat);
    void addSound (const juce::String& title, const juce::String& levelId, juce::Colour, const juce::String& blurb, std::vector<Knob*>);
    void placeKnob (Knob&, juce::Rectangle<int> cell, int dial);
    void selectLoudest();
    void stepDroneType (int delta);
    void timerCallback() override;
    static juce::String knobTip (const juce::String& id);

    TormentProcessor& proc;
    TormentLookAndFeel lnf;
    std::vector<std::unique_ptr<Knob>> knobs;
    std::vector<Sound> sounds; int selected = 0;
    std::vector<Card> cards;
    BlendRing ring;
    Knob* tormentKnob = nullptr; Knob* crushKnob = nullptr; Knob* outKnob = nullptr;

    PresetMenu presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" }, openButton { "OPEN" }, deleteButton { "DELETE" };
    juce::TextButton hellButton { "RAISE HELL" };
    juce::String hellText; float hellFade = 0.0f;   // "Hell raised: Cavernous", over the sources for a few seconds
    std::unique_ptr<PresetDialog> dialog;
    void rebuildPresetMenu();
    void loadPreset (int program);
    void stepPreset (int delta);
    void promptSave();
    void confirmDelete();
    void openPresetFolder();
    void showDialog (const juce::String& title, const juce::String& message, bool withTextField, const juce::String& initialText,
                     juce::StringArray buttons, std::function<void (int, const juce::String&)> onResult);
    void showMessage (const juce::String& title, const juce::String& text);

    Menu droneMenu, distMenu, delayMenu, stingMenu, rateMenu;
    juce::TextButton dronePrev { "<" }, droneNext { ">" };   // step through the drone types
    PowerButton seqButton, zoneButton { "ZONE C6+" };
    std::unique_ptr<Attach::ButtonAttachment> seqAtt, zoneAtt;
    StatSlider depth { "DEPTH" }, steps { "STEPS" }, swing { "SWING" };
    std::vector<std::unique_ptr<Attach::SliderAttachment>> statAtts;
    StepLaneEditor laneEditor { proc.apvts };
    juce::MidiKeyboardComponent keyboard;

    // "UPDATE" tag in the header, shown when the site lists a newer version
    cdupdate::Badge updateBadge { "torment", JucePlugin_VersionString, "https://castledangermusic.com/project/torment/#download" };
    juce::TooltipWindow tooltipWindow { this, 500 };   // hover any control for a one-line explanation

    juce::Rectangle<int> ringArea, soundsArea, editArea, fxArea, seqArea, outArea, presetArea, meterArea;
    float meterL = 0.0f, meterR = 0.0f; bool zoneShown = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TormentPanel)
};

class TormentEditor : public juce::AudioProcessorEditor
{
public:
    explicit TormentEditor (TormentProcessor&);
    void paint (juce::Graphics&) override;
    void resized() override;
    TormentPanel panel;
private:
    TormentProcessor& proc;
    bool ready = false;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TormentEditor)
};
