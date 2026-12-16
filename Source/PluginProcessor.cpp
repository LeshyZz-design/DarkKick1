#include "PluginProcessor.h"
#include "PluginEditor.h"

const char* const kParamIds[NumParams] = {
    "startFreq", "endFreq", "keyTrack", "tune", "pitchDecay", "pitchCurve",
    "fmAmount", "fmRatio", "hold", "ampDecay", "clickLevel", "clickTone",
    "screechLevel", "screechFreq", "screechDecay", "dissonance",
    "drive", "distType", "dark", "ceiling", "output"
};

namespace
{
    constexpr double kTwoPi = 6.283185307179586;
    constexpr double kLn1000 = 6.907755278982137; // Zeit bis -60 dB

    struct Preset { const char* name; float v[NumParams]; };

    // Reihenfolge: start, end, keyTrack, tune, pitchDecay, curve, fm, fmRatio, hold, decay,
    //              click, clickTone, screech, screechFreq, screechDecay, dissonance,
    //              drive, distType (0 Tanh,1 Hard,2 Fold,3 Asym), dark, ceiling, output
    const Preset kPresets[] = {
        { "Dark Horror",    { 520, 49, 0, 0, 28, 1.0f, 1.2f, 1.5f, 25, 520, 0.35f, 5000, 0.45f,  780, 380, 0.35f, 30, 3,  7500, -0.3f, 0 } },
        { "Rotterdam Rot",  { 400, 55, 0, 0, 24, 1.0f, 0.3f, 1.5f, 10, 380, 0.30f, 4500, 0.15f,  900, 250, 0.10f, 26, 0, 12000, -0.3f, 0 } },
        { "Screech Hell",   { 700, 46, 0, 0, 35, 0.8f, 2.0f, 2.0f, 30, 600, 0.30f, 6000, 0.60f, 1100, 450, 0.45f, 30, 2,  9000, -0.5f, 0 } },
        { "Short Punch",    { 350, 58, 0, 0, 18, 1.0f, 0.2f, 1.0f,  0, 180, 0.40f, 5000, 0.00f,  800, 100, 0.00f, 18, 1, 14000, -0.3f, 0 } },
    };
    constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));

    inline float shape (float x, int type)
    {
        switch (type)
        {
            case 0:  return std::tanh (x);
            case 1:  return juce::jlimit (-1.0f, 1.0f, x);
            case 2:  return std::sin (juce::jlimit (-64.0f, 64.0f, x) * 1.5707963f);
            default: return x >= 0.0f ? std::tanh (x) : 0.7f * std::tanh (x / 0.7f);
        }
    }

    juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
    {
        using Attr = juce::AudioParameterFloatAttributes;
        using NR   = juce::NormalisableRange<float>;
        juce::AudioProcessorValueTreeState::ParameterLayout l;

        auto addF = [&] (int idx, const char* name, float lo, float hi, float def, float skew, const char* unit)
        {
            l.add (std::make_unique<juce::AudioParameterFloat> (
                juce::ParameterID { kParamIds[idx], 1 }, name, NR (lo, hi, 0.0f, skew), def,
                Attr().withLabel (unit)));
        };

        addF (pStartFreq,     "Start Freq",     80.0f, 2000.0f, 520.0f, 0.4f, "Hz");
        addF (pEndFreq,       "End Freq",       30.0f,  120.0f,  49.0f, 1.0f, "Hz");
        l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID { kParamIds[pKeyTrack], 1 }, "Key Track", false));
        addF (pTune,          "Tune",          -24.0f,   24.0f,   0.0f, 1.0f, "st");
        addF (pPitchDecay,    "Pitch Decay",     3.0f,  300.0f,  28.0f, 0.4f, "ms");
        addF (pPitchCurve,    "Pitch Curve",     0.4f,    2.5f,   1.0f, 1.0f, "");
        addF (pFmAmount,      "FM Amount",       0.0f,    6.0f,   1.2f, 1.0f, "");
        addF (pFmRatio,       "FM Ratio",        0.25f,   4.0f,   1.5f, 1.0f, "x");
        addF (pHold,          "Hold",            0.0f,  200.0f,  25.0f, 0.5f, "ms");
        addF (pAmpDecay,      "Decay",          60.0f, 1500.0f, 520.0f, 0.5f, "ms");
        addF (pClickLevel,    "Click",           0.0f,    1.0f,   0.35f, 1.0f, "");
        addF (pClickTone,     "Click Tone",    500.0f,12000.0f,5000.0f, 0.4f, "Hz");
        addF (pScreechLevel,  "Screech",         0.0f,    1.0f,   0.45f, 1.0f, "");
        addF (pScreechFreq,   "Screech Freq",  150.0f, 3000.0f, 780.0f, 0.4f, "Hz");
        addF (pScreechDecay,  "Screech Decay",  50.0f, 1200.0f, 380.0f, 0.5f, "ms");
        addF (pDissonance,    "Dissonance",      0.0f,    1.0f,   0.35f, 1.0f, "");
        addF (pDrive,         "Drive",           0.0f,   48.0f,  30.0f, 1.0f, "dB");
        l.add (std::make_unique<juce::AudioParameterChoice> (juce::ParameterID { kParamIds[pDistType], 1 }, "Dist Type",
                                                              juce::StringArray { "Tanh", "Hard Clip", "Fold", "Asym" }, 3));
        addF (pDark,          "Dark (LP)",     400.0f,20000.0f,7500.0f, 0.3f, "Hz");
        addF (pCeiling,       "Ceiling",       -12.0f,    0.0f,  -0.3f, 1.0f, "dB");
        addF (pOutput,        "Output",        -24.0f,    0.0f,   0.0f, 1.0f, "dB");
        return l;
    }
}

//==============================================================================
DarkKickAudioProcessor::DarkKickAudioProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "STATE", createLayout())
{
    for (int i = 0; i < NumParams; ++i)
        params[i] = apvts.getRawParameterValue (kParamIds[i]);
}

bool DarkKickAudioProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    auto out = l.getMainOutputChannelSet();
    return out == juce::AudioChannelSet::stereo() || out == juce::AudioChannelSet::mono();
}

void DarkKickAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;
    maxBlock = juce::jmax (64, samplesPerBlock);
    mono.setSize (1, maxBlock);

    oversampling = std::make_unique<juce::dsp::Oversampling<float>> (
        1, 2, juce::dsp::Oversampling<float>::filterHalfBandPolyphaseIIR);
    oversampling->initProcessing ((size_t) maxBlock);
    oversampling->reset();
    setLatencySamples (juce::roundToInt (oversampling->getLatencyInSamples()));

    juce::dsp::ProcessSpec spec { sampleRate, (juce::uint32) maxBlock, 1 };
    lowpass.prepare (spec);
    lowpass.setType (juce::dsp::StateVariableTPTFilterType::lowpass);
    lowpass.setResonance (0.707f);
    lowpass.reset();

    dcR = (float) (1.0 - kTwoPi * 15.0 / sampleRate);
    dcX = dcY = 0.0f;
    voice = {};
}

//==============================================================================
void DarkKickAudioProcessor::trigger (int note, float velocity, const float* v)
{
    const double base = v[pKeyTrack] > 0.5f ? juce::MidiMessage::getMidiNoteInHertz (note)
                                            : (double) v[pEndFreq];
    voice.endF = (float) (base * std::pow (2.0, v[pTune] / 12.0));
    voice.vel = velocity;
    voice.t = 0.0;
    voice.ph = voice.fmPh = voice.scPh = voice.disPh = 0.0;
    voice.clickLP = 0.0f;
    voice.active = true;
}

float DarkKickAudioProcessor::renderVoice (const float* v)
{
    if (! voice.active)
        return 0.0f;

    const double t = voice.t;

    // Pitch-Hüllkurve: f = end + (start-end) * exp(-(t/tau)^curve)
    const double pitchTau = juce::jmax (1.0e-4, v[pPitchDecay] * 0.001);
    const double pe = std::exp (-std::pow (t / pitchTau, (double) v[pPitchCurve]));
    const double startF = juce::jmax ((double) voice.endF, (double) v[pStartFreq]);
    const double f = voice.endF + (startF - voice.endF) * pe;

    // Amp-Hüllkurve: Hold + exponentieller Decay
    const double hold = v[pHold] * 0.001;
    const double tau = juce::jmax (1.0e-3, v[pAmpDecay] * 0.001 / kLn1000);
    const double env = t < hold ? 1.0 : std::exp (-(t - hold) / tau);
    const double atk = juce::jmin (1.0, t / 0.0003);

    // Haupt-Oszillator mit FM (Index folgt der Pitch-Hüllkurve -> metallischer Attack)
    voice.fmPh += f * v[pFmRatio] / sr;  voice.fmPh -= std::floor (voice.fmPh);
    voice.ph   += f / sr;                voice.ph   -= std::floor (voice.ph);
    const double main = std::sin (kTwoPi * voice.ph + v[pFmAmount] * pe * std::sin (kTwoPi * voice.fmPh));

    // Screech: gleitender, selbstmodulierter Oszillator -> wird durch die Distortion zum Schrei
    const double scTau = juce::jmax (1.0e-3, v[pScreechDecay] * 0.001 / kLn1000);
    const double scEnv = (1.0 - std::exp (-t / 0.008)) * std::exp (-t / scTau);
    voice.scPh += (double) v[pScreechFreq] * (1.0 + std::exp (-t / 0.04)) / sr;
    voice.scPh -= std::floor (voice.scPh);
    const double sc = std::sin (kTwoPi * voice.scPh + 2.5 * std::sin (kTwoPi * voice.scPh));

    // Dissonanz: Tritonus über dem Kick-Ton -> eklige Intermodulation in der Distortion
    voice.disPh += f * 1.41421356 / sr;  voice.disPh -= std::floor (voice.disPh);
    const double dis = std::sin (kTwoPi * voice.disPh) * env * v[pDissonance] * 0.6;

    // Click: tiefpassgefiltertes Rauschen, sehr kurz
    const float n = rng.nextFloat() * 2.0f - 1.0f;
    const float a = 1.0f - std::exp ((float) (-kTwoPi * v[pClickTone] / sr));
    voice.clickLP += a * (n - voice.clickLP);
    const double click = voice.clickLP * std::exp (-t / 0.0025) * v[pClickLevel] * 2.0;

    double s = main * env + dis + sc * scEnv * v[pScreechLevel] * 0.7 + click;
    s *= atk * (0.4 + 0.6 * voice.vel);

    voice.t += 1.0 / sr;

    const double tailAmp = juce::jmax (env, scEnv * v[pScreechLevel]);
    if (t > hold + 0.01 && tailAmp * driveLin < 0.0002)
        voice.active = false;

    return (float) s;
}

//==============================================================================
void DarkKickAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    const int numCh = buffer.getNumChannels();
    buffer.clear();

    float v[NumParams];
    for (int i = 0; i < NumParams; ++i)
        v[i] = params[i]->load();

    driveLin = juce::Decibels::decibelsToGain (v[pDrive]);
    const int distType = juce::roundToInt (v[pDistType]);
    const float ceilLin = juce::Decibels::decibelsToGain (v[pCeiling]);
    const float outLin = juce::Decibels::decibelsToGain (v[pOutput]);
    lowpass.setCutoffFrequency (juce::jmin (v[pDark], (float) (sr * 0.45)));

    auto it = midi.begin();
    int done = 0;

    while (done < numSamples)
    {
        const int chunk = juce::jmin (maxBlock, numSamples - done);
        float* m = mono.getWritePointer (0);

        for (int n = 0; n < chunk; ++n)
        {
            const int pos = done + n;
            while (it != midi.end() && (*it).samplePosition <= pos)
            {
                const auto msg = (*it).getMessage();
                if (msg.isNoteOn())
                    trigger (msg.getNoteNumber(), msg.getFloatVelocity(), v);
                ++it;
            }
            m[n] = renderVoice (v);
        }

        // Distortion 4x oversampled
        juce::dsp::AudioBlock<float> block (mono.getArrayOfWritePointers(), 1, (size_t) chunk);
        auto up = oversampling->processSamplesUp (block);
        float* u = up.getChannelPointer (0);
        for (size_t i = 0; i < up.getNumSamples(); ++i)
            u[i] = shape (u[i] * driveLin, distType);
        oversampling->processSamplesDown (block);

        for (int n = 0; n < chunk; ++n)
        {
            float y = m[n];
            const float hp = y - dcX + dcR * dcY;   // DC-Blocker
            dcX = y;  dcY = hp;
            y = lowpass.processSample (0, hp);
            y = juce::jlimit (-ceilLin, ceilLin, y) * outLin;

            for (int ch = 0; ch < numCh; ++ch)
                buffer.setSample (ch, done + n, y);
        }
        done += chunk;
    }

    midi.clear();
}

//==============================================================================
int DarkKickAudioProcessor::getNumPrograms() { return kNumPresets; }
const juce::String DarkKickAudioProcessor::getProgramName (int i)
{
    return juce::isPositiveAndBelow (i, kNumPresets) ? kPresets[i].name : "";
}

void DarkKickAudioProcessor::setCurrentProgram (int i)
{
    if (! juce::isPositiveAndBelow (i, kNumPresets))
        return;
    currentProgram = i;
    for (int p = 0; p < NumParams; ++p)
        if (auto* prm = apvts.getParameter (kParamIds[p]))
            prm->setValueNotifyingHost (prm->convertTo0to1 (kPresets[i].v[p]));
}

void DarkKickAudioProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, dest);
}

void DarkKickAudioProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessorEditor* DarkKickAudioProcessor::createEditor()
{
    return new DarkKickEditor (*this);
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new DarkKickAudioProcessor();
}
