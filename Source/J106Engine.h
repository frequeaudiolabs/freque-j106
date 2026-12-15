// Freque-j106 の音を作る部分。元の kr106（ultramaster_kr106, GPL-3.0）の KR106DSP をそのまま使う。
// 設定のしかた（モード・オーバーサンプル・つまみの変換）は、juno-106-mini.html の音作りと同じ。
#pragma once
#include <array>
#include <cmath>
#include <memory>
#include "KR106_DSP.h"
#include "KR106_DSP_SetParam.h"
#include "KR106SysEx.h"
#include "Params.h"
#include "Syx.h"
namespace j106 {
// KR106DSP::SetParam が使うつまみの番号（kr106 の PluginProcessor.h と同じ並び）
enum EParams { kBenderDco = 0, kBenderVcf, kArpRate, kLfoRate, kLfoDelay, kDcoLfo, kDcoPwm, kDcoSub, kDcoNoise, kHpfFreq, kVcfFreq, kVcfRes, kVcfEnv, kVcfLfo, kVcfKbd, kVcaLevel, kEnvA, kEnvD, kEnvS, kEnvR,
               kTranspose, kHold, kArpeggio, kDcoPulse, kDcoSaw, kDcoSubSw, kChorusOff, kChorusI, kChorusII, kOctTranspose, kArpMode, kArpRange, kLfoMode, kPwmMode, kVcfEnvInv, kVcaMode,
               kBender, kTuning, kPower, kPortaMode, kPortaRate, kTransposeOffset, kBenderLfo, kAdsrMode, kMasterVol };

class Engine {
public:
    static constexpr int kMaxChunk = 512;
    void prepare(double sampleRate) {
        sr = sampleRate; dsp = std::make_unique<KR106DSP<float>>(6);
        setup();
        // （Reset が作業用のメモリを4倍オーバーサンプル分まで先に確保するので、鳴らす所でメモリを取ることはない）
        rawValid = false; setMaster(masterSlider, true); setPorta(porta);
    }
    // 音色(18バイト)を反映。前回から変わった項目だけ更新する（つまみ操作中にLFOの遅れ等がやり直されないように）
    void setRaw(const Raw& r) {
        kr106::SysExDecoder d = decoder(); auto set = [this](int i, float v) { sp(i, v); };
        for (int cc = 0; cc < 16; ++cc) if (!rawValid || cur[(size_t) cc] != r[(size_t) cc]) {
            const int p = d.ccToParam(cc); if (p >= 0) sp(p, d.scaleCC(cc, r[(size_t) cc]));
            if (cc == 0x0F) sp(kDcoSubSw, r[0x0F] > 0 ? 1.f : 0.f);
        }
        if (!rawValid || cur[16] != r[16]) d.decodeSW1(r[16], set);
        if (!rawValid || cur[17] != r[17]) d.decodeSW2(r[17], set);
        cur = r; rawValid = true;
    }
    void setPorta(float t01) { porta = t01; if (dsp) sp(kPortaRate, t01); }
    void setMaster(float slider01, bool immediate = false) { masterSlider = slider01; if (!dsp) return; dsp->mMasterVol = slider01 * 0.4f; if (immediate) dsp->mMasterVolSmooth = dsp->mMasterVol; }
    void setLimit(bool on) { limit = on; }
    void setQuality(int n) { n = n <= 1 ? 1 : n <= 2 ? 2 : 4; if (n == os) return; os = n; if (dsp) dsp->SetOversample(n); }
    void noteOn(int n) { if (dsp) dsp->NoteOn(n, 100); }
    void noteOff(int n) { if (dsp) dsp->NoteOff(n); }
    void sustain(bool on) { if (dsp) sp(kHold, on ? 1.f : 0.f); }
    void modWheel(float v) { if (dsp) dsp->ControlChange(1, v); }
    void allNotesOff() { if (dsp) dsp->AllNotesOff(); }
    void panic() { if (dsp) { dsp->AllNotesOff(); for (int n = 0; n < 128; ++n) dsp->ForceRelease(n); } }
    void process(float* L, float* R, int n) {
        int pos = 0;
        while (pos < n) {
            const int c = std::min(kMaxChunk, n - pos); float* o[2] = {L + pos, R + pos}; dsp->ProcessBlock(nullptr, o, 2, c);
            if (limit) for (int i = 0; i < c; ++i) { o[0][i] = clip(o[0][i]); o[1][i] = clip(o[1][i]); }     // やわらかいリミッター（HTML版と同じ）
            pos += c;
        }
    }
private:
    void setup() {
        dsp->Reset(sr, kMaxChunk);
        sp(kPower, 1); sp(kAdsrMode, 1); sp(kPortaMode, 1);             // 106の動き・ポリI（実機の声割り当て）
        dsp->SetOversample(os); dsp->ForEachVoice([](kr106::Voice<float>& v) { v.mOscMode = 1; });
    }
    static float clip(float x) { const float a = x < 0 ? -x : x; if (a < 0.8f) return x; const float y = 0.8f + 0.2f * std::tanh((a - 0.8f) / 0.2f); return x < 0 ? -y : y; }
    void sp(int i, float v) { dsp->SetParam(i, (double) v); }
    static kr106::SysExDecoder decoder() {
        kr106::SysExDecoder d{}; d.kLfoRate = kLfoRate; d.kLfoDelay = kLfoDelay; d.kDcoLfo = kDcoLfo; d.kDcoPwm = kDcoPwm; d.kDcoNoise = kDcoNoise; d.kVcfFreq = kVcfFreq; d.kVcfRes = kVcfRes; d.kVcfEnv = kVcfEnv; d.kVcfLfo = kVcfLfo; d.kVcfKbd = kVcfKbd;
        d.kVcaLevel = kVcaLevel; d.kEnvA = kEnvA; d.kEnvD = kEnvD; d.kEnvS = kEnvS; d.kEnvR = kEnvR; d.kDcoSub = kDcoSub; d.kOctTranspose = kOctTranspose; d.kDcoPulse = kDcoPulse; d.kDcoSaw = kDcoSaw;
        d.kChorusOff = kChorusOff; d.kChorusI = kChorusI; d.kChorusII = kChorusII; d.kPwmMode = kPwmMode; d.kVcfEnvInv = kVcfEnvInv; d.kVcaMode = kVcaMode; d.kHpfFreq = kHpfFreq; d.kDcoSubSw = kDcoSubSw; d.j106Mode = true; return d;
    }
    std::unique_ptr<KR106DSP<float>> dsp; double sr = 44100; int os = 2; bool limit = true; float porta = 0, masterSlider = 0.25f; Raw cur{}; bool rawValid = false;
};
}  // namespace j106
