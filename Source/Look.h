#pragma once
#include <juce_audio_utils/juce_audio_utils.h>

struct Look : juce::LookAndFeel_V4 {
    Look(); juce::Typeface::Ptr wide, sans, bold;
    juce::Font wideFont(float h) const { return juce::Font(juce::FontOptions(wide).withHeight(h)); }
    juce::Font text(float h, bool b = false) const { return juce::Font(juce::FontOptions(b ? bold : sans).withHeight(h)); }
    void drawButtonBackground(juce::Graphics&, juce::Button&, const juce::Colour&, bool, bool) override;
    void drawButtonText(juce::Graphics&, juce::TextButton&, bool, bool) override;
    void drawRotarySlider(juce::Graphics&, int, int, int, int, float, float, float, juce::Slider&) override;
    void drawComboBox(juce::Graphics&, int, int, bool, int, int, int, int, juce::ComboBox&) override;
    juce::Font getComboBoxFont(juce::ComboBox&) override { return text(15.f); }
    juce::Font getPopupMenuFont() override { return text(16.f); }
    void drawScrollbar(juce::Graphics&, juce::ScrollBar&, int, int, int, int, bool, int, int, bool, bool) override;
    static void well(juce::Graphics&, juce::Rectangle<float>);
    static void lcd(juce::Graphics&, juce::Rectangle<float> outer, float padX, float padY);
    static void dots(juce::RectangleList<float>&, const juce::String&, int col, int row, juce::Point<float> origin, float scale);
};
