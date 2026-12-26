#include "PluginProcessor.h"
#include "PreambleFace.h"
#include "UserPresets.h"
#include "bookends/BookendsStrip.h"

namespace
{
// The model switch. Hosts keep automation as a position from 0 to 1, and the first eleven models sat at 0, 0.1 ... 1. They stay
// there, so a song that automates the model still lands on the same ones, and a newer model takes a place in between.
class ModelSwitch final : public juce::RangedAudioParameter
{
public:
    ModelSwitch (const juce::ParameterID& id, const juce::String& name, juce::StringArray n) : RangedAudioParameter (id, name), names (std::move (n)),
        range (0.0f, (float) preamble::kModels - 1, [] (float, float, float p) { return (float) modelAt (p); }, [] (float, float, float m) { return placeOf ((int) std::lround (m)); },
               [] (float, float, float m) { return (float) std::clamp ((int) std::lround (m), 0, preamble::kModels - 1); }) {}
    const juce::NormalisableRange<float>& getNormalisableRange() const override { return range; }

private:
    static constexpr int kPlaces = 20, kFirst = 11;                       // places 0.05 apart
    static_assert (preamble::kModels == kFirst + 1, "give the new model a free odd place, and leave the others where they are");
    static float placeOf (int m) { return m < kFirst ? (float) m / (float) (kFirst - 1) : 0.95f; }
    static int modelAt (float p) { const int n = std::clamp ((int) std::lround (p * kPlaces), 0, kPlaces); return n == 19 ? preamble::mCumberland : n / 2; }
    float getValue() const override { return value.load(); }
    void setValue (float v) override { value.store (placeOf (modelAt (v))); }
    float getDefaultValue() const override { return 0; }
    int getNumSteps() const override { return kPlaces + 1; }
    bool isDiscrete() const override { return true; }
    juce::String getText (float v, int) const override { return names[modelAt (v)]; }
    float getValueForText (const juce::String& t) const override { return placeOf (std::max (0, names.indexOf (t, true))); }

    const juce::StringArray names;
    const juce::NormalisableRange<float> range;
    std::atomic<float> value { 0 };
};
}

juce::AudioProcessorValueTreeState::ParameterLayout PreambleProcessor::layout()
{
    using namespace preamble;
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    auto make = [] (int i) -> std::unique_ptr<juce::RangedAudioParameter>
    {
        const auto& c = table().c[(size_t) i]; const juce::ParameterID id { c.id, 1 };
        // a two-way choice rather than AudioParameterBool, which reports in-between values that a saved session then rounds
        if (c.kind == Kind::toggle) return std::make_unique<juce::AudioParameterChoice> (id, c.name, juce::StringArray { "Off", "On" }, (int) c.def);
        if (c.kind == Kind::step)
        {
            juce::StringArray names; for (int s = 0; s < (int) c.steps.size(); ++s) names.add (valueText (i, (float) s));
            // an Audio Unit's automation holds the model's number, which a plain choice keeps
            if (i == pModel && juce::PluginHostType::getPluginLoadedAs() != juce::AudioProcessor::wrapperType_AudioUnit) return std::make_unique<ModelSwitch> (id, c.name, names);
            return std::make_unique<juce::AudioParameterChoice> (id, c.name, names, (int) c.def);
        }
        return std::make_unique<juce::AudioParameterFloat> (id, c.name, juce::NormalisableRange<float> (c.lo, c.hi), c.def, juce::AudioParameterFloatAttributes().withLabel (c.unit));
    };
    for (int i = 0; i < kGlobals; ++i) l.add (make (i));
    for (int m = 0; m < kModels; ++m)       // a folder per model in hosts that show them
    {
        auto g = std::make_unique<juce::AudioProcessorParameterGroup> (models()[(size_t) m].id, models()[(size_t) m].name, " | ");
        for (int i = 0; i < table().count (m); ++i) g->addChild (make (param (m, i)));
        l.add (std::move (g));
    }
    return l;
}

PreambleProcessor::PreambleProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "PreAmble", umberfield::Bookends::with (layout()))
{
    for (auto& c : preamble::table().c) params.push_back (state.getParameter (c.id));
    pull();
}

void PreambleProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)
{
    const auto bookended = bookends.around (b);
    juce::ScopedNoDenormals noDenormals;
    pull();
    const int n = b.getNumSamples();
    if (b.getNumChannels() >= 2)
    {
        if (getTotalNumInputChannels() == 1) b.copyFrom (1, 0, b, 0, 0, n);       // a mono track into a stereo one
        engine.process (b.getWritePointer (0), b.getWritePointer (1), n);
    }
    else if (b.getNumChannels() == 1)
        for (int at = 0; at < n;)      // mono: run it as a pair and keep the left
        {
            const int m = std::min (n - at, (int) right.size());
            if (m <= 0) break;
            std::copy_n (b.getReadPointer (0, at), m, right.data());
            engine.process (b.getWritePointer (0, at), right.data(), m);
            at += m;
        }
}

void PreambleProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto x = state.copyState().createXml()) copyXmlToBinary (*x, dest);
}
void PreambleProcessor::setStateInformation (const void* data, int size)
{
    bookends.off();   // songs from before Bookends open without it
    if (auto x = getXmlFromBinary (data, size)) if (x->hasTagName (state.state.getType())) state.replaceState (juce::ValueTree::fromXml (*x));
}

void PreambleProcessor::applyPreset (int index)
{
    if (index < 0 || index >= (int) preamble::presets().size()) return;
    for (auto& v : preamble::presetValues (preamble::presets()[(size_t) index]))
    {
        auto* q = params[(size_t) v.first];
        q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v.second)); q->endChangeGesture();
    }
}

// the editor drives the host parameters, so automation and undo in the host see every move
namespace
{
struct HostControls final : preamble::Controls
{
    explicit HostControls (PreambleProcessor& p) : plugin (p) {}
    float get (int id) override { auto* q = plugin.params[(size_t) id]; return q->convertFrom0to1 (q->getValue()); }
    void set (int id, float v) override { auto* q = plugin.params[(size_t) id]; q->setValueNotifyingHost (q->convertTo0to1 (v)); }
    void begin (int id) override { plugin.params[(size_t) id]->beginChangeGesture(); }
    void end (int id) override { plugin.params[(size_t) id]->endChangeGesture(); }
    PreambleProcessor& plugin;
};

juce::StringArray presetNames()
{
    juce::StringArray a; for (auto& p : preamble::presets()) a.add (juce::String (preamble::models()[(size_t) p.model].name) + ": " + p.name); return a;
}

struct Editor final : juce::AudioProcessorEditor
{
    explicit Editor (PreambleProcessor& p) : AudioProcessorEditor (p), controls (p), face (p.engine, controls), bar (p, "PreAmble", presetNames(), [&p] (int i) { p.applyPreset (i); })
    {
        using F = preamble::Face;
        addAndMakeVisible (face); face.addAndMakeVisible (bar); bar.setBounds (F::presetArea()); tips.setLookAndFeel (&face.lookAndFeel());
        setResizable (true, true); setResizeLimits (F::W * 6 / 10, F::H * 6 / 10, F::W * 2, F::H * 2);
        getConstrainer()->setFixedAspectRatio ((double) F::W / F::H);
        double s = 1.0;                // start at a size that fits the screen
        if (auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()) s = juce::jlimit (0.6, 1.0, (d->userArea.getHeight() - 120) / (double) F::H);
        setSize ((int) std::lround (F::W * s), (int) std::lround (F::H * s));
    }
    ~Editor() override { tips.setLookAndFeel (nullptr); }
    void resized() override { face.setTransform (juce::AffineTransform::scale ((float) getWidth() / (float) preamble::Face::W)); }
    HostControls controls; preamble::Face face; ufx::PresetBar bar; juce::TooltipWindow tips { this, 600 };
};
}

juce::AudioProcessorEditor* PreambleProcessor::createEditor() { return umberfield::withBookends (new Editor (*this), state); }
