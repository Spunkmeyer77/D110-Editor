#include "Look.h"
#include "BinaryData.h"
#include "DotFont.h"
using namespace juce;

Look::Look()
{
    wide = Typeface::createSystemTypefaceFor(BinaryData::MichromaRegular_ttf, BinaryData::MichromaRegular_ttfSize); sans = Typeface::createSystemTypefaceFor(BinaryData::LiberationSansRegular_ttf, BinaryData::LiberationSansRegular_ttfSize); bold = Typeface::createSystemTypefaceFor(BinaryData::LiberationSansBold_ttf, BinaryData::LiberationSansBold_ttfSize);
    setDefaultSansSerifTypeface(sans);
    setColour(PopupMenu::backgroundColourId, Colour(0xff141516)); setColour(PopupMenu::textColourId, Colour(0xfff2f4f5)); setColour(PopupMenu::highlightedBackgroundColourId, Colour(0xff4db4f0)); setColour(PopupMenu::highlightedTextColourId, Colour(0xff06121a)); setColour(ComboBox::textColourId, Colour(0xfff2f4f5));
}
void Look::drawButtonBackground(Graphics& g, Button& b, const Colour&, bool over, bool down)
{
    if (b.getProperties()["clear"]) return;
    auto r = b.getLocalBounds().toFloat().reduced(1.f); ColourGradient c(Colour(down ? 0xff202224 : over ? 0xff484b4e : 0xff3a3c3f), 0, r.getY(), Colour(0xff0c0d0e), 0, r.getBottom(), false); c.addColour(0.45, Colour(0xff17181a));
    g.setColour(Colours::black); g.fillRoundedRectangle(b.getLocalBounds().toFloat(), 3.5f); g.setGradientFill(c); g.fillRoundedRectangle(r, 3.f); g.setColour(Colours::white.withAlpha(.22f)); g.fillRect(r.getX()+2, r.getY(), r.getWidth()-4, 1.f);
}
void Look::drawButtonText(Graphics& g, TextButton& b, bool, bool)
{
    if (b.getProperties()["clear"] || b.getProperties()["blank"]) return;
    if (b.getProperties()["wide"]) { const bool on2 = b.getToggleState(); auto r3 = b.getLocalBounds().toFloat(); g.setColour(on2 ? Colour(0xff4db4f0) : Colour(0xfff2f4f5)); g.setFont(wideFont(21.f)); g.drawText(b.getButtonText(),r3,Justification::centred); if (on2) g.drawRoundedRectangle(r3.reduced(1),3,2); return; }
    if (b.getProperties()["down"]) { const auto c = b.getLocalBounds().toFloat().getCentre(); Path q; q.startNewSubPath(c.x-4,c.y-2.5f); q.lineTo(c.x,c.y+2.5f); q.lineTo(c.x+4,c.y-2.5f); g.setColour(Colour(0xfff2f4f5)); g.strokePath(q,PathStrokeType(2.f)); return; }
    if (b.getProperties()["two"]) { auto r2 = b.getLocalBounds().toFloat(); g.setFont(text(13.f)); g.setColour(Colour(0xfff2f4f5)); g.drawText(b.getButtonText().upToFirstOccurrenceOf("|",false,false),r2.withTrimmedBottom(r2.getHeight()/2).translated(0,2),Justification::centredBottom); g.setColour(Colour(0xff6cc2f5)); g.setFont(text(15.f)); g.drawText(b.getButtonText().fromFirstOccurrenceOf("|",false,false),r2.withTrimmedTop(r2.getHeight()/2).translated(0,2),Justification::centredTop); return; }
    const int kind = b.getProperties()["arrow"]; auto r = b.getLocalBounds().toFloat(); const bool on = b.getToggleState(), tabby = b.getProperties()["tab"]; const Colour fg = on ? Colour(0xff8fd2fa) : Colour(0xfff2f4f5).withAlpha(b.isEnabled() ? 1.f : .4f);
    auto f = text(b.getWidth() < 64 ? 13.f : b.getWidth() < 78 ? 14.f : 15.f); g.setFont(f); const float tw = b.getButtonText().isEmpty() ? 0.f : GlyphArrangement::getStringWidth(f, b.getButtonText()); g.setColour(fg);
    if (tabby) { g.drawText(b.getButtonText(), r.withTrimmedBottom(8), Justification::centred); g.setColour(on ? Colour(0xff4db4f0) : Colour(0xff3a3d40)); g.fillRect(Rectangle<float>(34,3).withCentre({r.getCentreX(), r.getBottom()-9})); return; }
    const float aw = kind ? 8.f : 0.f, gap = kind && tw > 0 ? 12.f : 0.f; float x = r.getCentreX() - (tw+aw+gap)/2 - (b.getProperties()["menu"] ? 10.f : 0.f);
    auto arrow = [&](float ax, bool left) { Path q; const float cy = r.getCentreY(); q.startNewSubPath(ax + (left ? aw : 0), cy-6); q.lineTo(ax + (left ? 0 : aw), cy); q.lineTo(ax + (left ? aw : 0), cy+6); g.strokePath(q, PathStrokeType(2.2f)); };
    if (kind < 0) { arrow(x, true); x += aw+gap; } if (tw > 0) g.drawText(b.getButtonText(), Rectangle<float>(x, r.getY(), tw+2, r.getHeight()), Justification::centredLeft); if (kind > 0) arrow(x+tw+gap, false); if (b.getProperties()["menu"]) { Path q; const float ax = x+tw+16, cy = r.getCentreY(); q.startNewSubPath(ax-4.5f,cy-2.5f); q.lineTo(ax,cy+2.5f); q.lineTo(ax+4.5f,cy-2.5f); g.strokePath(q,PathStrokeType(2.f)); }
}
void Look::drawRotarySlider(Graphics& g, int x, int y, int w, int h, float pos, float, float, Slider& s)
{
    const auto c = Rectangle<int>(x,y,w,h).toFloat().getCentre(); const bool big = s.getProperties()["big"]; const float k = jmin(w,h)/ (big ? 170.f : 60.f); const float alpha = s.isEnabled() ? 1.f : .35f; g.setOpacity(1.f);
    auto disc = [&](float r) { return Rectangle<float>(2*r*k,2*r*k).withCentre(c); }; auto at = [&](float a, float r) { return c + Point<float>(std::sin(a)*r*k, -std::cos(a)*r*k); };
    const float a0 = -2.3562f, a = a0 + pos*4.7124f; const int nt = big ? 6 : 11;
    for (int i=0;i<nt;i++) { const float t = a0 + 4.7124f*float(i)/float(nt-1); const bool lit = big && i <= roundToInt(s.getValue()); g.setColour((big ? (lit ? Colour(0xff4db4f0) : Colour(0xff8a8f92)) : Colour(0xffe6e9ea)).withAlpha(alpha)); g.drawLine({at(t, big?64.f:23.f), at(t, big?79.f:27.5f)}, (big?4.f:1.5f)*k); }
    const float R = big ? 58.f : 20.f; g.setColour(Colour(0xff050505)); g.fillEllipse(disc(R)); g.setColour(Colour(0xff1b1c1e)); g.fillEllipse(disc(R*.95f)); g.setColour(Colour(0xff45494c).withAlpha(alpha));
    const int ribs = big ? 52 : 28; for (int i=0;i<ribs;i++) { const float t = a + MathConstants<float>::twoPi*float(i)/float(ribs); g.drawLine({at(t,R*.86f), at(t,R*.97f)}, (big?2.8f:1.6f)*k); }
    auto top = disc(R*.8f); ColourGradient m(Colour(0xff4a4d50), top.getX()+top.getWidth()*.4f, top.getY()+top.getHeight()*.3f, Colour(0xff0b0c0c), top.getX()+top.getWidth()*.4f, top.getY()+top.getHeight()*1.12f, true); m.addColour(.55, Colour(0xff1f2022)); g.setGradientFill(m); g.fillEllipse(top);
    g.setColour(Colours::white.withAlpha(alpha)); Path q; q.startNewSubPath(at(a,R*.4f)); q.lineTo(at(a,R*.74f)); g.strokePath(q, PathStrokeType((big?6.f:3.f)*k, PathStrokeType::curved, PathStrokeType::rounded));
}
void Look::drawComboBox(Graphics& g, int w, int h, bool, int, int, int, int, ComboBox&)
{
    Rectangle<float> r(.5f,.5f,float(w)-1,float(h)-1); g.setColour(Colour(0xff0a0b0b)); g.fillRoundedRectangle(r,3); g.setColour(Colour(0xff6b7073)); g.drawRoundedRectangle(r,3,1);
    Path q; const float x = float(w)-16, y = float(h)/2; q.startNewSubPath(x-4,y-2); q.lineTo(x,y+2.5f); q.lineTo(x+4,y-2); g.setColour(Colour(0xfff2f4f5)); g.strokePath(q, PathStrokeType(1.8f));
}
void Look::drawScrollbar(Graphics& g, ScrollBar&, int x, int y, int w, int, bool, int start, int size, bool, bool) { g.setColour(Colour(0xff54585b)); g.fillRoundedRectangle(float(x)+1, float(y+start), float(w)-2, float(size), 4.f); }
void Look::well(Graphics& g, Rectangle<float> r)
{
    g.setColour(Colours::white.withAlpha(.10f)); g.drawRoundedRectangle(r.translated(0,1), 5, 1); g.setColour(Colours::black.withAlpha(.34f)); g.fillRoundedRectangle(r,5);
    g.setGradientFill(ColourGradient(Colours::black.withAlpha(.65f),0,r.getY(),Colours::transparentBlack,0,r.getY()+4,false)); g.fillRoundedRectangle(r,5);
}
void Look::lcd(Graphics& g, Rectangle<float> r, float px, float py)
{
    g.setColour(Colours::black.withAlpha(.6f)); g.fillRoundedRectangle(r.translated(0,2).expanded(1),5); g.setColour(Colour(0xff060707)); g.fillRoundedRectangle(r,4); g.setColour(Colour(0xff5c6063)); g.drawRoundedRectangle(r.reduced(.5f),4,1);
    auto s = r.reduced(px,py); g.setColour(Colour(0xff93b356)); g.fillRect(s); const Colour e = Colour(0xff28400a).withAlpha(.42f), z = e.withAlpha(0.f); const float d = 12;
    g.setGradientFill(ColourGradient(e,0,s.getY(),z,0,s.getY()+d,false)); g.fillRect(s); g.setGradientFill(ColourGradient(e,0,s.getBottom(),z,0,s.getBottom()-d,false)); g.fillRect(s); g.setGradientFill(ColourGradient(e,s.getX(),0,z,s.getX()+d,0,false)); g.fillRect(s); g.setGradientFill(ColourGradient(e,s.getRight(),0,z,s.getRight()-d,0,false)); g.fillRect(s);
}
void Look::dots(RectangleList<float>& l, const String& t, int col, int row, Point<float> o, float k)
{
    for (int i=0;i<t.length();i++) { int c = int(t[i]) - 32; if (c<0 || c>95) c = 0; for (int r=0;r<7;r++) for (int b=0;b<5;b++) if ((kDotFont[c][r]>>(4-b))&1) l.addWithoutMerging({o.x+float(col+i*6+b)*k, o.y+float(row+r)*k, k*.88f, k*.88f}); }
}
