#pragma once
#include "PluginProcessor.h"
#include "Look.h"
#include "EditPage.h"
#include "Pages.h"

class Panel : public juce::Component, public juce::FileDragAndDropTarget, public Host, private juce::Timer
{
public:
    explicit Panel(EdProcessor&); ~Panel() override; void paint(juce::Graphics&) override; void paintOverChildren(juce::Graphics&) override; void resized() override; void mouseUp(const juce::MouseEvent&) override;
    bool isInterestedInFileDrag(const juce::StringArray& f) override { for (auto& s : f) if (s.endsWithIgnoreCase(".syx")) return true; return false; } void filesDropped(const juce::StringArray&, int, int) override;
    void setPage(int); void setLayer(int l) { layer = l; refresh(); } void showAbout(bool b) { about = b; cover.setVisible(b || asking); refresh(); } void refresh(); bool isAsking() const { return asking; } void press(int answer); bool open(const juce::File&);
    void say(const juce::String& s) override { message = s; ticks = 100; repaint(0,0,1280,110); } void changed() override { refresh(); } void ask(const juce::String&, const juce::String&, std::vector<std::pair<juce::String,std::function<void()>>>) override; void rename(bool patch) override; void openFile() override; void saveFile() override;
    Look look; EditPage edit; PartsPage parts; RhythmPage rhythm; MemoryPage memory;
private:
    EdProcessor& p; Engine& e; juce::Image metal; juce::TextButton logo, lcdB, tabs[4], partB[8], get, write, aboutB, answers[2]; juce::TextEditor nameBox; struct Cover : juce::Component { Panel* o = nullptr; void paint(juce::Graphics& g) override { o->paintCover(g); } void mouseUp(const juce::MouseEvent&) override; } cover;
    int page = 0, layer = 0, ticks = 0, slow = 0; bool about = false, asking = false, naming = false, namingPatch = false; juce::String message, title, text, sig; std::vector<std::function<void()>> actions; std::unique_ptr<juce::FileChooser> chooser;
    void timerCallback() override; void finishNaming(bool); void writeMenu(); void saveBytes(const juce::String& name, d110::Bytes); void paintCover(juce::Graphics&); bool withParts() const { return page<2; }
};
class EdEditor : public juce::AudioProcessorEditor { public: explicit EdEditor(EdProcessor&); void resized() override; void paint(juce::Graphics& g) override { g.fillAll(juce::Colours::black); } Panel panel; };
