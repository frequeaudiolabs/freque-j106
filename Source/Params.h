// プラグインのつまみの一覧。id・並び・最初の値は juno-106-mini.html の GROUPS と同じ。
// 音色(syx)に入るもの = 先頭の24個（16個のスライダー + 8個のスイッチ）。その後ろは「全体の設定」。
#pragma once
#include <string>
#include <vector>
namespace j106 {
enum PIdx { LFORATE, LFODELY, DCOLFO, PWM, NOISE, VCFFREQ, VCFRESO, VCFENVD, VCFLFO, VCFKYBD, VCALEVL, ENVA, ENVD, ENVS, ENVR, SUB,   // 0..15 = 音色データの先頭16バイト
            OCT, PULSE, SAW, CHORUS, PWMMODE, ENVINV, VCAMODE, HPF,                                                                      // 16..23 = スイッチ
            PORTA, QUALITY, LIMIT, NPARAM };
constexpr int kNumTone = 24;
struct PDef { PIdx idx; const char* id; const char* label; const char* name; const char* group; int max; std::vector<std::string> choices; int def; };
inline const std::vector<PDef>& defs() {
    static const std::vector<PDef> d = {
        {LFORATE, "lforate", "RATE", "LFO Rate", "LFO", 127, {}, 40}, {LFODELY, "lfodely", "DELAY", "LFO Delay", "LFO", 127, {}, 0},
        {DCOLFO, "dcolfo", "LFO", "DCO LFO", "DCO", 127, {}, 0}, {PWM, "pwm", "PWM", "PWM", "DCO", 105, {}, 60},
        {SUB, "sub", "SUB", "Sub", "DCO", 127, {}, 0}, {NOISE, "noise", "NOISE", "Noise", "DCO", 127, {}, 0},
        {PWMMODE, "pwmmode", "PWM SRC", "PWM Mode", "DCO", 1, {"LFO", "MANUAL"}, 1}, {OCT, "oct", "RANGE", "Range", "DCO", 2, {"16'", "8'", "4'"}, 1},
        {PULSE, "pulse", "PULSE", "Pulse", "DCO", 1, {"OFF", "ON"}, 1}, {SAW, "saw", "SAW", "Saw", "DCO", 1, {"OFF", "ON"}, 1},
        {HPF, "hpf", "HPF", "HPF", "HPF", 3, {"0 BASS", "1 FLAT", "2", "3"}, 1},
        {VCFFREQ, "vcffreq", "FREQ", "VCF Freq", "VCF", 127, {}, 80}, {VCFRESO, "vcfreso", "RES", "VCF Res", "VCF", 127, {}, 30},
        {VCFENVD, "vcfenvd", "ENV", "VCF Env", "VCF", 127, {}, 50}, {VCFLFO, "vcflfo", "LFO", "VCF LFO", "VCF", 127, {}, 0},
        {VCFKYBD, "vcfkybd", "KYBD", "VCF Kybd", "VCF", 127, {}, 64}, {ENVINV, "envinv", "ENV DIR", "VCF Env Dir", "VCF", 1, {"NORM", "INV"}, 0},
        {VCALEVL, "vcalevl", "LEVEL", "VCA Level", "VCA", 127, {}, 64}, {VCAMODE, "vcamode", "MODE", "VCA Mode", "VCA", 1, {"ENV", "GATE"}, 0},
        {ENVA, "envA", "A", "Env A", "ENV", 127, {}, 5}, {ENVD, "envD", "D", "Env D", "ENV", 127, {}, 50},
        {ENVS, "envS", "S", "Env S", "ENV", 127, {}, 90}, {ENVR, "envR", "R", "Env R", "ENV", 127, {}, 40},
        {CHORUS, "chorus", "CHORUS", "Chorus", "CHORUS", 2, {"OFF", "I", "II"}, 1},
        {PORTA, "porta", "RATE", "Portamento", "PORTAMENTO", 127, {}, 0},
        {QUALITY, "quality", "QUALITY", "Quality", "OUTPUT", 2, {"1x", "2x", "4x"}, 1}, {LIMIT, "limit", "LIMITER", "Limiter", "OUTPUT", 1, {"OFF", "ON"}, 1},
    };
    return d;
}
}  // namespace j106
