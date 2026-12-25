#include "Pages.h"
using namespace juce;
static const Colour kBlue(0xff4db4f0), kValue(0xff6cc2f5), kWhite(0xfff2f4f5), kInk(0xff17200a);
static const char* kN[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
static String nn(int n) { return String(kN[n%12]) + String(n/12-1); }
static String two(int n) { return String(n).paddedLeft('0',2); }
static String signedText(int v) { return (v>0 ? "+" : "") + String(v); }
static String panText(int v) { return v<7 ? String(7-v) + ">" : v>7 ? "<" + String(v-7) : String("><"); }
static String outText(int v) { return v<2 ? String("MIX") : String(v-1); }

static void chevron(Graphics& g, float x, float y, float s = 5.f) { Path q; q.startNewSubPath(x-s,y-s*.6f); q.lineTo(x,y+s*.6f); q.lineTo(x+s,y-s*.6f); g.setColour(kInk); g.strokePath(q,PathStrokeType(s>4 ? 2.4f : 1.6f)); }

void ValueBox::paint(Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const float a = isEnabled() ? 1.f : .35f; g.setColour(Colour(0xff0a0b0b)); g.fillRoundedRectangle(r,3); g.setColour(Colour(0xff6b7073).withAlpha(a)); g.drawRoundedRectangle(r.reduced(.5f),3,1); if (!isEnabled()) return;
    g.setColour(kValue); g.setFont(look->text(16.f)); g.drawText(show(get()),r,Justification::centred);
}
void ValueBox::mouseDown(const MouseEvent&) { start = get(); moved = false; }
void ValueBox::mouseDrag(const MouseEvent& m) { if (!isEnabled()) return; const int d = -m.getDistanceFromDragStartY(); if (std::abs(d)>3) moved = true; if (moved) set(jlimit(0,max,start + roundToInt(float(d)*jmax(.12f,float(max)/200.f)))); }
void ValueBox::mouseUp(const MouseEvent&) { if (moved || !isEnabled()) return; PopupMenu m; m.setLookAndFeel(&getLookAndFeel()); for (int i=0;i<=max;i++) m.addItem(i+1,show(i),true,i==get()); Component::SafePointer<ValueBox> s(this); m.showMenuAsync(PopupMenu::Options().withTargetComponent(this).withMinimumNumColumns(max>100 ? 8 : max>30 ? 4 : 1).withItemThatMustBeVisible(get()+1),[s](int r) { if (r>0 && s) s->set(r-1); }); }
void ValueBox::mouseWheelMove(const MouseEvent&, const MouseWheelDetails& w) { if (isEnabled() && w.deltaY != 0) set(jlimit(0,max,get() + (w.deltaY>0 ? 1 : -1))); }
void LevelBar::paint(Graphics& g) { auto r = getLocalBounds().toFloat().withSizeKeepingCentre(float(getWidth()),12); g.setColour(Colour(0xff050505)); g.fillRoundedRectangle(r,3); if (isEnabled()) { g.setColour(kBlue); g.fillRect(r.reduced(1).withWidth((r.getWidth()-2)*float(get())/100.f)); } g.setColour(Colour(0xff6b7073).withAlpha(isEnabled() ? 1.f : .35f)); g.drawRoundedRectangle(r.reduced(.5f),3,1); }
void LevelBar::mouseDrag(const MouseEvent& m) { if (isEnabled()) set(jlimit(0,100,roundToInt(m.position.x*100.f/float(getWidth())))); }
Rows::Rows() { setModel(this); setRowHeight(32); setColour(ListBox::backgroundColourId,Colours::transparentBlack); getViewport()->setScrollBarThickness(10); }
void Rows::mark(int r) { updateContent(); if (r != marked) { marked = r; if (r>=0 && isVisible()) scrollToEnsureRowIsOnscreen(r); } }
void Rows::paintListBoxItem(int r, Graphics& g, int w, int h, bool)
{
    const bool on = r==marked; if (on) { g.setColour(kBlue); g.fillRoundedRectangle(0,0,float(w)-2,float(h),3); } StringArray c; cells(r,c); g.setColour(on ? Colour(0xff081019) : kWhite); g.setFont(look->text(16.f));
    for (int i=0;i<jmin(c.size(),int(columns.size()));i++) { const auto k = columns[size_t(i)]; if (k.second) g.drawText(c[i],k.first-80,0,80,h,Justification::centredRight); else g.drawText(c[i],k.first,0,w-k.first-10,h,Justification::centredLeft); }
}
void Page::button(TextButton& b, const String& t, int arrow, std::function<void()> f) { b.setButtonText(t); b.getProperties().set("arrow",arrow); b.onClick = std::move(f); b.setWantsKeyboardFocus(false); addAndMakeVisible(b); }
void Page::knob(Slider& s, const String& n, int max, std::function<void(int)> f) { s.setSliderStyle(Slider::RotaryHorizontalVerticalDrag); s.setTextBoxStyle(Slider::NoTextBox,true,0,0); s.setRange(0,max,1); s.setTitle(n); s.setName(n); s.setWantsKeyboardFocus(false); auto* q = &s; s.onValueChange = [f,q]{ f(int(q->getValue())); }; addAndMakeVisible(s); }
void Page::heading(Graphics& g, const String& t, Rectangle<int> w) const { Look::well(g,w.toFloat()); g.setColour(kBlue); g.setFont(look.wideFont(19.f)); g.drawText(t,w.reduced(14,11).withHeight(22),Justification::centredLeft); }
void Page::knobText(Graphics& g, Slider& s, const String& v) const { const auto c = s.getBounds().toFloat().getCentre(); const float a = s.isEnabled() ? 1.f : .45f; g.setColour(kWhite.withAlpha(a)); g.setFont(look.text(14.5f)); g.drawText(s.getName(),Rectangle<float>(110,17).withCentre({c.x,c.y-35}),Justification::centred); g.setColour(kValue.withAlpha(a)); g.setFont(look.text(15.5f)); g.drawText(s.isEnabled() ? v : String("-"),Rectangle<float>(90,17).withCentre({c.x,c.y+35}),Justification::centred); }

// ------------------------------------------------------------------ parts
struct PartCol { int x, w, offset, max; const char* name; };
static const PartCol kCols[10] = {{449,56,9,14,"Pan"},{523,66,2,48,"Key shift"},{606,62,3,100,"Fine"},{686,54,4,24,"Bend"},{758,70,5,3,"Assign"},{845,62,6,7,"Output"},{925,62,10,127,"Low key"},{1005,62,11,127,"High key"},{1084,60,-1,16,"Channel"},{1162,64,-2,32,"Reserve"}};
static String partText(int c, int v) { switch (c) { case 0: return panText(v); case 1: return signedText(v-24); case 2: return signedText(v-50); case 4: return "Poly " + String(v+1); case 5: return outText(v); case 6: case 7: return nn(v); case 8: return v>15 ? String("Off") : String(v+1); default: return String(v); } }
PartsPage::PartsPage(EdProcessor& a, Look& b, Host& h) : Page(a,b,h)
{
    button(pPrev,"",-1,[this]{ stepPatch(-1); }); button(pNext,"",1,[this]{ stepPatch(1); }); pPrev.setTitle("Previous patch"); pNext.setTitle("Next patch");
    type.addItemList({"Small room","Medium room","Medium hall","Large hall","Plate","Delay 1","Delay 2","Delay 3","Off"},1); type.setTitle("Reverb type"); type.onChange = [this]{ if (e.sys.valid && type.getSelectedId()>0) { e.sys.set(1,type.getSelectedId()-1); host.changed(); } }; addAndMakeVisible(type);
    knob(time,"Time",7,[this](int v){ e.sys.set(2,v); host.changed(); }); knob(level,"Level",7,[this](int v){ e.sys.set(3,v); host.changed(); }); knob(tune,"Master tune",127,[this](int v){ e.sys.set(0,v); host.changed(); });
    for (int q=0;q<9;q++) { auto& r = rows[q]; const String who = q<8 ? ", part " + String(q+1) : String(", rhythm part"); r.pick.getProperties().set("wide",true); button(r.pick,q<8 ? String(q+1) : String("R"),0,[this,q]{ if (q<8) { e.setPart(q); host.changed(); } }); r.pick.setTitle(q<8 ? "Part " + String(q+1) : String("Rhythm part"));
        auto step = [this,q](int d) { auto& t = e.timbres[size_t(q)]; if (!t.valid) return; const int x = ((t.get(0)&3)*64+t.get(1)+d+256)%256; e.selectTone(q,x>>6,x&63); p.clearUndo(); host.changed(); }; if (q<8) { button(r.prev,"",-1,[step]{ step(-1); }); button(r.next,"",1,[step]{ step(1); }); r.prev.setTitle("Previous tone" + who); r.next.setTitle("Next tone" + who); }
        r.level.get = [this,q]{ return e.timbres[size_t(q)].get(8); }; r.level.set = [this,q](int v){ e.timbres[size_t(q)].set(8,v); host.changed(); }; r.level.setTitle("Level" + who); addAndMakeVisible(r.level);
        for (int c=0;c<10;c++) { auto& b2 = r.box[c]; const int o = kCols[c].offset; b2.look = &look; b2.max = kCols[c].max; b2.setTitle(String(kCols[c].name) + who); b2.show = [c](int v){ return partText(c,v); }; if (o>=0) { b2.get = [this,q,o]{ return e.timbres[size_t(q)].get(o); }; b2.set = [this,q,o](int v){ e.timbres[size_t(q)].set(o,v); host.changed(); }; } else { const int s = (o==-1 ? 13 : 4)+q; b2.get = [this,s]{ return e.sys.get(s); }; b2.set = [this,s](int v){ e.sys.set(s,v); host.changed(); }; } if (q<8 || c>7) addAndMakeVisible(b2); } }
}
void PartsPage::stepPatch(int d)
{
    const auto l = e.library(); if (!l.count(2)) { host.say("Press GET ALL first"); return; } int i = p.patchIx; for (int k=0;k<64;k++) { i = i<0 ? (d>0 ? 0 : 63) : (i+d+64)%64; if (l.hasPatch[size_t(i)]) break; } if (e.loadPatch(i)) { p.patchIx = i; p.clearUndo(); host.changed(); }
}
PopupMenu PartsPage::toneList(Page& pg, int q, bool rename)
{
    PopupMenu m; m.setLookAndFeel(&pg.look); auto& e = pg.e; auto& t = e.timbres[size_t(q)]; const char* g[4] = {"Preset a","Preset b","Internal","Rhythm"};
    for (int i=0;i<256;i++) { const int k = i>>6, n = i&63; if (n%32==0) { if (i) m.addColumnBreak(); m.addSectionHeader(g[k]); } const auto nm = String(e.toneAt(k,n)); m.addItem(i+1,String::charToString(juce_wchar("abir"[k])) + two(n+1) + "  " + (nm.isEmpty() ? String("-") : nm),true,(t.get(0)&3)==k && t.get(1)==n); }
    if (rename) { m.addSeparator(); m.addItem(9000,"Rename this tone..."); } return m;
}
void PartsPage::toneMenu(Page& pg, int q, Component* target, bool rename)
{
    if (!pg.e.timbres[size_t(q)].valid) { pg.host.say("Press GET first"); return; } Component::SafePointer<Page> sp(&pg);
    toneList(pg,q,rename).showMenuAsync(PopupMenu::Options().withTargetComponent(target).withStandardItemHeight(22),[sp,q](int r) { if (r<=0 || !sp) return; if (r==9000) { sp->host.rename(false); return; } sp->e.selectTone(q,(r-1)>>6,(r-1)&63); sp->p.clearUndo(); sp->host.changed(); });
}
PopupMenu PartsPage::patchList()
{
    PopupMenu m; m.setLookAndFeel(&look); const auto l = e.library(); if (!l.count(2)) m.addItem(9001,"Press GET ALL on the MEMORY page to see the patches",false);
    else for (int i=0;i<64;i++) { if (i%16==0) { if (i) m.addColumnBreak(); m.addSectionHeader("Banks " + String(i/8+1) + "-" + String(i/8+2)); } auto nm = String(e.patchAt(i)); if (nm.startsWith("Patch  ")) { StringArray t; for (int q=0;q<8 && t.size()<2;q++) { const auto* z = l.patch[size_t(i)].data()+31+12*q; if (l.patch[size_t(i)][size_t(22+q)]<16) { const auto x = String(e.toneAt(z[0]&3,z[1]&63)); if (x.isNotEmpty()) t.addIfNotAlreadyThere(x); } } if (t.size()) nm = t.joinIntoString("+"); }      // factory names are only numbers
        m.addItem(i+1,"I-" + String(i/8+1) + String(i%8+1) + "  " + (nm.isEmpty() ? String("-") : nm),l.hasPatch[size_t(i)],i==p.patchIx); }
    m.addSeparator(); m.addItem(9000,"Rename this patch...",e.sys.valid); return m;
}
void PartsPage::choosePatch(int r) { if (r==9000) { host.rename(true); return; } if (r>0 && r<=64 && e.loadPatch(r-1)) { p.patchIx = r-1; p.clearUndo(); host.say("Patch loaded"); host.changed(); } }
void PartsPage::patchMenu(Component* target) { Component::SafePointer<PartsPage> s(this); patchList().showMenuAsync(PopupMenu::Options().withTargetComponent(target).withStandardItemHeight(22),[s](int r) { if (s) s->choosePatch(r); }); }
void PartsPage::mouseUp(const MouseEvent& m) { for (int q=0;q<8;q++) if (toneBox(q).contains(m.getPosition())) { toneMenu(*this,q,&rows[q].prev); return; } if (Rectangle<int>(86,48,338,70).contains(m.getPosition())) patchMenu(&pPrev); }
void PartsPage::resized()
{
    pPrev.setBounds(34,48,44,70); pNext.setBounds(432,48,44,70); type.setBounds(518,68,176,34); time.setBounds(0,0,50,50); time.setCentrePosition(772,75); level.setBounds(0,0,50,50); level.setCentrePosition(921,75); tune.setBounds(0,0,50,50); tune.setCentrePosition(1142,75);
    for (int q=0;q<9;q++) { auto& r = rows[q]; const int y = 186+q*50; r.pick.setBounds(34,y+3,52,40); r.prev.setBounds(104,y+3,26,40); r.next.setBounds(286,y+3,26,40); r.level.setBounds(329,y+7,78,32); for (int c=0;c<10;c++) r.box[c].setBounds(kCols[c].x+20,y+8,kCols[c].w,30); }
}
void PartsPage::refresh()
{
    const bool s = e.sys.valid, wet = s && e.sys.get(1)!=8; type.setEnabled(s); type.setSelectedId(s ? e.sys.get(1)+1 : 0,dontSendNotification); time.setEnabled(wet); level.setEnabled(wet); tune.setEnabled(s); time.setValue(e.sys.get(2),dontSendNotification); level.setValue(e.sys.get(3),dontSendNotification); tune.setValue(e.sys.get(0),dontSendNotification);
    for (int q=0;q<9;q++) { auto& r = rows[q]; const bool v = e.timbres[size_t(q)].valid; r.pick.setToggleState(q==e.part(),dontSendNotification); r.prev.setEnabled(v); r.next.setEnabled(v); r.level.setEnabled(v); for (int c=0;c<10;c++) r.box[c].setEnabled(c<8 ? v : s); } repaint();
}
void PartsPage::paint(Graphics& g)
{
    heading(g,"PATCH",{20,0,470,130}); heading(g,"REVERB",{504,0,506,130}); heading(g,"TUNING",{1024,0,236,130}); g.setColour(kWhite); g.setFont(look.text(15.f)); g.drawText(p.patchIx>=0 ? "Bank " + String(p.patchIx/8+1) + ", number " + String(p.patchIx%8+1) : String(),34,11,442,22,Justification::centredRight); g.setFont(look.text(14.5f)); g.drawText("Type",518,46,100,17,Justification::centredLeft);
    { const Rectangle<float> r(86,48,338,70); Look::lcd(g,r,8,8); const float k = 3.15f; const Point<float> o { r.getCentreX()-48*k, r.getCentreY()-8*k }; g.setColour(Colour(0xff87a74c)); for (int i=0;i<16;i++) for (int y : {0,9}) g.fillRect(o.x+float(i*6)*k,o.y+float(y)*k,4.88f*k,7.2f*k); RectangleList<float> d; Look::dots(d,p.patchIx>=0 ? "I-" + String(p.patchIx/8+1) + String(p.patchIx%8+1) : String("Current patch"),0,0,o,k); Look::dots(d,String(e.patchName()),0,9,o,k); g.setColour(kInk); g.fillRectList(d); chevron(g,r.getRight()-20,r.getCentreY()+1); }
    knobText(g,time,String(e.sys.get(2)+1)); knobText(g,level,String(e.sys.get(3))); knobText(g,tune,String(427.5+e.sys.get(0)*30.1/127,1) + " Hz");
    Look::well(g,{20,144,1240,526}); g.setColour(kWhite); g.setFont(look.text(14.5f)); auto head = [&](const char* t, int x, int w) { g.drawText(t,x-15,156,w+30,26,Justification::centred); }; head("Part",34,52); head("Tone",104,208); head("Level",329,122); for (auto& c : kCols) head(c.name,c.x+20,c.w);
    for (int q=0;q<9;q++) { const auto b = toneBox(q).toFloat(); Look::lcd(g,b,4,4); RectangleList<float> d; const auto t = q<8 ? String(e.partTone(q)) : String("Rhythm keys"); const float k = 1.5f; Look::dots(d,t.substring(0,14),0,0,{b.getX()+8,b.getCentreY()-3.5f*k},k); g.setColour(kInk); g.fillRectList(d); if (q<8 && e.timbres[size_t(q)].valid) chevron(g,b.getRight()-9,b.getBottom()-9,3.f); const auto& r = rows[q]; g.setColour(kValue); g.setFont(look.text(16.f)); if (e.timbres[size_t(q)].valid) g.drawText(String(e.timbres[size_t(q)].get(8)),411,r.level.getY(),40,32,Justification::centredRight);
        for (int c=0;c<8 && q==8;c++) { g.setColour(Colour(0xff6b7073).withAlpha(.35f)); g.drawRoundedRectangle(rows[8].box[c].getBounds().toFloat().reduced(.5f),3,1); } }
    const int sum = e.sys.valid ? e.reserved() : 0; bool lost = false; for (int q=0;q<8;q++) lost |= e.timbres[size_t(q)].valid && e.timbres[size_t(q)].get(6)>5; lost &= e.sys.valid && e.sys.get(1)!=8;
    g.setFont(look.text(15.5f)); g.setColour(sum>32 ? Colour(0xffff8a7a) : kWhite); g.drawText(sum>32 ? "The D-110 has 32 voices. Reserve fewer." : lost ? "Outputs 5 and 6 only work when the reverb is off." : "",34,636,600,22,Justification::centredLeft); if (e.sys.valid) g.drawText("Voices reserved: " + String(sum) + " of 32",846,636,400,22,Justification::centredRight);
}

// ------------------------------------------------------------------ rhythm
static bool black(int n) { return String("010100101010")[n%12]=='1'; }
String RhythmPage::name(int t) const { const auto s = String(e.toneAt(t<64 ? 2 : 3,t&63)); return s.isEmpty() ? "Tone i" + two(t+1) : s; }
RhythmPage::RhythmPage(EdProcessor& a, Look& b, Host& h) : Page(a,b,h)
{
    for (auto* l : {&keys,&sounds}) { l->look = &look; addAndMakeVisible(l); } keys.columns = {{8,false},{60,false},{268,true},{308,true},{350,true}}; sounds.columns = {{8,false},{60,false}};
    keys.count = []{ return 85; }; keys.cells = [this](int r, StringArray& c) { c.add(nn(r+24)); if (!e.rhythm.valid) return; const int t = e.rhythm.get(r*4)&127; c.add(name(t)); if (t<127) { c.add(String(e.rhythm.get(r*4+1))); c.add(panText(e.rhythm.get(r*4+2))); c.add(outText(e.rhythm.get(r*4+3))); } }; keys.picked = [this](int r){ select(r); }; keys.opened = keys.picked;
    sounds.count = []{ return 64; }; sounds.cells = [this](int r, StringArray& c) { c.add((tab ? "r" : "i") + two(r+1)); c.add(name(r+tab*64)); }; sounds.picked = [this](int r){ put(0,r+tab*64); }; sounds.opened = sounds.picked;
    const char* gn[2] = {"Internal","Rhythm"}; for (int i=0;i<2;i++) button(group[i],gn[i],0,[this,i]{ tab = i; sounds.marked = -1; sounds.updateContent(); refresh(); }); button(playB,"PLAY",0,{}); playB.addMouseListener(this,false); button(mute,"MUTE KEY",0,[this]{ put(0,127); });
    knob(level,"Level",100,[this](int v){ put(1,v); }); knob(pan,"Pan",14,[this](int v){ put(2,v); }); knob(output,"Output",7,[this](int v){ put(3,v); });
}
void RhythmPage::put(int o, int v) { if (!e.rhythm.valid) return; e.rhythm.set(sel*4+o,v); host.changed(); }
void RhythmPage::select(int r) { sel = jlimit(0,84,r); if (e.rhythm.valid) tab = e.rhythm.get(sel*4)>63 ? 1 : 0; sounds.marked = -1; sounds.updateContent(); host.changed(); }
void RhythmPage::play(bool on) { const int c = e.sys.valid ? e.sys.get(21) : 9; if (sounding>=0) { p.note(c,sounding,0); sounding = -1; } if (on) { sounding = sel+24; p.note(c,sounding,100); } }
void RhythmPage::mouseDown(const MouseEvent& m) { if (m.eventComponent==&playB) { play(true); return; } for (int pass=0;pass<2;pass++) for (int n=24;n<=108;n++) if (black(n)==(pass==0) && keyBox(n).contains(m.position)) { select(n-24); play(true); return; } }
Rectangle<float> RhythmPage::keyBox(int n) const { int w = 0; for (int i=24;i<n;i++) if (!black(i)) w++; const float s = 1212.f/50; return black(n) ? Rectangle<float>(34+float(w)*s-7,528,14,78) : Rectangle<float>(34+float(w)*s,528,s-1,128); }
void RhythmPage::resized()
{
    keys.setBounds(34,64,372,424); sounds.setBounds(894,50,352,438); for (int i=0;i<2;i++) group[i].setBounds(i ? 1074 : 1162,12,84,28); playB.setBounds(448,444,197,44); mute.setBounds(655,444,197,44); int x = 515; for (auto* s : {&level,&pan,&output}) { s->setBounds(0,0,50,50); s->setCentrePosition(x,361); x += 135; }
}
void RhythmPage::refresh()
{
    const bool v = e.rhythm.valid; for (auto* s : {&level,&pan,&output}) s->setEnabled(v && val(0)<127); mute.setEnabled(v); level.setValue(val(1),dontSendNotification); pan.setValue(val(2),dontSendNotification); output.setValue(val(3),dontSendNotification); keys.mark(sel); sounds.mark(v && (val(0)>63)==(tab==1) ? val(0)&63 : -1); for (int i=0;i<2;i++) group[i].setToggleState(i==tab,dontSendNotification); keys.repaint(); sounds.repaint(); repaint();
}
void RhythmPage::paint(Graphics& g)
{
    heading(g,"KEYS",{20,0,400,500}); heading(g,"SELECTED KEY",{434,0,432,500}); heading(g,"SOUNDS",{880,0,380,500}); g.setColour(kWhite); g.setFont(look.text(14.5f)); g.drawText("Key",42,40,50,18,Justification::centredLeft); g.drawText("Sound",94,40,80,18,Justification::centredLeft); g.drawText("Level",242,40,60,18,Justification::centredRight); g.drawText("Pan",282,40,60,18,Justification::centredRight); g.drawText("Out",324,40,60,18,Justification::centredRight);
    const Rectangle<float> r(448,70,404,210); Look::lcd(g,r,10,10); { const int t = val(0)&127; const float k = 4.4f; const Point<float> o { r.getCentreX()-41*k, r.getCentreY()-13*k }; RectangleList<float> d; const auto key = nn(sel+24); for (int i=0;i<key.length();i++) Look::dots(d,key.substring(i,i+1),0,0,{o.x+float(i*12)*k,o.y},k*2); if (e.rhythm.valid) { Look::dots(d,(t<64 ? "i" : "r") + two((t&63)+1),64,4,o,k); Look::dots(d,name(t),0,19,o,k); } else Look::dots(d,"Not read yet",0,19,o,k); g.setColour(kInk); g.fillRectList(d); }
    knobText(g,level,String(val(1))); knobText(g,pan,panText(val(2))); knobText(g,output,outText(val(3)));
    Look::well(g,{20,514,1240,156}); for (int pass=0;pass<2;pass++) for (int n=24;n<=108;n++) if (black(n)==(pass==1)) { const bool off = e.rhythm.valid && e.rhythm.get((n-24)*4)==127; g.setColour(n-24==sel ? kBlue : pass ? Colour(off ? 0xff3b4043 : 0xff0b0c0d) : Colour(off ? 0xffa3aaad : 0xffeef1f2)); const auto b = keyBox(n); g.fillRoundedRectangle(b,2); g.setColour(Colours::black); g.drawRoundedRectangle(b,2,1); }
    g.setColour(Colour(0xff33383b)); g.setFont(look.text(12.5f)); for (int n=24;n<=108;n+=12) g.drawText(nn(n),keyBox(n).withTrimmedTop(106).withHeight(16),Justification::centred);
}

// ------------------------------------------------------------------ memory
static Rectangle<int> listWell(int i) { return {20+i*300,0,286,670}; }
String MemoryPage::slotName(int k, int i) const { return k==2 ? "i" + two(i+1) : "I-" + String(k==1 ? (i<64 ? "A" : "B") : "") + String((i&63)/8+1) + String(i%8+1); }
MemoryPage::MemoryPage(EdProcessor& a, Look& b, Host& h) : Page(a,b,h)
{
    for (int k=0;k<3;k++) { auto& l = lists[k]; l.look = &look; l.columns = {{8,false},{70,false}}; l.count = [k]{ return k==1 ? 128 : 64; }; l.cells = [this,k](int r, StringArray& c) { c.add(slotName(k,r)); const auto s = String(k==0 ? e.patchAt(r) : k==1 ? e.timbreAt(r) : e.libTone(r)); c.add(s.isEmpty() ? String("-") : s); }; l.picked = [this,k](int r){ which = k; at = r; host.changed(); }; l.opened = [this,k](int r){ which = k; at = r; load(); }; addAndMakeVisible(l); }
    for (auto* c : {&outBox,&inBox}) { c->setTextWhenNothingSelected("Choose"); c->setTextWhenNoChoicesAvailable("No MIDI ports found"); addAndMakeVisible(c); } outBox.setTitle("To the D-110"); inBox.setTitle("From the D-110");
    outBox.onChange = [this]{ const int i = outBox.getSelectedId()-2; const auto id = isPositiveAndBelow(i,outs.size()) ? outs[i].identifier : String(); if (id != p.outId) p.openPorts(id,p.inId); host.changed(); }; inBox.onChange = [this]{ const int i = inBox.getSelectedId()-2; const auto id = isPositiveAndBelow(i,ins.size()) ? ins[i].identifier : String(); if (id != p.inId) p.openPorts(p.outId,id); host.changed(); };
    unit.look = &look; unit.max = 31; unit.get = [this]{ return e.unit.load()-1; }; unit.show = [](int v){ return String(v+1); }; unit.set = [this](int v){ if (v+1 != e.unit) p.setUnit(v+1); host.changed(); }; unit.setTitle("Unit number"); addAndMakeVisible(unit);
    button(getAll,"GET ALL",0,[this]{ if (e.busy()) { e.cancel(); host.say("Stopped"); return; } if (!e.canReceive) { host.say("Choose both ports"); return; } p.ask = false; p.fileName = {}; p.patchIx = -1; e.getAll(); host.changed(); });
    button(sendAll,"SEND ALL",0,[this]{ const auto l = e.library(); if (!e.canSend) { host.say("Choose a MIDI port"); return; } if (l.empty()) { host.say("Nothing to send"); return; }
        StringArray w; if (l.count(2)) w.add(String(l.count(2)) + " patches"); if (l.count(1)) w.add(String(l.count(1)) + " timbres"); if (l.count(0)) w.add(String(l.count(0)) + " tones"); if (l.hasRhythm) w.add("the rhythm setup");
        host.ask("SEND ALL","This replaces " + w.joinIntoString(", ") + " in the D-110. It can't be undone.\n\nFirst turn Memory Protect off in the D-110's SYSTEM menu.",{{"SEND ALL",[this]{ e.sendAll(); host.changed(); }},{"CANCEL",{}}}); });
    button(open,"OPEN FILE",0,[this]{ host.openFile(); }); button(save,"SAVE FILE",0,[this]{ host.saveFile(); }); button(loadB,"LOAD",0,[this]{ load(); }); button(writeB,"WRITE HERE",0,[this]{ writeHere(which,at); }); ports();
}
void MemoryPage::ports()
{
    const auto o = MidiOutput::getAvailableDevices(), i = MidiInput::getAvailableDevices(); auto fill = [](ComboBox& c, Array<MidiDeviceInfo>& have, const Array<MidiDeviceInfo>& now, const String& id) { if (have != now || c.getNumItems()==0) { have = now; c.clear(dontSendNotification); c.addItem("None",1); for (int k=0;k<now.size();k++) c.addItem(now[k].name,k+2); } int s = 0; for (int k=0;k<now.size();k++) if (now[k].identifier==id) s = k+2; if (c.getSelectedId() != s) c.setSelectedId(s,dontSendNotification); }; fill(outBox,outs,o,p.outId); fill(inBox,ins,i,p.inId);
}
void MemoryPage::load() { const bool ok = which==0 ? e.loadPatch(at) : which==1 ? e.loadTimbre(at) : e.loadTone(at); if (!ok) { host.say("That slot is empty"); return; } if (which==0) p.patchIx = at; p.clearUndo(); host.say(which==0 ? String("Patch loaded") : "Loaded on part " + String(e.part()+1)); host.changed(); }
void MemoryPage::writeHere(int k, int i)
{
    const int q = e.part(); if (!e.canSend) { host.say("Choose a MIDI port"); return; } if (k==2 ? !e.tones[size_t(q)].valid : k==1 ? !e.timbres[size_t(q)].valid : !e.sys.valid) { host.say("Press GET first"); return; }
    const auto old = String(k==0 ? e.patchAt(i) : k==1 ? e.timbreAt(i) : e.libTone(i)), to = slotName(k,i); String what = k==0 ? "the patch \"" + String(e.patchName()) + "\"" : k==1 ? "the timbre on part " + String(q+1) : "the tone \"" + String(e.toneName(q)) + "\" from part " + String(q+1), note;
    if (k==0) { StringArray ed; for (int z=0;z<8;z++) if (e.toneEdited(z)) ed.add(String(z+1)); if (ed.size()) note = "\n\nA patch doesn't hold tone changes. Write the changed tones first: part " + ed.joinIntoString(", ") + "."; } else if (k==1 && e.toneEdited(q)) note = "\n\nA timbre doesn't hold tone changes. Write the tone first."; else if (k==2) note = "\n\nPart " + String(q+1) + " will then use " + to + ".";
    host.ask("WRITE","Store " + what + " in " + to + "?" + (e.library().fromFile || old.isEmpty() ? String(" It replaces what the D-110 has there now.") : " It replaces \"" + old + "\".") + note,{{"WRITE",[this,k,i,q]{ e.store(k==0 ? Engine::Patch : k==1 ? Engine::Timbre : Engine::Tone,q,i); if (k==0) p.patchIx = i; host.changed(); }},{"CANCEL",{}}});
}
void MemoryPage::resized()
{
    for (int k=0;k<3;k++) lists[k].setBounds(listWell(k).withTrimmedTop(42).withTrimmedBottom(12).reduced(14,0)); outBox.setBounds(934,66,312,36); inBox.setBounds(934,132,312,36); unit.setBounds(1184,198,62,30); getAll.setBounds(934,310,151,44); sendAll.setBounds(1095,310,151,44); open.setBounds(934,364,151,44); save.setBounds(1095,364,151,44); loadB.setBounds(934,614,151,44); writeB.setBounds(1095,614,151,44);
}
void MemoryPage::refresh() { getAll.setButtonText(e.busy() && e.progress()<.999f ? "STOP" : "GET ALL"); for (int k=0;k<3;k++) { lists[k].mark(k==which ? at : -1); lists[k].repaint(); } unit.repaint(); repaint(); }
void MemoryPage::paint(Graphics& g)
{
    const char* t[3] = {"PATCHES","TIMBRES","TONES"}; const int n[3] = {64,128,64}; for (int k=0;k<3;k++) { heading(g,t[k],listWell(k)); g.setColour(kWhite); g.setFont(look.text(15.f)); g.drawText(String(n[k]),listWell(k).reduced(14,11).withHeight(22),Justification::centredRight); }
    heading(g,"MIDI",{920,0,340,252}); heading(g,"ALL MEMORY",{920,266,340,254}); heading(g,"SELECTED",{920,534,340,136}); g.setColour(kWhite); g.setFont(look.text(14.5f)); g.drawText("To the D-110",934,44,300,18,Justification::centredLeft); g.drawText("From the D-110",934,110,300,18,Justification::centredLeft); g.setFont(look.text(15.5f)); g.drawText("Unit number",934,198,200,30,Justification::centredLeft);
    const auto l = e.library(); g.drawFittedText(l.empty() ? "GET ALL copies your D-110 here. Save it to a file before you send anything back. OPEN FILE loads .syx files." : l.fromFile ? "These lists show the file " + p.fileName + ". Nothing is in the D-110 until you press SEND ALL or WRITE." : "These lists show your D-110. Save them to a file to keep a copy.",934,420,312,84,Justification::topLeft,5); g.setFont(look.text(17.5f,true)); const auto nm = String(which==0 ? e.patchAt(at) : which==1 ? e.timbreAt(at) : e.libTone(at)); const char* w[3] = {"Patch ","Timbre ","Tone "}; g.drawText(w[which] + slotName(which,at) + (nm.isEmpty() ? String() : ": " + nm),934,576,312,26,Justification::centredLeft);
}
