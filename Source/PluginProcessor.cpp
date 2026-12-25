#include "PluginProcessor.h"
#include "PluginEditor.h"
using namespace juce; using d110::kTone;

EdProcessor::EdProcessor() : AudioProcessor(BusesProperties().withOutput("Output", AudioChannelSet::stereo(), true)), Thread("D-110 MIDI")
{
    PropertiesFile::Options o; o.applicationName = "D110 Editor"; o.filenameSuffix = "settings"; o.folderName = "D110 Editor"; o.osxLibrarySubFolder = "Application Support"; settings = std::make_unique<PropertiesFile>(o);
    engine.unit = jlimit(1,32,settings->getIntValue("unit",17)); engine.out = [this](const uint8_t* d, int n) { if (mo) mo->sendMessageNow(MidiMessage(d,n)); };
    openPorts(settings->getValue("out"), settings->getValue("in"));
}
EdProcessor::~EdProcessor() { stopThread(2000); if (mi) mi->stop(); mi = nullptr; mo = nullptr; }
void EdProcessor::store() { settings->setValue("out",outId); settings->setValue("in",inId); settings->setValue("unit",engine.unit.load()); settings->saveIfNeeded(); }
void EdProcessor::openPorts(const String& o, const String& i)
{
    stopThread(2000); if (mi) mi->stop(); mi = nullptr; mo = nullptr; outId = o; inId = i;
    if (o.isNotEmpty()) mo = MidiOutput::openDevice(o); if (i.isNotEmpty() && (mi = MidiInput::openDevice(i,this))) mi->start();
    engine.canSend = mo != nullptr; engine.canReceive = mo && mi; engine.connected();
    if (mo) { if (engine.anyValid()) { engine.hold = true; ask = true; } else if (mi) engine.getCurrent(); }
    if (mo) startThread(Priority::high);
}
void EdProcessor::checkPorts()                               // a cable or interface came back, or went away
{
    auto has = [](const Array<MidiDeviceInfo>& l, const String& id) { for (auto& d : l) if (d.identifier == id) return true; return false; };
    const auto o = MidiOutput::getAvailableDevices(), i = MidiInput::getAvailableDevices(); const bool wantOut = outId.isNotEmpty() && has(o,outId), wantIn = inId.isNotEmpty() && has(i,inId);
    if (wantOut != (mo != nullptr) || wantIn != (mi != nullptr)) openPorts(outId,inId); else store();
}
void EdProcessor::setUnit(int u) { engine.unit = jlimit(1,32,u); engine.connected(); if (engine.anyValid()) { engine.hold = engine.canSend.load(); ask = engine.canSend.load(); } }
void EdProcessor::answer(bool send) { ask = false; engine.hold = false; if (!send) engine.getCurrent(); }
void EdProcessor::useTestPort(std::function<void(const uint8_t*, int)> f) { stopThread(2000); if (mi) mi->stop(); mi = nullptr; mo = nullptr; engine.out = std::move(f); engine.canSend = engine.canReceive = true; engine.connected(); }
void EdProcessor::handleIncomingMidiMessage(MidiInput*, const MidiMessage& m) { if (m.isSysEx()) { engine.received(m.getRawData(), m.getRawDataSize()); notify(); } }
void EdProcessor::run()
{
    while (!threadShouldExit()) {
        { const auto r = fifo.read(fifo.getNumReady()); r.forEach([this](int i) { auto& n = notes[size_t(i)]; const int k = (n[0]&0xE0)==0xC0 ? 2 : 3; if (mo) mo->sendMessageNow(MidiMessage(n.data(),k)); }); }
        engine.tick(Time::getMillisecondCounterHiRes()); wait(1);
    }
}
void EdProcessor::note(int c, int k, int v)
{
    if (c<0 || c>15) return; const SpinLock::ScopedLockType l(noteLock); const auto w = fifo.write(1); w.forEach([&](int i) { notes[size_t(i)] = {uint8_t((v ? 0x90 : 0x80)|c),uint8_t(k&127),uint8_t(v&127)}; });
}
void EdProcessor::processBlock(AudioBuffer<float>& a, MidiBuffer& midi)
{
    a.clear(); const int c = engine.channel(engine.part()); if (midi.isEmpty()) return;
    if (c<16 && engine.canSend) { const SpinLock::ScopedTryLockType l(noteLock); if (l.isLocked()) for (const auto m : midi) if (m.numBytes>=2 && m.numBytes<=3 && m.data[0]<0xF0) { const auto w = fifo.write(1); w.forEach([&](int i) { notes[size_t(i)] = {uint8_t((m.data[0]&0xF0)|c),m.data[1],m.numBytes>2 ? m.data[2] : uint8_t(0)}; }); } }
    midi.clear();
}
void EdProcessor::remember() { const int q = engine.part(); if (!engine.tones[size_t(q)].valid && !engine.timbres[size_t(q)].valid) return; undo.push_back({q,engine.tones[size_t(q)].valid,engine.toneData(q)}); if (undo.size()>50) undo.erase(undo.begin()); }
bool EdProcessor::undoLast()
{
    if (undo.empty()) return false; const auto u = undo.back(); undo.pop_back(); engine.setPart(u.part); auto& t = engine.tones[size_t(u.part)];
    if (u.valid) { engine.setToneData(u.part,u.tone.data()); t.valid = true; } else { t.valid = false; engine.timbres[size_t(u.part)].synced = false; } return true;      // never read: let the D-110 load its own tone again
}
bool EdProcessor::random(int mode, uint32_t seed)
{
    auto& t = engine.tones[size_t(engine.part())]; if (!t.valid && mode != Engine::RandomAll) return false; remember();
    if (!t.valid) { for (int i=0;i<kTone;i++) t.set(i,0); t.synced = false; } engine.randomise(Engine::RandomMode(mode),seed); t.valid = true; return true;
}
void EdProcessor::getStateInformation(MemoryBlock& m)
{
    XmlElement x("D110EDITOR"); x.setAttribute("version",ED_VERSION); x.setAttribute("part",engine.part()); x.setAttribute("patch",patchIx); x.setAttribute("file",fileName);
    auto put = [&](const String& n, d110::Block& b) { if (!b.valid) return; std::vector<uint8_t> d(size_t(b.len)); for (int i=0;i<b.len;i++) d[size_t(i)] = uint8_t(b.get(i)); x.setAttribute(n,Base64::toBase64(d.data(),d.size())); };
    put("system",engine.sys); put("rhythm",engine.rhythm); for (int q=0;q<9;q++) put("timbre" + String(q),engine.timbres[size_t(q)]); for (int q=0;q<8;q++) put("tone" + String(q),engine.tones[size_t(q)]);
    const auto s = engine.saveSysex(); if (!s.empty()) { MemoryOutputStream z; { GZIPCompressorOutputStream g(z); g.write(s.data(),s.size()); } x.setAttribute("memory",Base64::toBase64(z.getData(),z.getDataSize())); x.setAttribute("fromfile",engine.library().fromFile); } copyXmlToBinary(x,m);
}
void EdProcessor::setStateInformation(const void* data, int n)
{
    auto x = getXmlFromBinary(data,n); if (!x || !x->hasTagName("D110EDITOR")) return; engine.hold = true; engine.cancel(); undo.clear(); bool any = false;
    auto dec = [&](const String& a) { MemoryBlock b; MemoryOutputStream o(b,false); if (x->hasAttribute(a)) Base64::convertFromBase64(o,x->getStringAttribute(a)); o.flush(); return b; };
    auto got = [&](const String& a, d110::Block& b) { const auto d = dec(a); if (int(d.getSize()) != b.len) return; for (int i=0;i<b.len;i++) b.set(i,uint8_t(d[i])&127); b.synced = false; b.valid = true; any = true; };
    if (const auto z = dec("memory"); z.getSize()) { MemoryInputStream in(z,false); GZIPDecompressorInputStream g(in); MemoryBlock s; g.readIntoMemoryBlock(s); Engine tmp; tmp.openSysex(static_cast<const uint8_t*>(s.getData()),s.getSize()); auto l = tmp.library(); l.fromFile = x->getBoolAttribute("fromfile"); engine.setLibrary(l); }
    got("system",engine.sys); got("rhythm",engine.rhythm); for (int q=0;q<9;q++) got("timbre" + String(q),engine.timbres[size_t(q)]); for (int q=0;q<8;q++) { got("tone" + String(q),engine.tones[size_t(q)]); }
    engine.setPart(x->getIntAttribute("part")); patchIx = x->getIntAttribute("patch",-1); fileName = x->getStringAttribute("file"); if (any) ask = true; else engine.hold = false;
}
AudioProcessorEditor* EdProcessor::createEditor() { return new EdEditor(*this); }
AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new EdProcessor(); }
