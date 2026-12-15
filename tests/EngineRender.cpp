// 画面なしで、エンジン(j106::Engine)だけを動かして音をファイルに書き出す試験用プログラム。
// 使い方: EngineRender scenario.txt out.f32 [sr]   scenario: dur 秒 / raw 18個 / on 位置 音 / off 位置 音 / master 値 / porta 0〜1 / limit 0|1 / quality 1|2|4
#include <cstdio>
#include <fstream>
#include <sstream>
#include "../Source/J106Engine.h"
int main(int argc, char** argv) {
    double sr = argc > 3 ? atof(argv[3]) : 44100; long total = 0; j106::Raw raw{}; struct Ev { long t; int k, n; }; std::vector<Ev> ev; double master = 0.3, porta = 0; int limit = 1, q = 2;
    std::ifstream f(argv[1]); std::string line;
    while (std::getline(f, line)) { std::istringstream is(line); std::string c; is >> c;
        if (c == "dur") { double d; is >> d; total = (long) (d * sr + .5); } else if (c == "raw") { for (int i = 0; i < 18; i++) { int v; is >> v; raw[(size_t) i] = (uint8_t) v; } }
        else if (c == "on") { long t; int n; is >> t >> n; ev.push_back({t, 1, n}); } else if (c == "off") { long t; int n; is >> t >> n; ev.push_back({t, 0, n}); }
        else if (c == "master") is >> master; else if (c == "porta") is >> porta; else if (c == "limit") is >> limit; else if (c == "quality") is >> q; }
    j106::Engine e; e.setQuality(q); e.prepare(sr); e.setRaw(raw); e.setLimit(limit != 0); e.setMaster((float) (master / 0.4), true); e.setPorta((float) porta);
    std::vector<float> L((size_t) total), R((size_t) total); long pos = 0; size_t ei = 0;
    std::stable_sort(ev.begin(), ev.end(), [](const Ev& a, const Ev& b) { return a.t < b.t; });
    while (pos < total) { while (ei < ev.size() && ev[ei].t <= pos) { if (ev[ei].k) e.noteOn(ev[ei].n); else e.noteOff(ev[ei].n); ei++; }
        long n = std::min<long>(128, total - pos); if (ei < ev.size()) n = std::min<long>(n, std::max<long>(1, ev[ei].t - pos));
        e.process(L.data() + pos, R.data() + pos, (int) n); pos += n; }
    std::ofstream o(argv[2], std::ios::binary); o.write((char*) L.data(), total * 4); o.write((char*) R.data(), total * 4); printf("rendered %ld\n", total); }
