#include <juce_audio_utils/juce_audio_utils.h>
#include "OptoCore.h"
#include "Presets.h"
using APVTS = juce::AudioProcessorValueTreeState;

static APVTS::ParameterLayout layout() {
    APVTS::ParameterLayout l;
    auto f = [&](const char* id, const char* name, float lo, float hi, float def) {
        l.add(std::make_unique<juce::AudioParameterFloat>(juce::ParameterID { id, 1 }, name, juce::NormalisableRange<float>(lo, hi, 0.1f), def)); };
    auto b = [&](const char* id, const char* name, bool def) {
        l.add(std::make_unique<juce::AudioParameterBool>(juce::ParameterID { id, 1 }, name, def)); };
    f("peak", "Peak Reduction", 0, 100, 40); f("gain", "Gain", 0, 100, 20); f("mix", "Mix", 0, 100, 100);
    f("drive", "Tube Drive", 0, 100, 20); f("warmth", "Analog Warmth", 0, 100, 25); f("output", "Output", -18, 18, 0);
    b("limit", "Limit", false); b("link", "Stereo Link", true); b("rms", "RMS", true);
    b("noise", "Noise", false); b("bypass", "Bypass", false);
    return l;
}

class Processor : public juce::AudioProcessor {
public:
    APVTS state { *this, nullptr, "TUBEOPTO", layout() };
    std::atomic<float> reduction { 0 }, level { 0 };
    Processor() : AudioProcessor(BusesProperties().withInput("In", juce::AudioChannelSet::stereo(), true)
                                                  .withOutput("Out", juce::AudioChannelSet::stereo(), true)) {}
    float value(const char* id) const { return state.getRawParameterValue(id)->load(); }
    void set(const char* id, float v) {
        auto* p = state.getParameter(id);
        p->beginChangeGesture(); p->setValueNotifyingHost(p->convertTo0to1(v)); p->endChangeGesture();
    }
    void prepareToPlay(double fs, int) override { core.prepare(fs); }
    void releaseResources() override {}
    bool isBusesLayoutSupported(const BusesLayout& l) const override {
        auto o = l.getMainOutputChannelSet();
        return o == l.getMainInputChannelSet() && (o == juce::AudioChannelSet::mono() || o == juce::AudioChannelSet::stereo());
    }
    void processBlock(juce::AudioBuffer<float>& buf, juce::MidiBuffer&) override {
        juce::ScopedNoDenormals nd;
        pz::Params p;
        p.peak = value("peak"); p.gain = value("gain"); p.mix = value("mix"); p.drive = value("drive");
        p.warmth = value("warmth"); p.output = value("output"); p.limit = value("limit") > 0.5f;
        p.link = value("link") > 0.5f; p.rms = value("rms") > 0.5f; p.noise = value("noise") > 0.5f;
        p.bypass = value("bypass") > 0.5f;
        core.process(buf.getWritePointer(0), buf.getNumChannels() > 1 ? buf.getWritePointer(1) : nullptr, buf.getNumSamples(), p);
        reduction = p.bypass ? 0.0f : (float) core.reductionDb();
        level = buf.getRMSLevel(0, 0, buf.getNumSamples());
    }
    juce::AudioProcessorParameter* getBypassParameter() const override { return state.getParameter("bypass"); }
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }
    const juce::String getName() const override { return "Paradize Tube Opto"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    double getTailLengthSeconds() const override { return 0; }
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}
    void getStateInformation(juce::MemoryBlock& d) override { if (auto x = state.copyState().createXml()) copyXmlToBinary(*x, d); }
    void setStateInformation(const void* d, int n) override {
        if (auto x = getXmlFromBinary(d, n)) if (x->hasTagName("TUBEOPTO")) state.replaceState(juce::ValueTree::fromXml(*x));
    }
private:
    pz::Opto core;
};

#include "Editor.h"
juce::AudioProcessorEditor* Processor::createEditor() { return new Editor(*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new Processor(); }
