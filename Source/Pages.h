#pragma once
#include "PluginProcessor.h"
#include "Look.h"

// A number in a dark box: drag up or down, use the wheel, or click for the list.
struct ValueBox : juce::Component { std::function<int()> get; std::function<void(int)> set; std::function<juce::String(int)> show; int max = 1, start = 0; bool moved = false; const Look* look = nullptr;
    void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent&) override; void mouseDrag(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override; void mouseWheelMove(const juce::MouseEvent&, const juce::MouseWheelDetails&) override; };
struct LevelBar : juce::Component { std::function<int()> get; std::function<void(int)> set; void paint(juce::Graphics&) override; void mouseDown(const juce::MouseEvent& m) override { mouseDrag(m); } void mouseDrag(const juce::MouseEvent&) override; };
struct Rows : juce::ListBox, private juce::ListBoxModel { Rows(); std::function<int()> count; std::function<void(int, juce::StringArray&)> cells; std::function<void(int)> picked, opened; const Look* look = nullptr; std::vector<std::pair<int,bool>> columns; int marked = -1;   // x, right aligned
    int getNumRows() override { return count ? count() : 0; } void paintListBoxItem(int, juce::Graphics&, int, int, bool) override; void listBoxItemClicked(int r, const juce::MouseEvent&) override { if (picked) picked(r); } void listBoxItemDoubleClicked(int r, const juce::MouseEvent&) override { if (opened) opened(r); } void returnKeyPressed(int r) override { if (opened) opened(r); } void mark(int); };

// What the pages need from the window
struct Host { virtual ~Host() = default; virtual void say(const juce::String&) = 0; virtual void changed() = 0; virtual void ask(const juce::String& title, const juce::String& text, std::vector<std::pair<juce::String,std::function<void()>>>) = 0; virtual void rename(bool patch) = 0; virtual void openFile() = 0; virtual void saveFile() = 0; };

struct Page : juce::Component { Page(EdProcessor& pr, Look& l, Host& h) : p(pr), e(pr.engine), look(l), host(h) {} virtual void refresh() = 0;
    EdProcessor& p; Engine& e; Look& look; Host& host;
    void button(juce::TextButton&, const juce::String& text, int arrow, std::function<void()>); void knob(juce::Slider&, const juce::String& name, int max, std::function<void(int)>); void heading(juce::Graphics&, const juce::String&, juce::Rectangle<int> well) const; void knobText(juce::Graphics&, juce::Slider&, const juce::String& value) const; };

class PartsPage : public Page { public:
    PartsPage(EdProcessor&, Look&, Host&); void refresh() override; void paint(juce::Graphics&) override; void resized() override; void mouseUp(const juce::MouseEvent&) override; static juce::PopupMenu toneList(Page&, int part, bool rename); static void toneMenu(Page&, int part, juce::Component* target, bool rename = false); juce::PopupMenu patchList(); void patchMenu(juce::Component*); void choosePatch(int); void stepPatch(int);
private: struct Row { juce::TextButton pick, prev, next; LevelBar level; ValueBox box[10]; }; Row rows[9]; juce::TextButton pPrev, pNext; juce::ComboBox type; juce::Slider time, level, tune; static juce::Rectangle<int> toneBox(int r) { return {134, 189+r*50, 148, 40}; } };

class RhythmPage : public Page { public:
    RhythmPage(EdProcessor&, Look&, Host&); ~RhythmPage() override { play(false); } void refresh() override; void paint(juce::Graphics&) override; void resized() override; void mouseDown(const juce::MouseEvent&) override; void mouseUp(const juce::MouseEvent&) override { play(false); } void select(int); int key() const { return sel; }
private: Rows keys, sounds; juce::TextButton group[2], playB, mute; juce::Slider level, pan, output; int sel = 12, tab = 1, sounding = -1; juce::Rectangle<float> keyBox(int note) const; void play(bool); int val(int o) const { return e.rhythm.get(sel*4+o); } void put(int o, int v); juce::String name(int tone) const; };

class MemoryPage : public Page { public:
    MemoryPage(EdProcessor&, Look&, Host&); void refresh() override; void paint(juce::Graphics&) override; void resized() override; void ports(); void load(); void writeHere(int kind, int slot); juce::String slotName(int kind, int slot) const; int kind() const { return which; } int slot() const { return at; } void choose(int k, int i) { which = k; at = i; refresh(); }
private: Rows lists[3]; juce::ComboBox outBox, inBox; ValueBox unit; juce::TextButton getAll, sendAll, open, save, loadB, writeB; int which = 0, at = 0; juce::Array<juce::MidiDeviceInfo> outs, ins; };
