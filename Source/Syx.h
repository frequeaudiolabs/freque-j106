// JUNO-106 の音色（18バイト）と syx(APR) の読み書き。画面にも音にも依存しない。juno-106-mini.html の get/put/parseSyx/buildApr と同じ処理。
// 1音 = 18バイト: [0-15]=スライダー16個(0〜127, PWMだけ0〜105), [16]=SW1, [17]=SW2。音色に名前は入っていない（名前はアプリ側で持つ）。
#pragma once
#include <algorithm>
#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>
#include "Params.h"
namespace j106 {
using Raw = std::array<uint8_t, 18>;
struct Tone { std::string name; Raw r{}; };
inline Tone blankTone() { Tone t; t.name = "Empty"; t.r[16] = 0x21; return t; }       // 全部0、16'、コーラスOFF

// 音色の項目の値を取り出す／入れる（key は Params.h の id）
inline int getK(const Raw& r, int idx) {
    if (idx <= SUB) return r[(size_t) idx] & 127;
    const int a = r[16], b = r[17];
    switch (idx) {
        case OCT: return a & 4 ? 2 : a & 2 ? 1 : 0;
        case PULSE: return (a >> 3) & 1;
        case SAW: return (a >> 4) & 1;
        case CHORUS: return a & 0x20 ? 0 : (a & 0x40 ? 1 : 2);
        case PWMMODE: return b & 1;
        case ENVINV: return (b >> 1) & 1;
        case VCAMODE: return (b >> 2) & 1;
        case HPF: return 3 - ((b >> 3) & 3);
    }
    return 0;
}
inline void putK(Raw& r, int idx, int v) {
    if (idx <= SUB) { r[(size_t) idx] = (uint8_t) std::max(0, std::min(idx == PWM ? 105 : 127, v)); return; }
    int a = r[16], b = r[17];
    switch (idx) {
        case OCT: a = (a & ~7) | (v == 0 ? 1 : v == 1 ? 2 : 4); break;
        case PULSE: a = (a & ~8) | (v ? 8 : 0); break;
        case SAW: a = (a & ~16) | (v ? 16 : 0); break;
        case CHORUS: if (v == 0) a |= 0x20; else a = (a & ~0x20 & ~0x40) | (v == 1 ? 0x40 : 0); break;
        case PWMMODE: b = (b & ~1) | (v ? 1 : 0); break;
        case ENVINV: b = (b & ~2) | (v ? 2 : 0); break;
        case VCAMODE: b = (b & ~4) | (v ? 4 : 0); break;
        case HPF: b = (b & ~0x18) | ((3 - v) << 3); break;
    }
    r[16] = (uint8_t) a; r[17] = (uint8_t) b;
}
// APR（単品）: F0 41 30 0n pp <18個> F7 = 24バイト
inline std::vector<uint8_t> buildApr(const Raw& r, int num = 0, int ch = 0) {
    std::vector<uint8_t> o = {0xF0, 0x41, 0x30, (uint8_t) (ch & 15), (uint8_t) (num & 127)};
    for (int i = 0; i < 18; ++i) o.push_back(r[(size_t) i] & 127);
    o.push_back(0xF7); return o;
}
inline std::vector<uint8_t> buildSyx(const std::vector<Tone>& tones) {
    std::vector<uint8_t> out; for (size_t i = 0; i < tones.size(); ++i) { auto a = buildApr(tones[i].r, (int) i); out.insert(out.end(), a.begin(), a.end()); } return out;
}
// syxファイル → 音色の並び。APR(0x30 / 0x31)だけ拾い、IPRなどは読み飛ばす
inline std::vector<Raw> parseSyx(const uint8_t* u, size_t n) {
    std::vector<Raw> out; size_t i = 0;
    while (i < n) {
        if (u[i] != 0xF0) { ++i; continue; }
        size_t j = i + 1; while (j < n && u[j] != 0xF7) ++j;
        const size_t len = j - i + 1; const uint8_t* m = u + i;
        if (len == 24 && m[1] == 0x41 && (m[2] == 0x30 || m[2] == 0x31)) { Raw r; for (int x = 0; x < 18; ++x) r[(size_t) x] = m[5 + x] & 127; out.push_back(r); }
        i = j + 1;
    }
    return out;
}
// 名前: ファイル名から付ける。複数入りなら「先頭+番号」。先頭の「01_」は順番用なので外す
inline std::vector<std::string> namesFromFile(std::string f, size_t n) {
    if (f.size() > 4 && (f.substr(f.size() - 4) == ".syx" || f.substr(f.size() - 4) == ".SYX")) f.resize(f.size() - 4);
    size_t k = 0; while (k < f.size() && isdigit((unsigned char) f[k])) ++k; if (k > 0 && k < f.size() && f[k] == '_') f = f.substr(k + 1);
    if (f.empty()) f = "TONE"; f = f.substr(0, 16);
    std::vector<std::string> out;
    for (size_t i = 0; i < n; ++i) { char num[16]; std::snprintf(num, sizeof num, "%02d", (int) i + 1); out.push_back(n > 1 ? f.substr(0, 12) + " " + num : f); }
    return out;
}
}  // namespace j106
