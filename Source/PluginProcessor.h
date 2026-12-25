#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "D110.h"
using Engine = d110::Unit;

class EdProcessor : public juce::AudioProcessor, private juce::MidiInputCallback, private juce::Thread
{
public:
    EdProcessor(); ~EdProcessor() override;
    const juce::String getName() const override { return "D110 Editor"; }
    void prepareToPlay(double, int) override {} void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override { return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo(); }
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;
    juce::AudioProcessorEditor* createEditor() override; bool hasEditor() const override { return true; }
    bool acceptsMidi() const override { return true; } bool producesMidi() const override { return false; } double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; } int getCurrentProgram() override { return 0; } void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; } void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock&) override; void setStateInformation(const void*, int) override;

    // MIDI ports. The plugin talks to the D-110 itself, so both directions work in any host.
    juce::String outId, inId; void openPorts(const juce::String& out, const juce::String& in); void checkPorts(); void setUnit(int);
    void note(int channel, int key, int velocity);           // 0-15; velocity 0 = off
    bool random(int mode, uint32_t seed); void remember(); bool undoLast(); bool canUndo() const { return !undo.empty(); } void clearUndo() { undo.clear(); }
    std::atomic<bool> ask{false};                            // settings are waiting: send them, or read the D-110?
    void answer(bool send);
    int patchIx = -1; juce::String fileName; Engine engine;
    void useTestPort(std::function<void(const uint8_t*, int)>);   // stops the ports and the thread
private:
    struct Undo { int part; bool valid; std::array<uint8_t,d110::kTone> tone; }; std::vector<Undo> undo;
    void run() override; void handleIncomingMidiMessage(juce::MidiInput*, const juce::MidiMessage&) override; void store();
    std::unique_ptr<juce::MidiOutput> mo; std::unique_ptr<juce::MidiInput> mi; std::unique_ptr<juce::PropertiesFile> settings; juce::AbstractFifo fifo{512}; std::array<std::array<uint8_t,3>,512> notes{}; juce::SpinLock noteLock;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(EdProcessor)
};
