// 画面なしで、プラグイン本体（J106Processor）を動かして確かめる試験。
// 使い方: ProcTest [j106-factory.syx] [JUN6_SOUND.syx]
#include <chrono>
#include <cmath>
#include "../Source/PluginProcessor.h"
#include "../Source/Factory.h"
static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { ++fails; std::printf("  NG: %s\n", msg); } else std::printf("  OK: %s\n", msg); } while (0)
static void setParam(J106Processor& p, const char* id, float real) { auto* par = p.apvts.getParameter(id); par->setValueNotifyingHost(par->convertTo0to1(real)); }
static std::unique_ptr<J106Processor> make(double sr, int blk) { auto p = std::make_unique<J106Processor>(); p->setRateAndBufferSizeDetails(sr, blk); p->prepareToPlay(sr, blk); return p; }
using Ev = std::vector<std::pair<int, juce::MidiMessage>>;
static std::vector<float> run(J106Processor& p, int n, const Ev& ev, int block = 128) {
    std::vector<float> out; juce::AudioBuffer<float> b(2, block);
    for (int pos = 0; pos < n; pos += block) { juce::MidiBuffer mb; for (auto& e : ev) if (e.first >= pos && e.first < pos + block) mb.addEvent(e.second, e.first - pos);
        b.clear(); p.processBlock(b, mb); for (int i = 0; i < block; ++i) out.push_back(b.getSample(0, i)); }
    return out;
}
static float peak(const std::vector<float>& v, size_t a = 0, size_t z = SIZE_MAX) { float m = 0; for (size_t i = a; i < std::min(z, v.size()); ++i) m = std::max(m, std::abs(v[i])); return m; }
static bool finite(const std::vector<float>& v) { for (float x : v) if (!std::isfinite(x)) return false; return true; }
static juce::MidiMessage on(int n, int v = 100) { return juce::MidiMessage::noteOn(1, n, (juce::uint8) v); }
static juce::MidiMessage off(int n) { return juce::MidiMessage::noteOff(1, n); }

int main(int argc, char** argv) {
    juce::ScopedJuceInitialiser_GUI init;
    std::printf("[1] プラグイン本体の音 = エンジン単体の音（1サンプルずつ同じ）\n");
    {
        auto p = make(44100, 128); setParam(*p, "limit", 0);
        auto out = run(*p, 44100, { { 0, on(60) }, { 20000, off(60) }, { 9000, on(67) } });
        j106::Engine e; e.prepare(44100); e.setLimit(false); e.setMaster(0.25f, true); j106::Raw r = j106::kFactory[0].raw; e.setRaw(r);
        std::vector<float> L(44100), R(44100); long pos = 0; std::vector<std::tuple<long, int, int>> evs = { { 0, 1, 60 }, { 9000, 1, 67 }, { 20000, 0, 60 } }; size_t ei = 0;
        while (pos < 44100) { while (ei < evs.size() && std::get<0>(evs[ei]) <= pos) { auto [t, k, n] = evs[ei++]; if (k) e.noteOn(n); else e.noteOff(n); }
            long n = std::min<long>(128, 44100 - pos); if (ei < evs.size()) n = std::min<long>(n, std::max<long>(1, std::get<0>(evs[ei]) - pos));
            e.process(L.data() + pos, R.data() + pos, (int) n); pos += n; }
        int diff = 0; for (int i = 0; i < 44100; ++i) if (out[(size_t) i] != L[(size_t) i]) ++diff;
        std::printf("  違うサンプル数=%d ピーク=%.3f\n", diff, peak(out)); CHECK(diff == 0 && peak(out) > 0.05f, "エンジン単体と完全に同じ音が出る");
    }
    std::printf("[2] 2つ同時に立ち上げても混ざらない\n");
    {
        auto a = make(44100, 128), b = make(44100, 128), c = make(44100, 128);
        auto oa = run(*a, 20000, { { 0, on(64) } }); auto ob = run(*b, 20000, {}); auto oc = run(*c, 20000, { { 0, on(64) } });
        CHECK(peak(oa) > 0.05f && peak(ob) < 1e-3f, "片方だけ鳴らす→もう片方はほぼ無音（床ノイズのみ）"); CHECK(oa == oc, "同じ演奏なら、何個目でも同じ音");
        std::vector<std::unique_ptr<J106Processor>> many; for (int i = 0; i < 20; ++i) many.push_back(make(44100, 128)); CHECK(many.size() == 20, "20個同時に作れる");
    }
    std::printf("[3] 44.1k / 48k / 96k で動く。異常値がない\n");
    for (double sr : { 44100.0, 48000.0, 96000.0 }) {
        auto p = make(sr, 512); auto out = run(*p, (int) sr, { { 0, on(60) }, { 0, on(64) }, { 0, on(67) }, { (int) sr / 2, off(60) } }, 512);
        char m[100]; std::snprintf(m, sizeof m, "%.0fHz: 音が出て、割れない（ピーク%.2f）", sr, peak(out)); CHECK(peak(out) > 0.05f && peak(out) <= 1.0f && finite(out), m);
    }
    std::printf("[4] つまみで音が変わる / 保存と復元 / ブロックの大きさが違っても同じ音 / 品質の切り替え\n");
    {
        auto rms = [](const std::vector<float>& v, size_t a, size_t z) { double e = 0; for (size_t i = a; i < z; ++i) e += (double) v[i] * v[i]; return std::sqrt(e / (double) (z - a)); };
        auto p = make(44100, 128); for (auto* id : { "vcfenvd", "vcfkybd", "vcflfo" }) setParam(*p, id, 0); setParam(*p, "vcffreq", 120); auto bright = run(*p, 20000, { { 0, on(72) } });
        auto q = make(44100, 128); for (auto* id : { "vcfenvd", "vcfkybd", "vcflfo" }) setParam(*q, id, 0); setParam(*q, "vcffreq", 20); auto dark = run(*q, 20000, { { 0, on(72) } });
        std::printf("  明るい音のRMS=%.4f  暗い音のRMS=%.4f\n", rms(bright, 5000, 20000), rms(dark, 5000, 20000)); CHECK(rms(dark, 5000, 20000) < 0.7 * rms(bright, 5000, 20000), "FREQを下げると音が小さくなる（ローパス）");
        juce::MemoryBlock mb; q->getStateInformation(mb);
        J106Processor r; r.setStateInformation(mb.getData(), (int) mb.getSize()); r.setRateAndBufferSizeDetails(44100, 128); r.prepareToPlay(44100, 128);
        auto again = run(r, 20000, { { 0, on(72) } }); CHECK(again == dark, "保存→復元で、同じ音になる");
        CHECK(r.bank.size() == 128 && r.bank[0].name == "Brass", "保存→復元で、音色の一覧も戻る");
        auto big = make(44100, 1024); auto o2 = run(*big, 20480, { { 0, on(72) } }, 1024); auto sm = make(44100, 64); auto o3 = run(*sm, 20480, { { 0, on(72) } }, 64);
        bool same = true; for (int i = 0; i < 20000; ++i) same &= (std::abs(o2[(size_t) i] - o3[(size_t) i]) < 1e-5f); CHECK(same, "ブロックが64でも1024でも同じ音");
        for (int qv : { 0, 1, 2 }) { auto z = make(48000, 256); setParam(*z, "quality", (float) qv); auto o = run(*z, 48000, { { 0, on(60) }, { 0, on(64) } }, 256); char m[80]; std::snprintf(m, sizeof m, "品質 %dx で鳴る（ピーク%.2f）", qv == 0 ? 1 : qv == 1 ? 2 : 4, peak(o)); CHECK(peak(o) > 0.05f && finite(o), m); }
    }
    std::printf("[5] サスティンペダル / All Notes Off / ポルタメント\n");
    {
        auto p = make(44100, 128); setParam(*p, "envR", 10);
        auto out = run(*p, 44100, { { 0, on(60) }, { 2000, juce::MidiMessage::controllerEvent(1, 64, 127) }, { 4000, off(60) }, { 30000, juce::MidiMessage::controllerEvent(1, 64, 0) } });
        CHECK(peak(out, 10000, 25000) > 0.02f, "ペダルを踏んでいる間は、鍵盤を離しても鳴り続ける"); CHECK(peak(out, 40000, 44100) < 0.5f * peak(out, 10000, 25000), "ペダルを上げると、音が消えていく");
        auto q = make(44100, 128); setParam(*q, "envR", 10); auto o2 = run(*q, 30000, { { 0, on(60) }, { 5000, juce::MidiMessage::allNotesOff(1) } }); CHECK(peak(o2, 25000) < peak(o2, 2000, 5000) * 0.1f, "All Notes Off で音が止まる");
        auto a = make(44100, 128); auto b = make(44100, 128); setParam(*b, "porta", 90);
        Ev ev; for (int i = 0; i < 14; ++i) { ev.push_back({ i * 5000, on(48 + 13 * (i % 3) + i) }); ev.push_back({ i * 5000 + 4000, off(48 + 13 * (i % 3) + i) }); }
        auto oa = run(*a, 70000, ev), ob = run(*b, 70000, ev); bool differ = false; for (size_t i = 0; i < oa.size(); ++i) if (std::abs(oa[i] - ob[i]) > 1e-3f) { differ = true; break; } CHECK(differ, "ポルタメントを上げると、音が変わる");
    }
    std::printf("[6] 重さ（6音和音を10秒ぶん作る時間）\n");
    for (int qv : { 1, 2 }) {
        auto p = make(44100, 256); setParam(*p, "quality", (float) qv); Ev ev; for (int i = 0; i < 6; ++i) ev.push_back({ 0, on(48 + 4 * i) });
        auto t0 = std::chrono::steady_clock::now(); auto out = run(*p, 441000, ev, 256); double sec = std::chrono::duration<double>(std::chrono::steady_clock::now() - t0).count();
        std::printf("  品質%dx: 10秒ぶんの音を %.2f 秒で作った（CPU使用率の目安 %.0f%%）\n", qv == 1 ? 2 : 4, sec, sec / 10 * 100); CHECK(sec < 5.0 && finite(out), "リアルタイムの半分より速い");
    }
    std::printf("[7] 音色: ファクトリー128音 / syxの読み書き\n");
    {
        auto p = make(48000, 256); CHECK(p->bank.size() == 128, "起動時にファクトリー128音が入っている");
        int silent = 0, loud = 0, bad = 0; float worst = 0;
        for (size_t i = 0; i < p->bank.size(); ++i) { auto q = make(48000, 256); q->applyTone(p->bank[i]);
            auto o = run(*q, 48000, { { 0, on(60) }, { 0, on(64) }, { 0, on(67) }, { 24000, off(60) }, { 24000, off(64) }, { 24000, off(67) } }, 256);
            const float pk = peak(o); worst = std::max(worst, pk); if (pk < 1e-3f) ++silent; if (pk > 1.0f) ++loud; if (!finite(o)) ++bad; }
        std::printf("  128音（3音和音）: 無音=%d 音割れ(>1.0)=%d 異常値=%d 最大ピーク=%.2f\n", silent, loud, bad, worst); CHECK(loud == 0 && bad == 0 && silent == 0, "128音のどれも鳴り、1.0を超えず、異常値(NaN)もない");
        p->applyTone(p->bank[5]); auto cur = p->currentTone(); CHECK(cur.r == p->bank[5].r, "切り替え後に取り出した音色が、読んだものと同じ（18バイト全部）");
        auto bytes = j106::buildSyx(p->bank); auto back = j106::parseSyx(bytes.data(), bytes.size()); bool eq = back.size() == 128; for (size_t i = 0; eq && i < 128; ++i) eq = back[i] == p->bank[i].r; CHECK(eq && bytes.size() == 128 * 24, "まとめて書き出して読み直すと、128音とも同じ（24バイト×128）");
        std::vector<j106::Tone> js; CHECK(J106Processor::bankFromJson(J106Processor::bankToJson(p->bank), js) && js.size() == 128 && js[7].name == p->bank[7].name && js[7].r == p->bank[7].r, "名前つき .json の書き出し→読み直しが同じ");
    }
    if (argc > 1) {
        std::printf("[8] 実際の syx ファイル\n"); auto p = make(44100, 128); const int n = p->loadFile(juce::File(argv[1])); CHECK(n == 128, "j106-factory.syx から128音読めた");
        if (n == 128) { bool same = true; for (int i = 0; i < 128; ++i) same &= (p->bank[(size_t) i].r == j106::kFactory[i].raw); CHECK(same, "ファイルの128音が、内蔵のファクトリーと同じ"); std::printf("  名前の例: \"%s\"\n", p->bank[0].name.c_str()); }
    }
    if (argc > 2) { auto p = make(44100, 128); const int n = p->loadFile(juce::File(argv[2])); CHECK(n == 1, "JUN6_SOUND.syx（単品）を1音読めた"); if (n == 1) { p->applyTone(p->bank[0]); auto out = run(*p, 30000, { { 0, on(60) } }); CHECK(peak(out) > 0.02f, "読んだ単品の音が鳴る"); } }
    std::printf("\n%s (%d 件の失敗)\n", fails ? "失敗あり" : "すべて合格", fails); return fails ? 1 : 0;
}
