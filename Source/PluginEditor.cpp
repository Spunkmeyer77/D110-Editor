#include "PluginEditor.h"
#include "BinaryData.h"
using namespace juce;
static constexpr int W = 1280, H = 800; static const Colour blue(0xff4db4f0), white(0xfff2f4f5);

Panel::Panel(EdProcessor& pr) : look(), edit(pr,look), parts(pr,look,*this), rhythm(pr,look,*this), memory(pr,look,*this), p(pr), e(pr.engine)
{
    metal = ImageCache::getFromMemory(BinaryData::metal_jpg,BinaryData::metal_jpgSize); setLookAndFeel(&look); setSize(W,H); auto add = [&](TextButton& b, const String& t, std::function<void()> f) { b.setButtonText(t); b.getProperties().set("arrow",0); b.onClick = std::move(f); b.setWantsKeyboardFocus(false); addAndMakeVisible(b); };
    logo.getProperties().set("clear",true); logo.setTitle("Open the Transistor Labs store"); logo.setMouseCursor(MouseCursor::PointingHandCursor); add(logo,"",[]{ URL("https://ticcoross.gumroad.com/").launchInDefaultBrowser(); }); logo.onStateChange = [this]{ repaint(0,0,270,110); };
    lcdB.getProperties().set("clear",true); add(lcdB,"",[this]{ if (naming) { finishNaming(true); return; } if (page==0) PartsPage::toneMenu(parts,e.part(),&lcdB,true); else if (page==1) parts.patchMenu(&lcdB); });
    const char* tn[4] = {"TONE","PARTS","RHYTHM","MEMORY"}; for (int i=0;i<4;i++) add(tabs[i],tn[i],[this,i]{ setPage(i); }); for (int i=0;i<8;i++) { add(partB[i],String(i+1),[this,i]{ e.setPart(i); refresh(); }); partB[i].setTitle("Part " + String(i+1)); }
    add(get,"GET",[this]{ if (!e.canReceive) { say(e.canSend ? "Needs both cables" : "Choose a MIDI port"); if (!e.canSend) setPage(3); return; } p.ask = false; p.clearUndo(); p.patchIx = -1; e.getCurrent(); refresh(); }); add(write,"WRITE",[this]{ writeMenu(); }); add(aboutB,"ABOUT",[this]{ showAbout(true); });
    addChildComponent(edit); addChildComponent(parts); addChildComponent(rhythm); addChildComponent(memory); edit.onPartial = [this](int l){ setLayer(l); }; edit.say = [this](const String& t){ say(t); }; edit.changed = [this]{ refresh(); };
    nameBox.setFont(look.text(20.f)); nameBox.setColour(TextEditor::backgroundColourId,Colour(0xff0a0b0b)); nameBox.setColour(TextEditor::textColourId,white); nameBox.setColour(TextEditor::outlineColourId,Colour(0xff6b7073)); nameBox.setColour(TextEditor::focusedOutlineColourId,blue); nameBox.setIndents(12,8); nameBox.setInputRestrictions(10); nameBox.onReturnKey = [this]{ finishNaming(true); }; nameBox.onEscapeKey = [this]{ finishNaming(false); }; nameBox.onFocusLost = [this]{ if (naming) finishNaming(true); }; addChildComponent(nameBox);
    cover.o = this; addChildComponent(cover); for (int i=0;i<2;i++) { answers[i].getProperties().set("arrow",0); answers[i].setWantsKeyboardFocus(false); answers[i].onClick = [this,i]{ press(i); }; cover.addAndMakeVisible(answers[i]); }
    setPage(e.canSend ? 0 : 3); startTimerHz(30);
}
Panel::~Panel() { setLookAndFeel(nullptr); }
void Panel::resized()
{
    logo.setBounds(14,22,244,70); lcdB.setBounds(270,20,410,76); for (int i=0;i<4;i++) tabs[i].setBounds(916+i*87,20,83,36); for (int i=0;i<8;i++) partB[i].setBounds(694+(i%4)*53,20+(i/4)*40,49,36); get.setBounds(916,60,83,36); write.setBounds(1003,60,83,36); aboutB.setBounds(1090,60,83,36);
    for (Component* c : {static_cast<Component*>(&edit),static_cast<Component*>(&parts),static_cast<Component*>(&rhythm),static_cast<Component*>(&memory)}) c->setBounds(0,110,W,690); nameBox.setBounds(290,38,370,40); cover.setBounds(0,0,W,H); answers[0].setBounds(456,520,176,46); answers[1].setBounds(648,520,176,46);
}
void Panel::setPage(int i) { page = i; edit.setVisible(i==0); parts.setVisible(i==1); rhythm.setVisible(i==2); memory.setVisible(i==3); refresh(); }
void Panel::refresh()
{
    for (int i=0;i<4;i++) tabs[i].setToggleState(i==page,dontSendNotification); for (int i=0;i<8;i++) { partB[i].setVisible(withParts()); partB[i].setToggleState(i==e.part(),dontSendNotification); } nameBox.setVisible(naming); lcdB.setVisible(page<2); lcdB.setTitle(page==0 ? "Choose a tone from a list" : "Choose a patch from a list"); for (auto& b : answers) b.setVisible(asking);
    if (page==0) edit.refresh(layer); else if (page==1) parts.refresh(); else if (page==2) rhythm.refresh(); else memory.refresh(); repaint();
}
void Panel::timerCallback()
{
    const auto m = e.takeMessage(); if (!m.empty()) say(m); if (ticks>0 && --ticks==0) repaint(0,0,W,110); if (++slow>=60) { slow = 0; p.checkPorts(); memory.ports(); }
    if (p.ask && !asking && !about) ask("SAVED SETTINGS",String("This project has its own D-110 settings. Send them to the D-110, or read what is in the D-110 now?") + "\n\nSending changes the sound you hear. It doesn't touch the D-110's memory.",{{"SEND",[this]{ p.answer(true); say("Sent to the D-110"); }},{"GET",[this]{ p.answer(false); }}});
    uint32_t h = 2166136261u; auto mix = [&](int v) { h = (h ^ uint32_t(v))*16777619u; }; auto blk = [&](const d110::Block& b) { mix(b.valid); for (int i=0;i<b.len;i++) mix(b.get(i)); }; if (page==1 || page==0) { blk(e.sys); for (auto& t : e.timbres) blk(t); for (auto& t : e.tones) blk(t); } if (page==2) blk(e.rhythm); mix(int(e.state())); mix(e.busy()); mix(roundToInt(e.progress()*100)); mix(e.part()); mix(int(p.canUndo())); if (page>=2) { const auto l = e.library(); for (int k=0;k<3;k++) mix(l.count(k)); mix(l.fromFile); } const String s(h); if (s != sig) { sig = s; refresh(); }
}
void Panel::rename(bool patch) { if (patch ? !e.sys.valid : !e.isOpen()) return; naming = true; namingPatch = patch; nameBox.setText(patch ? e.patchName() : e.toneName(e.part())); refresh(); nameBox.grabKeyboardFocus(); nameBox.selectAll(); }
void Panel::finishNaming(bool ok) { if (!naming) return; naming = false; if (ok) { const auto s = nameBox.getText().toStdString(); if (namingPatch) e.setPatchName(s); else e.setToneName(s); } refresh(); }
void Panel::mouseUp(const MouseEvent& m) { if (naming) { finishNaming(true); return; } ignoreUnused(m); }
void Panel::writeMenu()
{
    PopupMenu m; m.setLookAndFeel(&look); const char* n[3] = {"Patch","Timbre","Tone"}; for (int k=2;k>=0;k--) { PopupMenu s; for (int i=0;i<(k==1 ? 128 : 64);i++) { if (i && i%16==0) s.addColumnBreak(); const auto nm = String(k==0 ? e.patchAt(i) : k==1 ? e.timbreAt(i) : e.libTone(i)); s.addItem(k*1000+i+1,memory.slotName(k,i) + "  " + (nm.isEmpty() ? String("-") : nm)); } m.addSubMenu("Store " + String(n[k]).toLowerCase() + (k ? " of part " + String(e.part()+1) : String()) + " in the D-110",s); }
    m.addSeparator(); m.addItem(9000,"Save tone of part " + String(e.part()+1) + " to a file...",e.isOpen()); Component::SafePointer<Panel> sp(this); m.showMenuAsync(PopupMenu::Options().withTargetComponent(write),[sp](int r) { if (r<=0 || !sp) return; if (r==9000) sp->saveBytes(String(sp->e.toneName(sp->e.part())),sp->e.saveTone(sp->e.part())); else sp->memory.writeHere((r-1)/1000,(r-1)%1000); });
}
// ---- files
void Panel::saveBytes(const String& name, d110::Bytes b)
{
    if (b.empty()) { say("Nothing to save"); return; } chooser = std::make_unique<FileChooser>("Save",File::getSpecialLocation(File::userDocumentsDirectory).getChildFile(File::createLegalFileName(name.trim().isEmpty() ? String("D-110") : name.trim()) + ".syx"),"*.syx");
    chooser->launchAsync(FileBrowserComponent::saveMode|FileBrowserComponent::canSelectFiles|FileBrowserComponent::warnAboutOverwriting,[this,b](const FileChooser& c) { auto f = c.getResult(); if (f==File()) return; if (!f.hasFileExtension("syx")) f = f.withFileExtension("syx"); say(f.replaceWithData(b.data(),b.size()) ? "File saved" : "Could not save"); });
}
void Panel::saveFile() { saveBytes(p.fileName.isNotEmpty() ? p.fileName.upToLastOccurrenceOf(".",false,false) + " copy" : String("My D-110"),e.saveSysex()); }
void Panel::openFile() { chooser = std::make_unique<FileChooser>("Open a D-110 file",File::getSpecialLocation(File::userDocumentsDirectory),"*.syx"); chooser->launchAsync(FileBrowserComponent::openMode|FileBrowserComponent::canSelectFiles,[this](const FileChooser& c) { if (c.getResult() != File()) open(c.getResult()); }); }
bool Panel::open(const File& f)
{
    MemoryBlock m; if (f.getSize()>4000000 || !f.loadFileAsData(m)) { say("Could not open it"); return false; } p.remember(); const auto i = e.openSysex(static_cast<const uint8_t*>(m.getData()),m.getSize());
    if (!i.any()) { say("No D-110 sounds in it"); return false; } if (i.singleTone) { say("Loaded on part " + String(e.part()+1)); setPage(0); return true; }
    p.fileName = f.getFileName(); p.patchIx = -1; setPage(3); memory.choose(i.patches ? 0 : i.tones ? 2 : 1,0); say("File opened"); refresh(); return true;
}
void Panel::filesDropped(const StringArray& f, int, int) { for (auto& s : f) if (s.endsWithIgnoreCase(".syx")) { open(File(s)); return; } }
// ---- questions and About
void Panel::ask(const String& t, const String& x, std::vector<std::pair<String,std::function<void()>>> a) { about = false; asking = true; title = t; text = x; actions.clear(); for (size_t i=0;i<2;i++) { answers[i].setButtonText(i<a.size() ? a[i].first : String()); actions.push_back(i<a.size() ? a[i].second : nullptr); } cover.setVisible(true); cover.toFront(false); refresh(); }
void Panel::press(int i) { if (!asking) return; asking = false; cover.setVisible(false); auto f = actions[size_t(i)]; if (f) f(); refresh(); }
void Panel::Cover::mouseUp(const MouseEvent& m) { if (o->asking) return; if (Rectangle<int>(430,452,420,34).contains(m.getPosition())) URL("https://ticcoross.gumroad.com/").launchInDefaultBrowser(); else o->showAbout(false); }
void Panel::paintCover(Graphics& g)
{
    g.setColour(Colours::black.withAlpha(.72f)); g.fillAll(); const Rectangle<float> r(390,210,500,380); { Graphics::ScopedSaveState st(g); g.reduceClipRegion(r.toNearestInt()); g.setOpacity(1.f); g.drawImage(metal,getLocalBounds().toFloat()); } g.setColour(Colour(0xff5c6063)); g.drawRoundedRectangle(r,5,1.5f); auto line = [&](const String& t, float y, float h) { g.drawText(t,r.withHeight(h).translated(0,y),Justification::centred); };
    if (asking) { g.setColour(blue); g.setFont(look.wideFont(30.f)); line(title,26,40); g.setColour(white); g.setFont(look.text(18.f)); AttributedString a; a.setJustification(Justification::centred); a.setLineSpacing(4); a.append(text,look.text(18.f),white); a.draw(g,{426,286,428,220}); return; }
    g.setColour(blue); g.setFont(look.wideFont(42.f)); line("D110 EDITOR",28,60); g.setColour(white); g.setFont(look.text(18.f,true)); line("Version " ED_VERSION,94,24); g.setFont(look.text(18.f)); line("Transistor Labs",122,24); g.setFont(look.text(16.f)); g.drawFittedText("Edits a real Roland D-110 over MIDI.\nD-110 and Roland are trademarks of Roland Corporation.\nThis editor is not made or approved by Roland.",Rectangle<int>(420,366,440,76),Justification::centred,4);
    g.setColour(blue); g.setFont(look.text(19.f,true)); line("ticcoross.gumroad.com",242,34); g.setColour(white); g.setFont(look.text(16.f)); line("ticcoross@gmail.com",280,24); g.setColour(Colour(0xffc3c8cb)); line("Click anywhere to close",336,24);
}
void Panel::paint(Graphics& g)
{
    g.drawImage(metal,getLocalBounds().toFloat()); g.setColour(logo.isOver() ? Colour(0xff8fd2fa) : white); g.setFont(look.text(17.f,true)); g.drawText("Transistor Labs",20,28,236,20,Justification::centredLeft); g.setColour(blue); g.setFont(look.wideFont(30.f)); g.drawText("D110 EDITOR",19,52,240,40,Justification::centredLeft);
    { const int cols = withParts() ? 20 : 31; const Rectangle<float> r(270,20,withParts() ? 410.f : 632.f,76); Look::lcd(g,r,8,8); const float k = withParts() ? 3.16f : 3.25f; const Point<float> o { r.getCentreX()-float(cols*6-1)*k/2, r.getCentreY()-8*k };
      if (!naming) { g.setColour(Colour(0xff87a74c)); for (int i=0;i<cols;i++) for (int y : {0,9}) g.fillRect(o.x+float(i*6)*k,o.y+float(y)*k,4.88f*k,7.2f*k); String a, b; const int q = e.part(), key = rhythm.key();
        if (page==0) { a = "Part " + String(q+1) + ": " + String(e.toneName(q)); b = String(e.partTone(q)).upToFirstOccurrenceOf(" ",false,false) + " " + String::charToString(juce_wchar('A'+layer)) + ": " + String(e.waveName(e.layerWave(layer))); if (!e.timbres[size_t(q)].valid) b = String::charToString(juce_wchar('A'+layer)) + ": " + String(e.waveName(e.layerWave(layer))); }
        else if (page==1) { a = (p.patchIx>=0 ? "I-" + String(p.patchIx/8+1) + String(p.patchIx%8+1) + " " : String("Patch: ")) + String(e.patchName()); b = "Part " + String(q+1) + ": " + String(e.toneName(q)); }
        else if (page==2) { const int t = e.rhythm.get(key*4); a = "Rhythm key " + MidiMessage::getMidiNoteName(key+24,true,true,4); b = String(e.toneAt(t<64 ? 2 : 3,t&63)); } else { a = p.fileName.isNotEmpty() ? "File: " + p.fileName : String("D-110 memory"); b = "Slot " + memory.slotName(memory.kind(),memory.slot()); }
        const auto st = e.state(); if (page==0 ? !e.isOpen() : page==1 ? !e.sys.valid : page==2 ? !e.rhythm.valid : false) { a = st==Engine::NoPorts ? "No MIDI port chosen" : "Nothing read yet"; b = st==Engine::NoPorts ? "Open the MEMORY page" : st==Engine::SendOnly ? (page==0 ? "RANDOM still works" : "Load a patch file") : "Press GET"; }
        if (ticks>0) b = message; else if (e.busy()) b = "Working " + String(roundToInt(e.progress()*100)) + "%"; RectangleList<float> d; Look::dots(d,a.substring(0,cols),0,0,o,k); Look::dots(d,b.substring(0,cols),0,9,o,k); g.setColour(Colour(0xff17200a)); g.fillRectList(d); } }
    { static const char* n[5] = {"No MIDI","Send only","Ready","Online","No answer"}; const int s = int(e.state()); g.setColour(white); g.setFont(look.text(14.5f)); const float w = GlyphArrangement::getStringWidth(look.text(14.5f),n[s]); g.drawText(n[s],1176,61,84,17,Justification::centredRight); g.drawText("v" ED_VERSION,1176,78,84,17,Justification::centredRight); g.setColour(s==3 ? blue : s==4 ? Colour(0xffff8a7a) : Colour(0xff8a8f92)); g.fillEllipse(1260-w-15,65,9,9); }
}
void Panel::paintOverChildren(Graphics& g)
{
    if (page<2 && !naming && !cover.isVisible() && (page==0 ? e.timbres[size_t(e.part())].valid.load() : e.anyValid())) { Path q; const float ax = 660.f, ay = 58; q.startNewSubPath(ax-5,ay-3); q.lineTo(ax,ay+3); q.lineTo(ax+5,ay-3); g.setColour(Colour(0xff17200a)); g.strokePath(q,PathStrokeType(2.4f)); }
    if (page!=0 || cover.isVisible()) return; const bool open = e.isOpen();
    for (int l=0;l<4;l++) { const Rectangle<float> r(20.f+142.f*float(l),110,134,84); const bool sel = l==layer, on = open && e.layerOn(l); g.setColour(sel ? blue : Colour(0xff050505)); g.drawRoundedRectangle(r.reduced(1),3,2); g.setFont(look.wideFont(26.f)); g.setColour(sel ? blue : white); g.drawText(String::charToString(juce_wchar('A'+l)),r.withTrimmedLeft(12).withHeight(38).translated(0,3),Justification::centredLeft); if (!open) continue;
        g.setColour(white.withAlpha(on ? 1.f : .5f)); g.setFont(look.text(16.f,true)); g.drawText(e.waveName(e.layerWave(l)),r.withTrimmedLeft(12).withTrimmedTop(50).withHeight(22),Justification::centredLeft); const auto led = Rectangle<float>(12,12).withCentre({r.getRight()-17,r.getY()+21}); g.setColour(on ? blue : Colour(0xff2a2d2f)); g.fillEllipse(led); g.setColour(Colours::black); g.drawEllipse(led,1); g.setColour(white); g.setFont(look.text(13.f)); g.drawText(on ? "ON" : "OFF",Rectangle<float>(led.getX()-36,led.getY()-2,30,16),Justification::centredRight); }
}
EdEditor::EdEditor(EdProcessor& p) : AudioProcessorEditor(p), panel(p) { addAndMakeVisible(panel); setResizable(true,true); getConstrainer()->setFixedAspectRatio(double(W)/H); setResizeLimits(800,500,2560,1600); setSize(1120,700); }
void EdEditor::resized() { panel.setTransform(AffineTransform::scale(float(getWidth())/W,float(getHeight())/H)); panel.setBounds(0,0,W,H); }
