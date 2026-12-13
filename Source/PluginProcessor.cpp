#include "PluginProcessor.h"
#include "PluginEditor.h"

using namespace myr;

namespace
{
juce::String formatValue (const ParamInfo& info, float v)
{
    const juce::String unit (info.unit);
    if (unit == "ms") return juce::String (juce::roundToInt (v)) + " ms";
    if (unit == "dB") return (v > 0.05f ? "+" : "") + juce::String (v, 1) + " dB";
    return juce::String (juce::roundToInt (v / info.max * 100.0f)) + " %";
}

float parseValue (const ParamInfo& info, const juce::String& text)
{
    const juce::String unit (info.unit);
    const float v = text.getFloatValue();
    return unit.isEmpty() ? v / 100.0f * info.max : v;
}
} // namespace

juce::AudioProcessorValueTreeState::ParameterLayout MoyariProcessor::createLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout layout;

    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& info = kParams[i];
        const juce::ParameterID id { info.id, 1 };
        const juce::String name (info.label);
        const float initial = i < kNumPresetParams ? kPresets[0].values[i] : info.def;

        if (info.kind == Kind::toggle)
        {
            layout.add (std::make_unique<juce::AudioParameterBool> (id, name, initial > 0.5f));
        }
        else if (info.kind == Kind::choice)
        {
            const juce::StringArray choices = i == p_swayMode ? juce::StringArray (kSwayModeNames, 2)
                                                              : juce::StringArray (kInSourceNames, 3);
            layout.add (std::make_unique<juce::AudioParameterChoice> (id, name, choices, juce::roundToInt (initial)));
        }
        else
        {
            juce::NormalisableRange<float> range (info.min, info.max);
            if (i == p_time) range.setSkewForCentre (300.0f);
            const auto attributes = juce::AudioParameterFloatAttributes()
                .withStringFromValueFunction ([&info] (float v, int) { return formatValue (info, v); })
                .withValueFromStringFunction ([&info] (const juce::String& t) { return parseValue (info, t); });
            layout.add (std::make_unique<juce::AudioParameterFloat> (id, name, range, initial, attributes));
        }
    }
    return layout;
}

MoyariProcessor::MoyariProcessor()
    : AudioProcessor (BusesProperties().withInput ("Input", juce::AudioChannelSet::stereo(), true)
                                       .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      state (*this, nullptr, "MOYARI", createLayout())
{
    for (int i = 0; i < kNumParams; ++i)
    {
        rawValues[static_cast<size_t> (i)] = state.getRawParameterValue (kParams[i].id);
        parameters[static_cast<size_t> (i)] = state.getParameter (kParams[i].id);
    }
}

bool MoyariProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto in = layouts.getMainInputChannelSet(), out = layouts.getMainOutputChannelSet();
    const auto mono = juce::AudioChannelSet::mono(), stereo = juce::AudioChannelSet::stereo();
    if (out == stereo) return in == mono || in == stereo;
    return out == mono && in == mono;
}

void MoyariProcessor::updateEngineParams()
{
    Params p;
    for (int i = 0; i < kNumParams; ++i) p.*(kParams[i].field) = value (i);
    engine.setParams (p);
}

void MoyariProcessor::prepareToPlay (double sampleRate, int)
{
    updateEngineParams();
    engine.prepare (sampleRate);
    ccWasHigh.fill (false);
}

// スイッチやプリセット送りを1回押す
void MoyariProcessor::press (int target)
{
    if (target == kTargetPrev || target == kTargetNext)
    {
        pendingSteps += target == kTargetNext ? 1 : -1;
        triggerAsyncUpdate(); // プリセットの読み込みは、音の処理の外で行う
        return;
    }
    auto& p = param (target);
    const int steps = juce::jmax (2, p.getNumSteps());
    const int current = juce::roundToInt (p.getValue() * static_cast<float> (steps - 1));
    p.setValueNotifyingHost (static_cast<float> ((current + 1) % steps) / static_cast<float> (steps - 1));
}

void MoyariProcessor::handleMidi (const juce::MidiMessage& m)
{
    if (m.isAllSoundOff()) { engine.reset(); return; }

    if (m.isNoteOn())
    {
        const int note = m.getNoteNumber(), waiting = learnTarget.load();
        if (waiting >= 0 && acceptsNote (waiting))
        {
            midiMap->assignNote (note, waiting);
            learnTarget = -1;
            return; // 覚えさせた1回目は、切り替えない
        }
        if (const int target = midiMap->targetForNote (note); target >= 0) press (target);
    }
    else if (m.isController())
    {
        const int cc = m.getControllerNumber(), v = m.getControllerValue();
        if (! MidiMap::canAssignCc (cc)) return;
        const bool rising = v >= 64 && ! ccWasHigh[static_cast<size_t> (cc)];
        ccWasHigh[static_cast<size_t> (cc)] = v >= 64;

        if (const int waiting = learnTarget.load(); waiting >= 0)
        {
            midiMap->assignCc (cc, waiting);
            learnTarget = -1;
            if (waiting >= kNumParams) return;
        }
        const int target = midiMap->targetForCc (cc);
        if (target < 0) return;
        if (target >= kNumParams) { if (rising) press (target); return; }

        const bool isSwitch = kParams[target].kind == Kind::toggle || target == p_swayMode;
        param (target).setValueNotifyingHost (isSwitch ? (v >= 64 ? 1.0f : 0.0f) : static_cast<float> (v) / 127.0f);
    }
}

void MoyariProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;
    const int total = buffer.getNumSamples();
    const int inputs = getTotalNumInputChannels(), outputs = juce::jmin (getTotalNumOutputChannels(), buffer.getNumChannels());
    if (total == 0 || outputs < 1 || inputs < 1) { buffer.clear(); return; }

    const float* inL = buffer.getReadPointer (0);
    const float* inR = inputs > 1 && buffer.getNumChannels() > 1 ? buffer.getReadPointer (1) : nullptr;
    float* outL = buffer.getWritePointer (0);
    float* outR = outputs > 1 ? buffer.getWritePointer (1) : nullptr;

    float peakIn = 0.0f, peakOut = 0.0f;
    int done = 0;
    auto renderTo = [&] (int end)
    {
        if (end <= done) return;
        updateEngineParams();
        engine.process (inL + done, inR != nullptr ? inR + done : nullptr, outL + done,
                        outR != nullptr ? outR + done : nullptr, end - done);
        peakIn = juce::jmax (peakIn, engine.getInputPeak());
        peakOut = juce::jmax (peakOut, engine.getOutputPeak());
        done = end;
    };

    // MIDI が届いた位置で区切って処理する
    for (const auto metadata : midi)
    {
        renderTo (juce::jlimit (done, total, metadata.samplePosition));
        handleMidi (metadata.getMessage());
    }
    renderTo (total);

    for (int ch = outputs; ch < buffer.getNumChannels(); ++ch) buffer.clear (ch, 0, total);
    midi.clear();

    inputPeak = juce::jmax (inputPeak.load(), peakIn);
    outputPeak = juce::jmax (outputPeak.load(), peakOut);
}

void MoyariProcessor::loadPreset (int index)
{
    if (index < 0 || index >= kNumPresets) return;
    currentPreset = index;
    for (int i = 0; i < kNumPresetParams; ++i)
    {
        auto& p = param (i);
        p.beginChangeGesture();
        p.setValueNotifyingHost (p.convertTo0to1 (kPresets[index].values[i]));
        p.endChangeGesture();
    }
    updateHostDisplay (ChangeDetails().withProgramChanged (true));
}

void MoyariProcessor::stepPreset (int delta)
{
    loadPreset (((currentPreset.load() + delta) % kNumPresets + kNumPresets) % kNumPresets);
}

void MoyariProcessor::handleAsyncUpdate()
{
    if (const int delta = pendingSteps.exchange (0); delta != 0) stepPreset (delta);
}

void MoyariProcessor::setCurrentProgram (int index)
{
    // DAW がプロジェクトを開いた直後に同じ番号を指定してきても、保存した値を上書きしない
    if (index != currentPreset.load()) loadPreset (index);
}

const juce::String MoyariProcessor::getProgramName (int index)
{
    if (index < 0 || index >= kNumPresets) return {};
    return kPresets[index].name;
}

void MoyariProcessor::getStateInformation (juce::MemoryBlock& destination)
{
    auto tree = state.copyState();
    tree.setProperty ("preset", currentPreset.load(), nullptr);
    if (auto xml = tree.createXml()) copyXmlToBinary (*xml, destination);
}

void MoyariProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (state.state.getType()))
        {
            const auto tree = juce::ValueTree::fromXml (*xml);
            currentPreset = juce::jlimit (0, kNumPresets - 1, static_cast<int> (tree.getProperty ("preset", 0)));
            state.replaceState (tree);
        }
}

juce::AudioProcessorEditor* MoyariProcessor::createEditor() { return new MoyariEditor (*this); }

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new MoyariProcessor(); }
