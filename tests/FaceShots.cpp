// Draws PreAmble's faces to PNG and drives the plugin end to end: state, mono, presets, and that every control is on its panel.
//   FaceShots <folder>
#include "PluginProcessor.h"
#include "PreambleFace.h"
#include "bookends/BookendsStrip.h"
#include <cstdio>
#include <set>

static int fails = 0;
#define CHECK(c, m) do { if (! (c)) { std::printf ("FAIL: %s\n", juce::String (m).toRawUTF8()); ++fails; } } while (0)

static void feed (preamble::Processor& e, double peak)
{
    juce::HeapBlock<float> l (9600), r (9600); for (int i = 0; i < 9600; ++i) l[i] = r[i] = (float) (peak * std::sin (0.0576 * i)); e.process (l, r, 9600);
}
static void shoot (juce::Component& c, const juce::File& f, float scale)
{
    f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (c.createComponentSnapshot (c.getLocalBounds(), true, scale), o);
}

int main (int argc, char** argv)
{
    using namespace preamble;
    juce::ScopedJuceInitialiser_GUI gui;
    const juce::File dir = juce::File::getCurrentWorkingDirectory().getChildFile (argc > 1 ? juce::String (argv[1]) : juce::String ("faces")); dir.createDirectory();

    // every control has a place, inside the panel, and no two overlap
    for (int m = 0; m < kModels; ++m)
    {
        std::set<int> seen; const auto places = placesOf (m);
        for (auto& p : places) { seen.insert (p.id); const float r = p.d > 0 ? p.d * 0.5f + 14 : 13; CHECK (p.x - r > 34 && p.x + r < Face::W - 34 && p.y + r < 466, juce::String (table().c[(size_t) p.id].id) + " is inside the panel"); }
        CHECK ((int) seen.size() == table().count (m) && places.size() == seen.size(), juce::String (models()[(size_t) m].name) + ": every control is on the panel once");
        for (size_t i = 0; i < places.size(); ++i) for (size_t j = 0; j < i; ++j) if (places[i].d > 0 && places[j].d > 0)
            CHECK (P (places[i].x, places[i].y).getDistanceFrom ({ places[j].x, places[j].y }) > (places[i].d + places[j].d) * 0.5f + 20, juce::String (table().c[(size_t) places[i].id].id) + " overlaps");
    }

    PreambleProcessor a; a.setPlayConfigDetails (2, 2, 48000, 512); a.prepareToPlay (48000, 512);
    auto set = [&] (PreambleProcessor& p, int id, float v) { p.params[(size_t) id]->setValueNotifyingHost (p.params[(size_t) id]->convertTo0to1 (v)); };
    std::unique_ptr<juce::AudioProcessorEditor> whole (a.createEditor()); auto* ed = static_cast<umberfield::BookendsEditor*> (whole.get())->inside();   // the panel above the Bookends strip
    CHECK (ed != nullptr && ed->getWidth() >= 600, "the editor opens"); whole->setSize (Face::W, Face::H + umberfield::BookendsStrip::baseHeight);
    auto* face = dynamic_cast<Face*> (ed->getChildComponent (0)); CHECK (face != nullptr, "the face");
    if (face == nullptr) return 1;
    set (a, param (mThorn4, c4Low), 5); set (a, param (mThorn4, c4Lm), -6); set (a, param (mThorn4, c4Hm), 3); set (a, param (mThorn4, c4LmQ), 1); set (a, param (mThorn3, c3Mid), 4); set (a, param (mClassic, cRidgeTap), 1); set (a, param (mSingle, cSingleCut), 2);
    for (int m = 0; m < kModels; ++m)
    {
        set (a, pModel, (float) m); a.pull(); a.engine.prepare (48000); face->refresh(); CHECK (face->shownModel() == m, "the panel follows the model");
        feed (a.engine, m % 3 == 2 ? 1.6 : dbuToPeak (models()[(size_t) m].clip) * 0.4); face->meters();
        shoot (*ed, dir.getChildFile (juce::String (m + 1).paddedLeft ('0', 2) + "-" + models()[(size_t) m].id + ".png"), 1.5f);
    }
    {   // a knob on the face reaches the engine
        set (a, pModel, mClearwater); face->refresh(); face->knobs().front()->setValue (9, juce::sendNotificationSync); a.pull(); CHECK (a.engine.get (param (mClearwater, cGain)) == 9.0f, "a knob moves its control");
    }
    for (int i = 0; i < (int) presets().size(); ++i) { a.applyPreset (i); a.pull(); CHECK ((int) a.engine.get (pModel) == presets()[(size_t) i].model, "a preset picks its model"); for (auto& v : presetValues (presets()[(size_t) i])) CHECK (std::abs (a.engine.get (v.first) - v.second) < 0.02f, juce::String ("preset ") + presets()[(size_t) i].name + ": " + table().c[(size_t) v.first].id); }
    {   // a state saved from one opens the same in another
        juce::MemoryBlock s; a.getStateInformation (s); PreambleProcessor b; b.setStateInformation (s.getData(), (int) s.getSize()); b.pull();
        for (int i = 0; i < kParamsTotal(); ++i) CHECK (std::abs (a.engine.get (i) - b.engine.get (i)) < 1e-3f * std::max (1.0f, std::abs (a.engine.get (i))), "state: " + table().c[(size_t) i].id);
        b.setPlayConfigDetails (1, 1, 48000, 64); b.prepareToPlay (48000, 64); juce::AudioBuffer<float> mono (1, 512); for (int i = 0; i < 512; ++i) mono.setSample (0, i, 0.2f); juce::MidiBuffer midi; b.processBlock (mono, midi);
        CHECK (std::isfinite (mono.getSample (0, 511)), "mono, blocks longer than promised");
        juce::AudioProcessor::BusesLayout l; l.inputBuses.add (juce::AudioChannelSet::mono()); l.outputBuses.add (juce::AudioChannelSet::stereo()); PreambleProcessor c; CHECK (c.setBusesLayout (l), "mono into stereo is allowed"); c.prepareToPlay (48000, 512);
        juce::AudioBuffer<float> two (2, 512); two.clear(); for (int i = 0; i < 512; ++i) two.setSample (0, i, (float) (0.2 * std::sin (0.05 * i))); c.processBlock (two, midi); CHECK (two.getMagnitude (1, 0, 512) > 0.05f, "a mono track fills both sides");
    }
    {   // automation saved when there were eleven models still finds them, and the twelfth has a place of its own
        auto* q = a.params[pModel]; auto at = [&] (float v) { q->setValue (v); return (int) std::lround (q->convertFrom0to1 (q->getValue())); };
        for (int m = 0; m < 11; ++m) CHECK (at ((float) m / 10.0f) == m && q->convertTo0to1 ((float) m) == (float) m / 10.0f, "automation: model " + juce::String (m));
        CHECK (at (q->convertTo0to1 ((float) mCumberland)) == mCumberland && q->getValueForText ("Cumberland 57") == q->convertTo0to1 ((float) mCumberland), "automation: the newest model");
    }
    {   // what the moving parts of the panel cost
        const auto t = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.0f); std::printf ("the whole face draws in %.1f ms\n", (juce::Time::getMillisecondCounterHiRes() - t) / 20);
    }
    whole.reset();
    std::printf (fails == 0 ? "FaceShots passed\n" : "FaceShots: %d failures\n", fails);
    return fails == 0 ? 0 : 1;
}
