#include "PluginProcessor.h"
#include "PluginEditor.h"
#include <cmath>

namespace
{
constexpr float pi = 3.14159265358979323846f;
constexpr float meterFloor = 1.0e-12f;
inline float clamp01(float x) noexcept { return juce::jlimit(0.0f, 1.0f, x); }
inline float smoothPeak(float oldValue, float newValue) noexcept
{
    return newValue > oldValue ? newValue : oldValue * 0.985f;
}
}

KAOMBO2AudioProcessor::KAOMBO2AudioProcessor()
    : AudioProcessor(BusesProperties()
        .withInput("Input", juce::AudioChannelSet::stereo(), true)
        .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      parameters(*this, nullptr, "KAOMBO2_STATE", createParameterLayout())
{
}

juce::AudioProcessorValueTreeState::ParameterLayout KAOMBO2AudioProcessor::createParameterLayout()
{
    using namespace juce;
    std::vector<std::unique_ptr<RangedAudioParameter>> p;
    p.push_back(std::make_unique<AudioParameterFloat>("HPF", "HPF", NormalisableRange<float>(20.0f, 30.0f, 0.1f), 24.0f, "Hz"));
    p.push_back(std::make_unique<AudioParameterFloat>("SUB", "Sub", NormalisableRange<float>(-6.0f, 6.0f, 0.1f), 0.0f, "dB"));
    p.push_back(std::make_unique<AudioParameterFloat>("MUD", "Mud", NormalisableRange<float>(-6.0f, 0.0f, 0.1f), -2.0f, "dB"));
    p.push_back(std::make_unique<AudioParameterFloat>("HARM", "Harmonics", NormalisableRange<float>(0.0f, 100.0f, 0.1f), 25.0f, "%"));
    p.push_back(std::make_unique<AudioParameterFloat>("DRIVE", "Drive", NormalisableRange<float>(1.0f, 8.0f, 0.01f), 1.5f));
    p.push_back(std::make_unique<AudioParameterFloat>("OUTPUT", "Output", NormalisableRange<float>(-12.0f, 6.0f, 0.1f), 0.0f, "dB"));
    return { p.begin(), p.end() };
}

void KAOMBO2AudioProcessor::OnePole::setLowpass(float cutoff, double sr) noexcept
{
    const auto c = juce::jlimit(5.0f, static_cast<float>(sr * 0.45), cutoff);
    a = 1.0f - std::exp(-2.0f * pi * c / static_cast<float>(sr));
}

float KAOMBO2AudioProcessor::OnePole::process(float x) noexcept
{
    z += a * (x - z);
    return z;
}

float KAOMBO2AudioProcessor::toDb(float value) noexcept
{
    return 20.0f * std::log10(std::sqrt(juce::jmax(value, meterFloor)));
}

void KAOMBO2AudioProcessor::prepareToPlay(double sampleRate, int)
{
    currentSampleRate = juce::jmax(8000.0, sampleRate);
    const auto* hpf = parameters.getRawParameterValue("HPF");
    for (auto& s : states)
    {
        s.hpSub1.setLowpass(hpf->load(), currentSampleRate);
        s.hpSub2.setLowpass(hpf->load(), currentSampleRate);
        s.hpSub3.setLowpass(hpf->load(), currentSampleRate);
        s.hpSub4.setLowpass(hpf->load(), currentSampleRate);
        s.lp60.setLowpass(60.0f, currentSampleRate);
        s.lp120.setLowpass(120.0f, currentSampleRate);
        s.lp150.setLowpass(150.0f, currentSampleRate);
        s.lp350.setLowpass(350.0f, currentSampleRate);
        s.lp700.setLowpass(700.0f, currentSampleRate);
        s.lp1500.setLowpass(1500.0f, currentSampleRate);
        s.lp2000.setLowpass(2000.0f, currentSampleRate);
        s.lp5000.setLowpass(5000.0f, currentSampleRate);
    }
    const auto ramp = 0.025;
    subGain.reset(currentSampleRate, ramp);
    mudGain.reset(currentSampleRate, ramp);
    harmonicMix.reset(currentSampleRate, ramp);
    clipDrive.reset(currentSampleRate, ramp);
    outputGain.reset(currentSampleRate, ramp);
    subGain.setCurrentAndTargetValue(1.0f);
    mudGain.setCurrentAndTargetValue(juce::Decibels::decibelsToGain(-2.0f));
    harmonicMix.setCurrentAndTargetValue(0.25f);
    clipDrive.setCurrentAndTargetValue(1.5f);
    outputGain.setCurrentAndTargetValue(1.0f);
    meterSub = meterPunch = meterTone = meterMud = meterPresence = meterAttack = meterPeak = 0.0f;
}

void KAOMBO2AudioProcessor::releaseResources() {}

bool KAOMBO2AudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet();
    const auto out = layouts.getMainOutputChannelSet();
    return (in == juce::AudioChannelSet::mono() || in == juce::AudioChannelSet::stereo())
        && in == out;
}

void KAOMBO2AudioProcessor::processBlock(juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;
    const int channels = juce::jmin(2, getTotalNumInputChannels());
    const int samples = buffer.getNumSamples();

    const auto hpfHz = parameters.getRawParameterValue("HPF")->load();
    if (std::abs(hpfHz - lastHpfHz) > 0.01f)
    {
        for (auto& state : states)
        {
            state.hpSub1.setLowpass(hpfHz, currentSampleRate);
            state.hpSub2.setLowpass(hpfHz, currentSampleRate);
            state.hpSub3.setLowpass(hpfHz, currentSampleRate);
            state.hpSub4.setLowpass(hpfHz, currentSampleRate);
        }
        lastHpfHz = hpfHz;
    }
    if (std::abs(hpfHz - lastHpfHz) > 0.01f)
    {
        for (auto& state : states)
        {
            state.hpSub1.setLowpass(hpfHz, currentSampleRate);
            state.hpSub2.setLowpass(hpfHz, currentSampleRate);
            state.hpSub3.setLowpass(hpfHz, currentSampleRate);
            state.hpSub4.setLowpass(hpfHz, currentSampleRate);
        }
        lastHpfHz = hpfHz;
    }
    const auto subDb = parameters.getRawParameterValue("SUB")->load();
    const auto mudDb = parameters.getRawParameterValue("MUD")->load();
    const auto harm = parameters.getRawParameterValue("HARM")->load() * 0.01f;
    const auto drive = parameters.getRawParameterValue("DRIVE")->load();
    const auto output = juce::Decibels::decibelsToGain(parameters.getRawParameterValue("OUTPUT")->load());

    subGain.setTargetValue(juce::Decibels::decibelsToGain(subDb));
    mudGain.setTargetValue(juce::Decibels::decibelsToGain(mudDb));
    harmonicMix.setTargetValue(harm);
    clipDrive.setTargetValue(drive);
    outputGain.setTargetValue(output);
    subGain.skip(samples);
    mudGain.skip(samples);
    harmonicMix.skip(samples);
    clipDrive.skip(samples);
    outputGain.skip(samples);
    const float blockSubGain = subGain.getCurrentValue();
    const float blockMudGain = mudGain.getCurrentValue();
    const float blockHarmonicMix = harmonicMix.getCurrentValue();
    const float blockDrive = clipDrive.getCurrentValue();
    const float blockOutputGain = outputGain.getCurrentValue();

    for (int ch = 0; ch < getTotalNumOutputChannels(); ++ch)
        if (ch >= channels) buffer.clear(ch, 0, samples);

    float blockSub = 0.0f, blockPunch = 0.0f, blockTone = 0.0f;
    float blockMud = 0.0f, blockPresence = 0.0f, blockAttack = 0.0f, blockPeak = 0.0f;
    const float envCoeff = 1.0f - std::exp(-1.0f / (static_cast<float>(currentSampleRate) * 0.075f));

    for (int ch = 0; ch < channels; ++ch)
    {
        auto* data = buffer.getWritePointer(ch);
        auto& s = states[static_cast<size_t>(ch)];
        for (int n = 0; n < samples; ++n)
        {
            const float x = data[n];
            const float low60 = s.lp60.process(x);
            const float low120 = s.lp120.process(x);
            const float low150 = s.lp150.process(x);
            const float low350 = s.lp350.process(x);
            const float low700 = s.lp700.process(x);
            const float low1500 = s.lp1500.process(x);
            const float low2000 = s.lp2000.process(x);
            const float low5000 = s.lp5000.process(x);
            float subBand = low60 - s.hpSub1.process(low60);
            subBand -= s.hpSub2.process(subBand);
            subBand -= s.hpSub3.process(subBand);
            subBand -= s.hpSub4.process(subBand);
            const float punchBand = low120 - low60;
            const float mudBand = low350 - low150;
            const float presenceBand = low1500 - low700;
            const float attackBand = low5000 - low2000;
            const float toneBand = low1500 - low120;

            const float sg = blockSubGain;
            const float mg = blockMudGain;
            const float hm = blockHarmonicMix;
            const float d = blockDrive;

            // Fundamental/sub control: only the low band is gain-adjusted.
            float y = x + subBand * (sg - 1.0f);
            // Broad low-mid cleanup, kept separate from the sub fundamental.
            y += mudBand * (mg - 1.0f);

            // Parallel asymmetric saturation of the filtered harmonic band.
            const float harmonicInput = (presenceBand * 0.65f) + (punchBand * 0.20f);
            const float saturated = std::tanh((harmonicInput + 0.08f * harmonicInput * harmonicInput) * d);
            y += (saturated - harmonicInput) * hm;

            // Gentle final soft clip; drive is bounded and output gain is smoothed by host automation.
            const float clipped = std::tanh(y * d) / std::tanh(d);
            y = clipped * blockOutputGain;
            data[n] = y;

            const float absY = std::abs(y);
            blockPeak = juce::jmax(blockPeak, absY);
            const auto sq = [](float v) { return v * v; };
            s.envelopeSub += envCoeff * (sq(subBand) - s.envelopeSub);
            s.envelopePunch += envCoeff * (sq(punchBand) - s.envelopePunch);
            s.envelopeTone += envCoeff * (sq(toneBand) - s.envelopeTone);
            s.envelopeMud += envCoeff * (sq(mudBand) - s.envelopeMud);
            s.envelopePresence += envCoeff * (sq(presenceBand) - s.envelopePresence);
            s.envelopeAttack += envCoeff * (sq(attackBand) - s.envelopeAttack);
        }
        blockSub += s.envelopeSub;
        blockPunch += s.envelopePunch;
        blockTone += s.envelopeTone;
        blockMud += s.envelopeMud;
        blockPresence += s.envelopePresence;
        blockAttack += s.envelopeAttack;
    }

    const float inv = 1.0f / static_cast<float>(juce::jmax(1, channels));
    meterSub = smoothPeak(meterSub, blockSub * inv);
    meterPunch = smoothPeak(meterPunch, blockPunch * inv);
    meterTone = smoothPeak(meterTone, blockTone * inv);
    meterMud = smoothPeak(meterMud, blockMud * inv);
    meterPresence = smoothPeak(meterPresence, blockPresence * inv);
    meterAttack = smoothPeak(meterAttack, blockAttack * inv);
    meterPeak = smoothPeak(meterPeak, blockPeak);

    publishedSub.store(toDb(meterSub), std::memory_order_relaxed);
    publishedPunch.store(toDb(meterPunch), std::memory_order_relaxed);
    publishedTone.store(toDb(meterTone), std::memory_order_relaxed);
    publishedMud.store(toDb(meterMud), std::memory_order_relaxed);
    publishedPresence.store(toDb(meterPresence), std::memory_order_relaxed);
    publishedAttack.store(toDb(meterAttack), std::memory_order_relaxed);
    publishedPeak.store(juce::Decibels::gainToDecibels(juce::jmax(meterPeak, meterFloor)), std::memory_order_relaxed);

}

KAOMBO2AudioProcessor::MeterSnapshot KAOMBO2AudioProcessor::getMeterSnapshot() const noexcept
{
    MeterSnapshot m;
    m.subDb = publishedSub.load(std::memory_order_relaxed);
    m.punchDb = publishedPunch.load(std::memory_order_relaxed);
    m.toneDb = publishedTone.load(std::memory_order_relaxed);
    m.mudDb = publishedMud.load(std::memory_order_relaxed);
    m.presenceDb = publishedPresence.load(std::memory_order_relaxed);
    m.attackDb = publishedAttack.load(std::memory_order_relaxed);
    m.peakDb = publishedPeak.load(std::memory_order_relaxed);
    return m;
}

void KAOMBO2AudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = parameters.copyState();
    std::unique_ptr<juce::XmlElement> xml(state.createXml());
    copyXmlToBinary(*xml, destData);
}

void KAOMBO2AudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName(parameters.state.getType()))
        parameters.replaceState(juce::ValueTree::fromXml(*xml));
}

juce::AudioProcessorEditor* KAOMBO2AudioProcessor::createEditor()
{
    return new KAOMBO2AudioProcessorEditor(*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new KAOMBO2AudioProcessor();
}
