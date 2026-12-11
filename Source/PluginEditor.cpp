#include "PluginEditor.h"

namespace
{
const juce::Colour bg (0xff18191c), panel (0xff22252b), muted (0xff9299a5);
const juce::Colour green (0xff00e676), amber (0xffffb300), red (0xffff5252), blue (0xff2b5b84);

struct Zone { const char* hz; const char* name; float db; };
}

KAOMBO2AudioProcessorEditor::KAOMBO2AudioProcessorEditor(KAOMBO2AudioProcessor& p)
    : AudioProcessorEditor(&p), audioProcessor(p)
{
    setSize(820, 590);
    setResizable(true, true);
    setResizeLimits(680, 500, 1200, 850);

    title.setText("808 TONAL TARGET", juce::dontSendNotification);
    title.setFont(juce::Font(juce::FontOptions(23.0f, juce::Font::bold)));
    title.setColour(juce::Label::textColourId, juce::Colour(0xfff4f5f7));
    addAndMakeVisible(title);

    subtitle.setText("KAOMBO2  /  X-SKWAD MUZIK", juce::dontSendNotification);
    subtitle.setFont(juce::Font(juce::FontOptions(10.5f)));
    subtitle.setColour(juce::Label::textColourId, muted);
    addAndMakeVisible(subtitle);

    configureSlider(hpf, "HPF", "Hz");
    configureSlider(sub, "SUB GEN", "dB");
    configureSlider(mud, "MUD CUT", "dB");
    configureSlider(harmonics, "HARMONICS", "%");
    configureSlider(drive, "DRIVE", "x");
    configureSlider(output, "OUTPUT", "dB");

    const char* ids[] = { "HPF", "SUB", "MUD", "HARM", "DRIVE", "OUTPUT" };
    juce::Slider* sliders[] = { &hpf, &sub, &mud, &harmonics, &drive, &output };
    for (size_t i = 0; i < attachments.size(); ++i)
        attachments[i] = std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment>(audioProcessor.parameters, ids[i], *sliders[i]);

    peakLabel.setColour(juce::Label::textColourId, juce::Colour(0xffdce2e9));
    peakLabel.setFont(juce::Font(juce::FontOptions(11.5f, juce::Font::bold)));
    peakLabel.setJustificationType(juce::Justification::centredRight);
    addAndMakeVisible(peakLabel);
    startTimerHz(24);
}

void KAOMBO2AudioProcessorEditor::configureSlider(juce::Slider& s, const juce::String& name, const juce::String& suffix)
{
    addAndMakeVisible(s);
    s.setSliderStyle(juce::Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle(juce::Slider::TextBoxBelow, false, 72, 19);
    s.setTextValueSuffix(" " + suffix);
    s.setColour(juce::Slider::rotarySliderFillColourId, green);
    s.setColour(juce::Slider::rotarySliderOutlineColourId, juce::Colour(0xff414750));
    s.setColour(juce::Slider::thumbColourId, juce::Colour(0xfff4f6f8));
    s.setColour(juce::Slider::textBoxTextColourId, juce::Colour(0xffe9edf3));
    s.setColour(juce::Slider::textBoxBackgroundColourId, panel);
    s.setColour(juce::Slider::textBoxOutlineColourId, juce::Colour(0xff343941));
    s.setName(name);
}

void KAOMBO2AudioProcessorEditor::drawMeter(juce::Graphics& g, juce::Rectangle<float> r,
                                             const juce::String& name, float db, float greenLow, float greenHigh)
{
    g.setColour(panel);
    g.fillRoundedRectangle(r, 7.0f);
    const bool good = db >= greenLow && db <= greenHigh;
    const auto c = good ? green : (db > greenHigh ? red : amber);
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText(name, r.removeFromTop(19.0f), juce::Justification::centred);
    auto track = r.reduced(9.0f, 5.0f);
    track.setY(track.getY() + 7.0f);
    track.setHeight(7.0f);
    g.setColour(juce::Colour(0xff111316));
    g.fillRoundedRectangle(track, 3.0f);
    const float n = juce::jlimit(0.0f, 1.0f, (db + 48.0f) / 48.0f);
    g.setColour(c);
    g.fillRoundedRectangle(track.withWidth(track.getWidth() * n), 3.0f);
    g.setColour(juce::Colour(0xffe4e7eb));
    g.setFont(juce::Font(juce::FontOptions(10.0f)));
    g.drawText(juce::String(db, 1) + " dB", r.withY(r.getBottom() - 17.0f).withHeight(15.0f), juce::Justification::centred);
}

void KAOMBO2AudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(bg);
    auto bounds = getLocalBounds().toFloat().reduced(10.0f);
    g.setColour(juce::Colour(0xff30343b));
    g.drawRoundedRectangle(bounds, 11.0f, 1.0f);

    // Header
    g.setColour(panel);
    g.fillRoundedRectangle(18.0f, 82.0f, getWidth() - 36.0f, 37.0f, 7.0f);
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(10.0f)));
    g.drawText("KEY:  SELECT IN HOST / NOTE TRACKING NOT YET ENABLED", 30, 93, getWidth() - 60, 16, juce::Justification::left);
    g.drawText("REF:  NEUTRAL", getWidth() - 160, 93, 130, 16, juce::Justification::right);

    // Spectrum panel and seven analysis zones.
    auto graph = juce::Rectangle<float>(20.0f, 130.0f, (float)getWidth() - 40.0f, 224.0f);
    g.setColour(panel);
    g.fillRoundedRectangle(graph, 9.0f);
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("LIVE TONAL ZONES  /  BAND ENERGY ESTIMATE", 32, 139, 360, 17, juce::Justification::left);

    const float values[] = { meters.subDb, meters.punchDb - 2.0f, meters.punchDb, meters.mudDb, meters.mudDb - 3.0f, meters.presenceDb, meters.attackDb };
    const char* hz[] = { "30–50", "50–85", "90–150", "200–350", "350–500", "700–1.5k", "2–4k" };
    const char* names[] = { "SUB", "FUND.", "PUNCH", "MUD", "BOX", "PRESENCE", "BITE" };
    const float low[] = { -12, -15, -14, -30, -34, -28, -30 };
    const float high[] = { -9, -10, -8, -20, -24, -16, -18 };
    const float gap = 7.0f;
    const float left = 29.0f;
    const float zoneW = (getWidth() - 58.0f - gap * 6.0f) / 7.0f;
    const float zoneY = 164.0f;
    const float zoneH = 177.0f;

    juce::Path curve;
    for (int i = 0; i < 7; ++i)
    {
        const float x = left + i * (zoneW + gap);
        juce::Rectangle<float> z(x, zoneY, zoneW, zoneH);
        g.setColour(juce::Colour(0xff292d34));
        g.fillRoundedRectangle(z, 5.0f);
        const bool ok = values[i] >= low[i] && values[i] <= high[i];
        const auto c = ok ? green : (values[i] > high[i] ? red : amber);
        g.setColour(muted);
        g.setFont(juce::Font(juce::FontOptions(9.0f, juce::Font::bold)));
        g.drawText(hz[i] + juce::String(" Hz"), x, zoneY + 7.0f, zoneW, 14.0f, juce::Justification::centred);
        g.setColour(c);
        g.fillRoundedRectangle(x + 8.0f, zoneY + 28.0f, zoneW - 16.0f, 4.0f, 2.0f);
        g.setColour(juce::Colour(0xfff1f3f5));
        g.setFont(juce::Font(juce::FontOptions(10.5f, juce::Font::bold)));
        g.drawText(names[i], x + 2.0f, zoneY + 39.0f, zoneW - 4.0f, 16.0f, juce::Justification::centred);

        const float norm = juce::jlimit(0.0f, 1.0f, (values[i] + 48.0f) / 48.0f);
        const float barH = 65.0f * norm;
        g.setColour(juce::Colour(0xff17191e));
        g.fillRoundedRectangle(x + zoneW * 0.34f, zoneY + 112.0f, zoneW * 0.32f, 65.0f, 3.0f);
        g.setColour(c.withAlpha(0.85f));
        g.fillRoundedRectangle(x + zoneW * 0.34f, zoneY + 177.0f - barH, zoneW * 0.32f, barH, 3.0f);
        const juce::Point<float> pt(x + zoneW * 0.5f, zoneY + 109.0f - norm * 56.0f);
        if (i == 0) curve.startNewSubPath(pt); else curve.lineTo(pt);
        g.setColour(juce::Colour(0xffdce3eb));
        g.setFont(juce::Font(juce::FontOptions(9.0f)));
        g.drawText(juce::String(values[i], 1), x, zoneY + 91.0f, zoneW, 14.0f, juce::Justification::centred);
    }
    g.setColour(blue.withAlpha(0.9f));
    g.strokePath(curve, juce::PathStrokeType(1.4f));
    g.setColour(juce::Colour(0xffdfe5ec));
    g.setFont(juce::Font(juce::FontOptions(9.0f)));
    g.drawText("Indicadores provisórios: bandas derivadas dos medidores DSP actuais; não são ainda análise FFT calibrada.", 30, 326, getWidth() - 60, 16, juce::Justification::left);

    // Processing modules
    const float moduleY = 366.0f;
    const float moduleH = (float)getHeight() - moduleY - 74.0f;
    const float moduleGap = 10.0f;
    const float moduleW = (getWidth() - 40.0f - moduleGap * 2.0f) / 3.0f;
    const char* moduleNames[] = { "SUB & FUNDAMENTAL", "CLEAN & PUNCH", "HARMONIC BITE" };
    for (int i = 0; i < 3; ++i)
    {
        const float x = 20.0f + i * (moduleW + moduleGap);
        g.setColour(panel);
        g.fillRoundedRectangle(x, moduleY, moduleW, moduleH, 8.0f);
        g.setColour(juce::Colour(0xffe4e8ed));
        g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
        g.drawText(moduleNames[i], x + 10.0f, moduleY + 9.0f, moduleW - 20.0f, 17.0f, juce::Justification::centred);
    }

    // Input / gain-reduction / output strip
    const float stripY = (float)getHeight() - 57.0f;
    g.setColour(panel);
    g.fillRoundedRectangle(20.0f, stripY, getWidth() - 40.0f, 37.0f, 7.0f);
    g.setColour(muted);
    g.setFont(juce::Font(juce::FontOptions(10.0f, juce::Font::bold)));
    g.drawText("IN  —  LIVE", 32, (int)stripY + 11, 120, 15, juce::Justification::left);
    g.drawText("GR  —  DSP METER PENDING", getWidth() / 2 - 90, (int)stripY + 11, 180, 15, juce::Justification::centred);
    g.drawText("OUT  " + juce::String(meters.peakDb, 1) + " dBFS", getWidth() - 160, (int)stripY + 11, 128, 15, juce::Justification::right);
}

void KAOMBO2AudioProcessorEditor::resized()
{
    const int w = getWidth();
    title.setBounds(28, 20, 330, 34);
    subtitle.setBounds(30, 52, 300, 17);
    peakLabel.setBounds(w - 190, 28, 160, 22);

    const int moduleGap = 10;
    const int moduleW = (w - 40 - moduleGap * 2) / 3;
    const int moduleY = 366;
    const int moduleH = getHeight() - moduleY - 74;
    juce::Slider* sliders[] = { &sub, &hpf, &mud, &harmonics, &drive, &output };
    for (int i = 0; i < 6; ++i)
    {
        const int module = (i == 0 || i == 1) ? 0 : (i == 2 ? 1 : 2);
        const int within = (i == 0 || i == 2 || i == 3) ? 0 : 1;
        const int x = 20 + module * (moduleW + moduleGap) + 12 + within * ((moduleW - 32) / 2);
        sliders[i]->setBounds(x, moduleY + 30, (moduleW - 34) / 2, juce::jmax(100, moduleH - 38));
    }
}

void KAOMBO2AudioProcessorEditor::timerCallback()
{
    meters = audioProcessor.getMeterSnapshot();
    peakLabel.setText("PEAK  " + juce::String(meters.peakDb, 1) + " dBFS", juce::dontSendNotification);
    repaint();
}
