#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Factory.h"

juce::AudioProcessorValueTreeState::ParameterLayout J106Processor::makeLayout() {
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout L;
    for (auto& d : j106::defs()) {
        ParameterID pid{ d.id, 1 };
        if (!d.choices.empty()) { StringArray sa; for (auto& c : d.choices) sa.add(c); L.add(std::make_unique<AudioParameterChoice>(pid, d.name, sa, d.def)); }
        else L.add(std::make_unique<AudioParameterInt>(pid, d.name, 0, d.max, d.def));
    }
    L.add(std::make_unique<AudioParameterFloat>(ParameterID{ "MASTER", 1 }, "Master", NormalisableRange<float>(0.f, 1.f), 0.25f));
    return L;
}

J106Processor::J106Processor()
    : AudioProcessor(BusesProperties().withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "STATE", makeLayout()) {
    for (auto& d : j106::defs()) prm[(size_t) d.idx] = apvts.getRawParameterValue(d.id);
    master = apvts.getRawParameterValue("MASTER");
    for (int i = 0; i < 128; ++i) { j106::Tone t; t.name = j106::kFactory[i].name; t.r = j106::kFactory[i].raw; bank.push_back(t); }
    fullTone = bank[0]; setParamsFrom(fullTone);
    engine.prepare(44100);
}
void J106Processor::prepareToPlay(double sr, int) {
    sampleRate_ = sr; engine.prepare(sr); lastQuality = lastLimit = -1; lastPorta = lastMaster = -1.f;
}

// ---- 音色の受け渡し
void J106Processor::setParamsFrom(const j106::Tone& t) {
    for (auto& d : j106::defs()) {
        if (d.idx >= j106::kNumTone) continue;                       // 全体の設定（ポルタメント・品質・リミッター）は、音色を切り替えても変えない
        const int v = juce::jlimit(0, d.max, j106::getK(t.r, d.idx));
        if (auto* par = apvts.getParameter(d.id)) par->setValueNotifyingHost(par->convertTo0to1((float) v));
    }
}
j106::Tone J106Processor::currentTone() {                            // fullTone に、動かしたつまみだけを書き戻す（触っていないビットは元のまま）
    j106::Tone t; { juce::SpinLock::ScopedLockType l(lock); t = fullTone; }
    for (auto& d : j106::defs()) {
        if (d.idx >= j106::kNumTone) continue;
        const int v = juce::roundToInt(prm[(size_t) d.idx]->load());
        if (juce::jlimit(0, d.max, j106::getK(t.r, d.idx)) != v) j106::putK(t.r, d.idx, v);
    }
    return t;
}
void J106Processor::applyTone(const j106::Tone& t) {
    setParamsFrom(t);
    { juce::SpinLock::ScopedLockType l(lock); fullTone = t; }
    if (onToneChanged) onToneChanged();
}
void J106Processor::setToneName(const juce::String& n) { juce::SpinLock::ScopedLockType l(lock); fullTone.name = n.substring(0, 16).toStdString(); }

juce::String J106Processor::bankToJson(const std::vector<j106::Tone>& tones) {
    juce::Array<juce::var> arr;
    for (auto& t : tones) { auto* o = new juce::DynamicObject(); o->setProperty("name", juce::String(t.name)); juce::Array<juce::var> raw; for (auto x : t.r) raw.add((int) x); o->setProperty("raw", raw); arr.add(juce::var(o)); }
    auto* root = new juce::DynamicObject(); root->setProperty("juno106bank", 1); root->setProperty("tones", arr);
    return juce::JSON::toString(juce::var(root));
}
bool J106Processor::bankFromJson(const juce::String& text, std::vector<j106::Tone>& out) {
    auto v = juce::JSON::parse(text); if (!v.isObject() || (int) v.getProperty("juno106bank", 0) != 1) return false;
    auto* arr = v.getProperty("tones", {}).getArray(); if (!arr) return false;
    out.clear();
    for (auto& e : *arr) {
        auto* raw = e.getProperty("raw", {}).getArray(); if (!raw) continue;
        j106::Tone t; t.name = e.getProperty("name", "TONE").toString().substring(0, 16).toStdString();
        for (int i = 0; i < 18; ++i) t.r[(size_t) i] = (uint8_t) ((i < raw->size() ? (int) (*raw)[i] : 0) & 127);
        out.push_back(t);
    }
    return !out.empty();
}
int J106Processor::loadFile(const juce::File& f) {
    std::vector<j106::Tone> ts;
    if (f.hasFileExtension("json")) { if (!bankFromJson(f.loadFileAsString(), ts)) return 0; }
    else {
        juce::MemoryBlock mb; if (!f.loadFileAsData(mb)) return 0;
        auto raws = j106::parseSyx((const uint8_t*) mb.getData(), mb.getSize()); if (raws.empty()) return 0;
        auto names = j106::namesFromFile(f.getFileName().toStdString(), raws.size());
        for (size_t i = 0; i < raws.size(); ++i) { j106::Tone t; t.name = names[i]; t.r = raws[i]; ts.push_back(t); }
    }
    bank = std::move(ts); bankIndex = 0; return (int) bank.size();
}
bool J106Processor::saveBank(const juce::File& f) {
    auto tones = bank; if (bankIndex >= 0 && bankIndex < (int) tones.size()) { auto c = currentTone(); tones[(size_t) bankIndex].r = c.r; }
    if (f.hasFileExtension("json")) return f.replaceWithText(bankToJson(tones));
    auto bytes = j106::buildSyx(tones); return f.replaceWithData(bytes.data(), bytes.size());
}

// ---- 音を作る
j106::Raw J106Processor::rawFromValues(const std::array<int, j106::kNumTone>& v) {
    j106::Raw r{}; for (int i = 0; i < j106::kNumTone; ++i) j106::putK(r, i, v[(size_t) i]); return r;
}
void J106Processor::processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer& midi) {
    juce::ScopedNoDenormals nd; buf.clear();
    const int N = buf.getNumSamples(); float* L = buf.getWritePointer(0); float* R = buf.getWritePointer(1);
    std::array<int, j106::kNumTone> vals; for (auto& d : j106::defs()) if (d.idx < j106::kNumTone) vals[(size_t) d.idx] = juce::jlimit(0, d.max, juce::roundToInt(prm[(size_t) d.idx]->load()));
    engine.setRaw(rawFromValues(vals));
    const int q = juce::roundToInt(prm[j106::QUALITY]->load()), lim = juce::roundToInt(prm[j106::LIMIT]->load()); const float po = prm[j106::PORTA]->load() / 127.f, ma = master->load();
    if (q != lastQuality) { engine.setQuality(q == 0 ? 1 : q == 1 ? 2 : 4); lastQuality = q; }
    if (lim != lastLimit) { engine.setLimit(lim != 0); lastLimit = lim; }
    if (po != lastPorta) { engine.setPorta(po); lastPorta = po; }
    if (ma != lastMaster) { engine.setMaster(ma); lastMaster = ma; }
    int pos = 0;
    auto run = [&](int to) { if (to > pos) { engine.process(L + pos, R + pos, to - pos); pos = to; } };
    for (const auto meta : midi) {
        run(juce::jlimit(0, N, meta.samplePosition));
        const auto m = meta.getMessage();
        if (m.isNoteOn()) engine.noteOn(m.getNoteNumber());
        else if (m.isNoteOff()) engine.noteOff(m.getNoteNumber());
        else if (m.isController() && m.getControllerNumber() == 64) engine.sustain(m.getControllerValue() >= 64);
        else if (m.isController() && m.getControllerNumber() == 1) engine.modWheel(m.getControllerValue() / 127.f);
        else if (m.isAllNotesOff()) engine.allNotesOff();
        else if (m.isAllSoundOff()) engine.panic();
    }
    run(N);
}

// ---- 保存と復元（DAWのプロジェクトに入る）
void J106Processor::getStateInformation(juce::MemoryBlock& dest) {
    auto st = apvts.copyState(); std::unique_ptr<juce::XmlElement> xml(st.createXml());
    auto t = currentTone(); xml->setAttribute("raw", juce::Base64::toBase64(t.r.data(), 18)); xml->setAttribute("name", juce::String(t.name));
    xml->setAttribute("bank", bankToJson(bank)); xml->setAttribute("bankIndex", bankIndex);
    copyXmlToBinary(*xml, dest);
}
void J106Processor::setStateInformation(const void* data, int size) {
    std::unique_ptr<juce::XmlElement> xml(getXmlFromBinary(data, size));
    if (!xml) return;
    j106::Tone t = fullTone;
    if (xml->hasAttribute("raw")) { juce::MemoryOutputStream mo; juce::Base64::convertFromBase64(mo, xml->getStringAttribute("raw")); if (mo.getDataSize() >= 18) std::memcpy(t.r.data(), mo.getData(), 18); }
    if (xml->hasAttribute("name")) t.name = xml->getStringAttribute("name").toStdString();
    if (xml->hasAttribute("bank")) { std::vector<j106::Tone> b; if (bankFromJson(xml->getStringAttribute("bank"), b)) { bank = std::move(b); bankIndex = juce::jlimit(0, (int) bank.size() - 1, xml->getIntAttribute("bankIndex", 0)); } }
    apvts.replaceState(juce::ValueTree::fromXml(*xml));
    { juce::SpinLock::ScopedLockType l(lock); fullTone = t; }
    if (onToneChanged) onToneChanged();
}
juce::AudioProcessorEditor* J106Processor::createEditor() { return new J106Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new J106Processor(); }
