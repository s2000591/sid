#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"

SidProcessor::SidProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SID", sd::createLayout())
{
    for (auto& n : shownNote) n = -1;
    for (auto& n : shownHeld) n = -1;
    apvts.state.addListener (this);
    sd::applyPreset (apvts, 0);
    reparseTexts();
}
SidProcessor::~SidProcessor() { apvts.state.removeListener (this); }

bool SidProcessor::isBusesLayoutSupported (const BusesLayout& l) const
{
    return l.getMainOutputChannelSet() == juce::AudioChannelSet::stereo() || l.getMainOutputChannelSet() == juce::AudioChannelSet::mono();
}

void SidProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    fs = sampleRate;
    engine.prepare (sampleRate);
    for (int k = 0; k < 2; ++k) { post[k].prepare (sampleRate, 0x51d0u + (uint32_t) k); postType[k] = -2; }
    echo.prepare (sampleRate, 2.5);
    dirt.prepare (sampleRate);
    echo.setFilters (120.0, 6000.0);
    safety.prepare (sampleRate);
    mono.assign ((size_t) juce::jmax (512, samplesPerBlock), 0.0f);
    textsDirty = true;
}

void SidProcessor::valueTreePropertyChanged (juce::ValueTree& t, const juce::Identifier& id)
{
    const auto n = id.toString();
    if (t == apvts.state && (n.endsWith ("_table") || n.endsWith ("_chord") || n.endsWith ("_ftable"))) reparseTexts();
}

static const char* kTextSuffix[] = { "_table", "_chord", "_ftable" };

void SidProcessor::reparseTexts()
{
    std::array<sd::Table, 3> tb;
    std::array<sd::Chord, 3> ch;
    std::array<sd::FilterTable, 3> ft;
    for (int i = 0; i < 3; ++i)
    {
        tb[(size_t) i] = sd::parseTable (getTextK (i, 0).toStdString());
        ch[(size_t) i] = sd::parseChord (getTextK (i, 1).toStdString());
        ft[(size_t) i] = sd::parseFilterTable (getTextK (i, 2).toStdString());
        errors[(size_t) i * 3] = tb[(size_t) i].ok ? juce::String() : juce::String (tb[(size_t) i].error);
        errors[(size_t) i * 3 + 1] = ch[(size_t) i].ok ? juce::String() : juce::String ("use numbers like 0 4 7, or J47");
        errors[(size_t) i * 3 + 2] = ft[(size_t) i].ok ? juce::String() : juce::String (ft[(size_t) i].error);
    }
    const juce::SpinLock::ScopedLockType l (textLock);
    pendingTable = tb;
    pendingChord = ch;
    pendingFilter = ft;
    textsDirty = true;
}

void SidProcessor::setTextK (int i, int kind, const juce::String& text)
{
    apvts.state.setProperty ("i" + juce::String (i + 1) + kTextSuffix[juce::jlimit (0, 2, kind)], text, nullptr);
}
juce::String SidProcessor::getTextK (int i, int kind) const
{
    return apvts.state.getProperty ("i" + juce::String (i + 1) + kTextSuffix[juce::jlimit (0, 2, kind)], kind == 1 ? "0 4 7" : "").toString();
}
juce::String SidProcessor::textErrorK (int i, int kind) const { return errors[(size_t) i * 3 + (size_t) juce::jlimit (0, 2, kind)]; }

void SidProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    if ((int) mono.size() < n) mono.resize ((size_t) n);   // varmuuden vuoksi (isäntä lupasi pienemmän)

    if (textsDirty)
    {
        const juce::SpinLock::ScopedTryLockType l (textLock);
        if (l.isLocked())
        {
            for (int i = 0; i < 3; ++i) { instr[(size_t) i].table = pendingTable[(size_t) i]; instr[(size_t) i].chord = pendingChord[(size_t) i]; instr[(size_t) i].ftable = pendingFilter[(size_t) i]; }
            textsDirty = false;
        }
    }
    const sd::Reader rd { apvts };
    engine.setGlobal (rd.global());
    for (int i = 0; i < 3; ++i) { rd.instr (i, instr[(size_t) i]); engine.setInstr (i, instr[(size_t) i]); }

    double bpm = 120.0;
    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto b = pos->getBpm()) bpm = *b;

    // MIDI näytetarkasti: renderöidään tapahtumien välit
    int done = 0;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int at = juce::jlimit (0, n, meta.samplePosition);
        if (at > done) { engine.process (mono.data() + done, at - done, bpm); done = at; }
        if (m.isNoteOn()) engine.noteOn (m.getChannel(), m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff (m.getChannel(), m.getNoteNumber());
        else if (m.isPitchWheel()) engine.pitchBend ((m.getPitchWheelValue() - 8192) / 8192.0);
        else if (m.isControllerOfType (1)) engine.modWheel (m.getControllerValue() / 127.0);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    }
    if (done < n) engine.process (mono.data() + done, n - done, bpm);

    // DIRT: C64:n äänipolku piirin jälkeen
    {
        const float gr = rd.v ("dirt_grit"), hu = rd.v ("dirt_hum"), no = rd.v ("dirt_noise"), to = rd.v ("dirt_tone"), cr = rd.v ("dirt_crush");
        if (gr > 0 || hu > 0 || no > 0 || to < 19999.0f || cr > 0)
        {
            dirt.set (gr, hu, no, to, cr);
            for (int i = 0; i < n; ++i) mono[(size_t) i] = dirt.process (mono[(size_t) i]);
        }
    }

    // jälkisuotimet A ja B kirjastosta
    for (int k = 0; k < 2; ++k)
    {
        const juce::String px = k == 0 ? "fa_" : "fb_";
        const int t = rd.iv (px + "type") - 1;
        if (t < 0) continue;
        if (t != postType[k]) { post[k].setType (t); postType[k] = t; }
        post[k].set (rd.v (px + "cut"), rd.v (px + "res"), rd.v (px + "drive"), rd.v (px + "char"), 0.3);
        for (int i = 0; i < n; ++i) mono[(size_t) i] = (float) post[k].process (mono[(size_t) i]);
    }

    // kaiku (ping-pong), lähtö ja turvaketju
    const double beats = sd::delayBeats (rd.iv ("dly_time"));
    const double secs = beats > 0 ? beats * 60.0 / bpm : -beats / 50.125;
    const float mixAmt = rd.v ("dly_mix");
    echo.setMode (rd.v ("dly_spread") > 0.05f ? 1 : 0);
    echo.set (juce::jlimit (0.01, 2.4, secs), 1.0, rd.v ("dly_fb"), mixAmt);
    const float g = juce::Decibels::decibelsToGain (rd.v ("gain")) * 1.05f;
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int i = 0; i < n; ++i)
    {
        float l = mono[(size_t) i] * g, r = l;
        if (mixAmt > 0.0005f) echo.process (l, r);
        L[i] = l;
        if (R) R[i] = r;
    }
    if (R) safety.process (L, R, n);
    else { std::vector<float> tmp (L, L + n); safety.process (L, tmp.data(), n); }

    // näyttö
    shownVoices = engine.activeVoices();
    for (int v = 0; v < sd::kMaxVoices; ++v) shownNote[(size_t) v] = engine.displayNote (v);
    const int hn = engine.numHeld (0);
    shownHeldN = hn;
    for (int i = 0; i < 16; ++i) shownHeld[(size_t) i] = i < hn ? engine.heldNote (0, i) : -1;
}

int SidProcessor::getNumPrograms() { return (int) sd::presets().size(); }
void SidProcessor::setCurrentProgram (int index)
{
    currentProgram = juce::jlimit (0, getNumPrograms() - 1, index);
    sd::applyPreset (apvts, currentProgram);
}
const juce::String SidProcessor::getProgramName (int index)
{
    return sd::presets()[(size_t) juce::jlimit (0, getNumPrograms() - 1, index)].name;
}

void SidProcessor::getStateInformation (juce::MemoryBlock& dest)
{
    auto st = apvts.copyState();
    st.setProperty ("program", currentProgram, nullptr);
    if (auto xml = st.createXml()) copyXmlToBinary (*xml, dest);
}
void SidProcessor::setStateInformation (const void* data, int size)
{
    if (auto xml = getXmlFromBinary (data, size))
        if (xml->hasTagName (apvts.state.getType()))
        {
            auto st = juce::ValueTree::fromXml (*xml);
            currentProgram = st.getProperty ("program", 0);
            apvts.replaceState (st);
            apvts.state.addListener (this);
            reparseTexts();
        }
}

#ifndef SD_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SidProcessor(); }
#endif
