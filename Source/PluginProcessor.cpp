#include "PluginProcessor.h"
#include "PluginEditor.h"

GluBusProcessor::GluBusProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "GLUBUS", layout()) {}

juce::AudioProcessorValueTreeState::ParameterLayout GluBusProcessor::layout()
{
    using F = juce::AudioParameterFloat;
    juce::AudioProcessorValueTreeState::ParameterLayout l;

    auto add = [&l] (const char* id, const char* name, float lo, float hi, float centre, float def,
                     std::function<juce::String (float)> text, std::function<float (const juce::String&)> parse)
    {
        juce::NormalisableRange<float> range (lo, hi);
        if (centre > lo) range.setSkewForCentre (centre);
        l.add (std::make_unique<F> (juce::ParameterID { id, 1 }, name, range, def,
               juce::AudioParameterFloatAttributes()
                   .withStringFromValueFunction ([text] (float v, int) { return text (v); })
                   .withValueFromStringFunction (parse)));
    };
    auto num = [] (const juce::String& s) { return s.getFloatValue(); };
    auto db  = [] (float v) { return juce::String (v, 1) + " dB"; };
    auto pct = [] (float v) { return juce::String (juce::roundToInt (v)) + " %"; };

    add ("threshold", "Threshold", -40, 0, -40, -16, db, num);
    add ("ratio", "Ratio", 1.5f, 10, 4, 4, [] (float v) { return juce::String (v, 1) + ":1"; }, num);
    add ("attack", "Attack", 0.1f, 30, 5, 10, [] (float v) { return juce::String (v, v < 1 ? 2 : 1) + " ms"; }, num);
    add ("release", "Release", 0.1f, 1.2f, 0.4f, 0.3f, [] (float v) { return juce::String (v, 2) + " s"; }, num);
    add ("makeup", "Makeup", 0, 24, 0, 0, db, num);
    add ("mix", "Mix", 0, 100, 0, 100, pct, num);
    add ("drive", "Drive", 0, 100, 0, 35, pct, num);
    add ("input", "Input", -24, 24, -24, 0, db, num);
    add ("output", "Output", -24, 24, -24, 0, db, num);
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "auto", 1 }, "Auto Release", false));
    l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { "automakeup", 1 }, "Auto Makeup", false));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "mode", 1 }, "Mode",
           juce::StringArray { "Modern", "Vintage", "Punch" }, 0));
    l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { "os", 1 }, "Oversampling",
           juce::StringArray { "Off", "2x", "4x", "8x" }, 2));
    return l;
}

glubus::Settings GluBusProcessor::readSettings() const
{
    auto v = [this] (const char* id) { return apvts.getRawParameterValue (id)->load(); };
    glubus::Settings s;
    s.thresholdDb = v ("threshold"); s.ratio = v ("ratio");
    s.attackMs = v ("attack");       s.releaseSec = v ("release");
    s.makeupDb = v ("makeup");       s.mix = v ("mix") * 0.01f;
    s.drive = v ("drive") * 0.01f;
    s.inputDb = v ("input");         s.outputDb = v ("output");
    s.autoRelease = v ("auto") > 0.5f;
    s.autoMakeup = v ("automakeup") > 0.5f;
    s.mode = juce::roundToInt (v ("mode"));
    return s;
}

void GluBusProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    baseRate = sampleRate;
    maxBlock = juce::jmax (1, samplesPerBlock);
    const auto channels = (size_t) juce::jmax (1, getTotalNumOutputChannels());
    latency = 0;
    for (size_t i = 0; i < 4; ++i) // all built here so switching never allocates
    {
        os[i] = std::make_unique<juce::dsp::Oversampling<float>> (channels, i,
                    juce::dsp::Oversampling<float>::filterHalfBandFIREquiripple, true, true);
        os[i]->initProcessing ((size_t) maxBlock);
        latency = juce::jmax (latency, juce::roundToInt (os[i]->getLatencyInSamples()));
    }
    align.prepare ({ sampleRate, (juce::uint32) maxBlock, (juce::uint32) channels });
    vuCoef = (float) std::exp (-1.0 / (0.01 * sampleRate));
    fadeLength = juce::jmax (1, (int) (0.01 * sampleRate));
    current = -1;
    selectOversampling (juce::roundToInt (apvts.getRawParameterValue ("os")->load()));
    comp.reset (readSettings());
    reset();
    // constant latency in every oversampling mode: the host never has to re-sync
    setLatencySamples (latency);
}

void GluBusProcessor::selectOversampling (int index)
{
    index = juce::jlimit (0, 3, index);
    if (index == current) return;
    fadeLeft = current < 0 ? 0 : fadeLength; // short fade hides the filter swap
    current = index;
    os[current]->reset();
    align.reset();
    align.setDelay ((float) (latency - juce::roundToInt (os[current]->getLatencyInSamples())));
    comp.setRate (baseRate * (double) os[current]->getOversamplingFactor());
}

void GluBusProcessor::reset()
{
    if (os[0] == nullptr) return;
    comp.reset (readSettings());
    for (auto& o : os) o->reset();
    align.reset();
    vuState = 0; fadeLeft = 0;
    meterVu = 0; meterGr = 0;
}

bool GluBusProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    const auto out = l.getMainOutputChannelSet();
    return out == l.getMainInputChannelSet()
        && (out == juce::AudioChannelSet::mono() || out == juce::AudioChannelSet::stereo());
}

void GluBusProcessor::processBlock (juce::AudioBuffer<float>& b, juce::MidiBuffer&)         { run (b, false); }
void GluBusProcessor::processBlockBypassed (juce::AudioBuffer<float>& b, juce::MidiBuffer&) { run (b, true); }

void GluBusProcessor::run (juce::AudioBuffer<float>& buffer, bool bypassed)
{
    juce::ScopedNoDenormals noDenormals;
    if (os[0] == nullptr) return;
    const int channels = juce::jmin (2, buffer.getNumChannels(), getTotalNumOutputChannels());
    if (channels == 0) return;

    // a single NaN from an upstream plugin must not poison the filter state
    for (int c = 0; c < channels; ++c)
    {
        auto* d = buffer.getWritePointer (c);
        for (int i = 0; i < buffer.getNumSamples(); ++i)
            d[i] = std::isfinite (d[i]) ? juce::jlimit (-32.0f, 32.0f, d[i]) : 0.0f;
    }

    selectOversampling (juce::roundToInt (apvts.getRawParameterValue ("os")->load()));
    auto& sampler = *os[current];
    auto settings = readSettings();
    if (bypassed) // same filter path, so bypass stays latency-aligned
    {
        settings.mix = 0;
        settings.inputDb = settings.outputDb = 0;
    }
    comp.set (settings);

    float maxGr = 0;
    juce::dsp::AudioBlock<float> whole (buffer.getArrayOfWritePointers(), (size_t) channels,
                                        (size_t) buffer.getNumSamples());
    for (size_t pos = 0; pos < whole.getNumSamples(); pos += (size_t) maxBlock)
    {
        auto block = whole.getSubBlock (pos, juce::jmin ((size_t) maxBlock, whole.getNumSamples() - pos));
        auto up = sampler.processSamplesUp (block);
        auto* l = up.getChannelPointer (0);
        auto* r = channels > 1 ? up.getChannelPointer (1) : nullptr;
        for (size_t i = 0; i < up.getNumSamples(); ++i)
        {
            float unused = 0;
            comp.process (l[i], r != nullptr ? r[i] : unused, channels);
            maxGr = juce::jmax (maxGr, comp.gainReductionDb());
        }
        sampler.processSamplesDown (block);
        juce::dsp::ProcessContextReplacing<float> context (block);
        align.process (context);
    }

    for (int i = 0; i < buffer.getNumSamples(); ++i)
    {
        const float fade = fadeLeft > 0 ? 1.0f - (float) fadeLeft-- / (float) fadeLength : 1.0f;
        float rectified = 0;
        for (int c = 0; c < channels; ++c)
        {
            auto* d = buffer.getWritePointer (c);
            d[i] *= fade;
            rectified += std::abs (d[i]);
        }
        vuState = vuCoef * vuState + (1 - vuCoef) * rectified / (float) channels;
    }
    meterVu = vuState;
    autoGainDb = comp.autoMakeupDb();
    ++blocks;

    if (bypassed) maxGr = 0;
    float prev = meterGr.load();
    while (maxGr > prev && ! meterGr.compare_exchange_weak (prev, maxGr)) {}
}

static const char* const soundIds[] = { "threshold", "ratio", "attack", "release", "makeup", "mix", "drive",
                                        "input", "output", "auto", "automakeup", "mode" };

void GluBusProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto state = apvts.copyState();
    state.setProperty ("theme", uiTheme.load(), nullptr);
    state.setProperty ("meterGr", uiMeterGr.load(), nullptr);
    state.setProperty ("scale", uiScale.load(), nullptr);
    state.setProperty ("preset", presetName, nullptr);
    if (auto xml = state.createXml()) copyXmlToBinary (*xml, dest);
}

void GluBusProcessor::setStateInformation (const void* data, int size)
{
    auto xml = getXmlFromBinary (data, size);
    if (xml == nullptr || ! xml->hasTagName (apvts.state.getType())) return;
    auto state = juce::ValueTree::fromXml (*xml);
    uiTheme = state.getProperty ("theme", 0);
    uiMeterGr = state.getProperty ("meterGr", 1);
    uiScale = juce::jlimit (100, 200, (int) state.getProperty ("scale", 100));
    presetName = state.getProperty ("preset", "Init").toString();
    apvts.replaceState (state);

    // projects saved with GluBus 1.0 had a single "vintage" switch
    if (auto old = state.getChildWithProperty ("id", "vintage"); old.isValid() && (float) old["value"] > 0.5f)
    {
        setParam ("mode", 1);
        uiTheme = 1;
    }
}

void GluBusProcessor::setParam (const char* id, float value)
{
    auto* p = apvts.getParameter (id);
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (value));
    p->endChangeGesture();
}

void GluBusProcessor::resetSoundParams() // oversampling is a quality setting, presets leave it alone
{
    for (auto* id : soundIds)
    {
        auto* p = apvts.getParameter (id);
        setParam (id, p->convertFrom0to1 (p->getDefaultValue()));
    }
}

juce::StringArray GluBusProcessor::factoryPresets()
{
    return { "Init", "Mix bus glue", "Drum punch", "Vintage warmth", "Parallel smash" };
}

void GluBusProcessor::loadFactoryPreset (int index)
{
    if (! juce::isPositiveAndBelow (index, factoryPresets().size())) return;
    resetSoundParams();
    using Values = std::initializer_list<std::pair<const char*, float>>;
    const Values table[] = {
        {},
        { { "threshold", -18 }, { "ratio", 2 }, { "attack", 30 }, { "auto", 1 }, { "automakeup", 1 } },
        { { "mode", 2 }, { "threshold", -20 }, { "ratio", 4 }, { "attack", 10 }, { "release", 0.15f }, { "automakeup", 1 } },
        { { "mode", 1 }, { "threshold", -20 }, { "ratio", 3 }, { "auto", 1 }, { "drive", 50 }, { "automakeup", 1 } },
        { { "mode", 2 }, { "threshold", -30 }, { "ratio", 10 }, { "attack", 1 }, { "release", 0.1f },
          { "automakeup", 1 }, { "mix", 40 } } };
    for (const auto& [id, value] : table[index]) setParam (id, value);
    presetName = factoryPresets()[index];
}

juce::File GluBusProcessor::presetFolder()
{
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("GluBus/Presets");
}

bool GluBusProcessor::savePreset (const juce::File& file)
{
    juce::XmlElement xml ("GLUBUSPRESET");
    for (auto* id : soundIds)
        xml.setAttribute (id, (double) apvts.getRawParameterValue (id)->load());
    if (! file.getParentDirectory().createDirectory() || ! xml.writeTo (file)) return false;
    presetName = file.getFileNameWithoutExtension();
    return true;
}

bool GluBusProcessor::loadPreset (const juce::File& file)
{
    auto xml = juce::parseXML (file);
    if (xml == nullptr || ! xml->hasTagName ("GLUBUSPRESET")) return false;
    resetSoundParams();
    for (auto* id : soundIds)
        if (xml->hasAttribute (id))
        {
            const auto v = (float) xml->getDoubleAttribute (id);
            if (std::isfinite (v)) setParam (id, v);
        }
    presetName = file.getFileNameWithoutExtension();
    return true;
}

juce::AudioProcessorEditor* GluBusProcessor::createEditor() { return new GluBusEditor (*this); }
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new GluBusProcessor(); }
