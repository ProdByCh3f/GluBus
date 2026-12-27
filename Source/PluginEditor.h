#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include "PluginProcessor.h"

struct GluBusLook : juce::LookAndFeel_V4
{
    bool retro = false;
    juce::Colour ink() const    { return juce::Colour (retro ? 0xfff1e2bd : 0xffe6ebef); }
    juce::Colour accent() const { return juce::Colour (retro ? 0xffe08a2e : 0xff5cc8b4); }
    juce::Colour well() const   { return juce::Colour (retro ? 0xff1c130d : 0xff171c22); }
    void apply();
    juce::Font font (float size, int style = juce::Font::plain) const;
    void drawRotarySlider (juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawToggleButton (juce::Graphics&, juce::ToggleButton&, bool, bool) override;
    void drawButtonBackground (juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawComboBox (juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getTextButtonFont (juce::TextButton&, int) override { return font (14.0f); }
    juce::Font getComboBoxFont (juce::ComboBox&) override          { return font (14.0f); }
    juce::Font getPopupMenuFont() override                         { return font (15.0f); }
    juce::Font getLabelFont (juce::Label&) override                { return font (14.0f); }
    juce::Font getSliderPopupFont (juce::Slider&) override         { return font (17.0f, juce::Font::bold); }
};

struct Dial : juce::Slider
{
    float shown = -1; // drawn position, eases towards the real value
};

struct GrMeter : juce::Component
{
    bool retro = false, showGr = true;
    float position = 0, velocity = 0; // needle, 0 = left end, 1 = right end
    float lamp = 0; // glows with the amount of compression
    void advance (float vuLinear, float grDb, float seconds);
    void paint (juce::Graphics&) override;
};

class GluBusEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit GluBusEditor (GluBusProcessor&);
    ~GluBusEditor() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colours::black); }
    void resized() override;

private:
    void timerCallback() override;
    void refresh();
    void setScale (int percent);
    void fillPresets();
    void chooseFile (bool save);

    static constexpr int W = 860, H = 500, numKnobs = 9;
    struct Knob
    {
        Dial slider;
        juce::Label name;
        std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment> link;
    };
    struct Face : juce::Component
    {
        bool retro = false;
        void paint (juce::Graphics&) override;
    };

    GluBusProcessor& proc;
    GluBusLook look;
    juce::Component panel; // fixed layout, scaled as a whole
    Face face;
    GrMeter meter;
    Knob knobs[numKnobs];
    juce::ToggleButton autoRelease { "Auto release" }, autoMakeup { "Auto makeup" };
    std::unique_ptr<juce::AudioProcessorValueTreeState::ButtonAttachment> releaseLink, makeupLink;
    juce::TextButton modes[3], themes[2], meterModes[2], saveButton { "Save" }, loadButton { "Load" };
    juce::ComboBox presets, scales, oversampling;
    juce::Label osName;
    std::unique_ptr<juce::AudioProcessorValueTreeState::ComboBoxAttachment> osLink;
    std::unique_ptr<juce::FileChooser> chooser;
    juce::Array<juce::File> userFiles;
    unsigned lastBlocks = 0;
    double lastTick = 0, lastBlockTime = 0;
    float grHeld = 0;
};
