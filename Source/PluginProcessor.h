#pragma once
#include <atomic>
#include <functional>
#include <juce_audio_processors/juce_audio_processors.h>
#include "J106Engine.h"
#include "Syx.h"

class J106Processor : public juce::AudioProcessor {
public:
    J106Processor();
    ~J106Processor() override = default;
    const juce::String getName() const override { return "Freque-j106"; }
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return true; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 10.0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override;
    void setStateInformation(const void*, int) override;

    // ---- 画面（メッセージスレッド）から使う
    juce::AudioProcessorValueTreeState apvts;
    std::vector<j106::Tone> bank;                        // 音色の一覧（最初は kr106 のファクトリー128音）
    int bankIndex = 0;
    int loadFile(const juce::File& f);                   // .syx / .json を読む。読めた音数（0なら失敗）
    bool saveBank(const juce::File& f);                  // .syx（名前なし）か .json（名前つき）で、一覧をまとめて書き出す
    void applyTone(const j106::Tone& t);                 // 音色をまるごと切り替える
    void setToneName(const juce::String& n);
    j106::Tone currentTone();                            // いまのつまみの状態を音色として取り出す
    juce::String currentName() const { juce::SpinLock::ScopedLockType l(lock); return juce::String(fullTone.name); }
    std::function<void()> onToneChanged;

    static juce::String bankToJson(const std::vector<j106::Tone>& tones);
    static bool bankFromJson(const juce::String& text, std::vector<j106::Tone>& out);
    static j106::Raw rawFromValues(const std::array<int, j106::kNumTone>& v);

private:
    static juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();
    void setParamsFrom(const j106::Tone& t);
    j106::Engine engine; double sampleRate_ = 44100;
    j106::Tone fullTone; mutable juce::SpinLock lock;
    std::array<std::atomic<float>*, j106::NPARAM> prm{};
    std::atomic<float>* master = nullptr;
    int lastQuality = -1, lastLimit = -1; float lastPorta = -1.f, lastMaster = -1.f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(J106Processor)
};
