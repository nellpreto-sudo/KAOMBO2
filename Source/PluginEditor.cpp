#include "PluginEditor.h"

KAOMBO2AudioProcessorEditor::KAOMBO2AudioProcessorEditor(KAOMBO2AudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(620, 430);
    title.setText("KAOMBO2", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(30.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xfff2f4f8));
    addAndMakeVisible(title);

    subtitle.setText("808 PROCESSOR  /  X-SKWAD MUZIK", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(11.0f)));
    subtitle.setColour(juce::Label::textColourId, juce::Colour(0xff8e9aaa));
    addAndMakeVisible(subtitle);

    configureSlider(hpf, "HPF", "Hz");
    configureSlider(sub, "SUB", "dB");
    configureSlider(mud, "MUD", "dB");
    configureSlider(harmonics, "HARMONICS", "%");
    configureSlider(drive, "DRIVE", "x");
    configureSlider(output, "OUTPUT", "dB");

    const char* ids[] = { "HPF", "SUB", "MUD", "HARM", "DRIVE", "OUTPUT" };
    juce::Slider* sliders[] = { &hpf, &sub, &mud, &harmonics, &drive, &output };
    for (size_t i = 0; i < attachments.size(); ++i)
        attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.parameters, ids[i], *sliders[i]);

    peakLabel.setColour(juce::Label::textColourId, juce::Colour(0xffc7d0dc));
    peakLabel.setFont(juce::Font(juce::FontOptions(12.0f)));
    addAndMakeVisible(peakLabel);
    startTimerHz(20);
}

void KAOMBO2AudioProcessorEditor::configureSlider(juce::Slider& s, const juce::String& name, const juce::String& suffix)
{
    addAndMakeVisible(s);
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 70, 20);
    s.setTextValueSuffix(" " + suffix);
    s.setColour(juce::Slider::rotarySliderFillColourId, juce::Colour(0xffe0a52b));
    s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff354252));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xffffc857));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe9edf3));
    s.setColour(juce::Slider::textBoxBackgroundColourId, juce::Colour(0xff171e28));
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff354252));
    s.setName(name);
}

void KAOMBO2AudioProcessorEditor::drawMeter(juce::Graphics& g, juce::Rectangle<float> r,
                                             const juce::String& name, float db, float greenLow, float greenHigh)
{
    g.setColour(juce::Colour(0xff202a37));
    g.fillRoundedRectangle(r, 8.0f);
    auto bar = r.reduced(8.0f, 28.0f);
    const float norm = juce::jlimit(0.0f, 1.0f, (db + 48.0f) / 48.0f);
    g.setColour(juce::Colour(0xff111720));
    g.fillRoundedRectangle(bar, 4.0f);
    auto fill = bar.withWidth(bar.getWidth() * norm);
    const bool inGreen = db >= greenLow && db <= greenHigh;
    g.setColour(inGreen ? juce::Colour(0xff45c486) : (db > greenHigh ? juce::Colour(0xffe45c54) : juce::Colour(0xffd9a441)));
    g.fillRoundedRectangle(fill, 4.0f);
    g.setColour(juce::Colour(0xfff0f3f7));
    g.setFont(juce::Font(juce::FontOptions(12.0f, juce::Font::bold)));
    g.drawText(name, r.removeFromTop(22.0f), juce::Justification::centred);
    g.setColour(juce::Colour(0xffaab6c5));
    g.setFont(juce::Font(juce::FontOptions(10.0f)));
    g.drawText(juce::String(db, 1) + " dB RMS", r.withY(r.getBottom() - 19.0f).withHeight(16.0f), juce::Justification::centred);
}

void KAOMBO2AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0d1219));
    g.setColour(juce::Colour(0xffe0a52b));
    g.fillRoundedRectangle(18.0f, 18.0f, 4.0f, 46.0f, 2.0f);
    g.setColour(juce::Colour(0xff263241));
    g.drawRoundedRectangle(getLocalBounds().toFloat().reduced(8.0f), 12.0f, 1.0f);

    g.setColour(juce::Colour(0xff8e9aaa));
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("SIGNAL MONITOR", 22, 115, 180, 16, juce::Justification::left);
    const auto meterY = 138.0f;
    const auto meterW = 180.0f;
    drawMeter(g, { 22.0f, meterY, meterW, 72.0f }, "SUB  /  30–60 Hz", meters.subDb, -12.0f, -9.0f);
    drawMeter(g, { 220.0f, meterY, meterW, 72.0f }, "PUNCH  /  60–120 Hz", meters.punchDb, -14.0f, -11.0f);
    drawMeter(g, { 418.0f, meterY, 180.0f, 72.0f }, "TONE  /  120–800 Hz", meters.toneDb, -22.0f, -16.0f);

    g.setColour(juce::Colour(0xff8e9aaa));
    g.drawText("SPECTRUM ZONES", 22, 224, 180, 16, juce::Justification::left);
    const juce::String zones = "MUD " + juce::String(meters.mudDb, 1) + " dB     "
        + "PRESENCE " + juce::String(meters.presenceDb, 1) + " dB     "
        + "ATTACK " + juce::String(meters.attackDb, 1) + " dB";
    g.setColour(juce::Colour(0xffd3dbe5));
    g.setFont(juce::Font(juce::FontOptions(12.0f)));
    g.drawText(zones, 22, 246, 570, 22, juce::Justification::left);
}

void KAOMBO2AudioProcessorEditor::resized()
{
    title.setBounds(28, 22, 240, 38);
    subtitle.setBounds(30, 58, 260, 18);
    peakLabel.setBounds(430, 35, 160, 24);
    const int y = 285, w = 88, gap = 12, start = 35;
    juce::Slider* sliders[] = { &hpf, &sub, &mud, &harmonics, &drive, &output };
    for (int i = 0; i < 6; ++i)
        sliders[i]->setBounds(start + i * (w + gap), y, w, 125);
}

void KAOMBO2AudioProcessorEditor::timerCallback()
{
    meters = audioProcessor.getMeterSnapshot();
    peakLabel.setText("PEAK  " + juce::String(meters.peakDb, 1) + " dBFS", juce::dontSendNotification);
    repaint(15, 105, getWidth() - 30, 170);
}

