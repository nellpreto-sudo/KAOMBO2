#pragma once

#include <JuceHeader.h>
#include <array>
#include <atomic>

class KAOMBO2AudioProcessor final : public juce::AudioProcessor
{
public:
    KAOMBO2AudioProcessor();
    ~KAOMBO2AudioProcessor() override = default;

    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    juce::AudioProcessorValueTreeState parameters;

    struct MeterSnapshot
    {
        float subDb = -100.0f;
        float punchDb = -100.0f;
        float toneDb = -100.0f;
        float mudDb = -100.0f;
        float presenceDb = -100.0f;
        float attackDb = -100.0f;
        float peakDb = -100.0f;
    };

    MeterSnapshot getMeterSnapshot() const noexcept;

private:
    struct OnePole
    {
        float a = 0.0f, z = 0.0f;
        void setLowpass(float cutoff, double sr) noexcept;
        float process(float x) noexcept;
        void reset() noexcept { z = 0.0f; }
    };

    struct ChannelState
    {
        OnePole hpSub, lp60, lp120, lp150, lp350, lp700, lp1500, lp2000, lp5000;
        float envelopeSub = 0.0f, envelopePunch = 0.0f, envelopeTone = 0.0f;
        float envelopeMud = 0.0f, envelopePresence = 0.0f, envelopeAttack = 0.0f;
    };

    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();
    static float toDb(float value) noexcept;
    void updateMeter(const ChannelState& s, float peak) noexcept;

    std::array<ChannelState, 2> states {};
    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> subGain, mudGain, harmonicMix, clipDrive;
    double currentSampleRate = 44100.0;
    float meterSub = 0.0f, meterPunch = 0.0f, meterTone = 0.0f;
    float meterMud = 0.0f, meterPresence = 0.0f, meterAttack = 0.0f, meterPeak = 0.0f;
    std::atomic<float> publishedSub {-100.0f}, publishedPunch {-100.0f}, publishedTone {-100.0f};
    std::atomic<float> publishedMud {-100.0f}, publishedPresence {-100.0f}, publishedAttack {-100.0f};
    std::atomic<float> publishedPeak {-100.0f};

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(KAOMBO2AudioProcessor)
};
