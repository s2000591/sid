#include "PluginProcessor.h"
#include "PluginEditor.h"
#include "Presets.h"
#include <juce_audio_formats/juce_audio_formats.h>

SidProcessor::SidProcessor()
    : AudioProcessor (BusesProperties().withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "SID", sd::createLayout())
{
    for (auto& n : borrowedKit) n = -1;
    for (auto& n : shownNote) n = -1;
    for (auto& n : shownHeld) n = -1;
    for (auto& n : shownTable) n = -1;
    for (auto& n : shownFilter) n = -1;
    for (auto& n : shownArp) n = -1;
    for (auto& n : shownPulse) n = -1;
    for (int k = 0; k < sd::kDigiSlots; ++k) rebuildDigi (k);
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
    hostMuted=false;
    fallbackBeat=0;
    engine.prepare (sampleRate);
    beatDirty = true;
    for (int k = 0; k < 2; ++k) { for (int ch = 0; ch < 2; ++ch) post[k][ch].prepare (sampleRate, 0x51d0u + (uint32_t) (k + 2 * ch)); postType[k] = -2; }
    echo.prepare (sampleRate, 2.5);
    dirt[0].prepare (sampleRate);
    dirt[1].prepare (sampleRate, 0x13579bdu);
    echo.setFilters (120.0, 6000.0);
    safety.prepare (sampleRate);
    for (auto* b : { &bufL, &bufR }) b->assign ((size_t) juce::jmax (512, samplesPerBlock), 0.0f);
    textsDirty = true;
}

sd::Pattern SidProcessor::getPattern() const
{
    return sd::Pattern::decode (apvts.state.getProperty ("song").toString().toStdString());
}
void SidProcessor::setPattern (const sd::Pattern& a)
{
    apvts.state.setProperty ("song", juce::String (a.encode()), nullptr);
}
void SidProcessor::readPattern()
{
    const auto a=getPattern();
    const juce::SpinLock::ScopedLockType lock (textLock);
    pendingPattern=a;
    songDirty=true;
    ++songRevision;
}

sd::Beat SidProcessor::getBeat() const
{
    return sd::Beat::decode (apvts.state.getProperty ("tracker").toString().toStdString());
}

void SidProcessor::setBeat (const sd::Beat& b)
{
    apvts.state.setProperty ("tracker", juce::String (b.encode()), nullptr);
}

void SidProcessor::readBeat()
{
    const auto b = getBeat();
    const juce::SpinLock::ScopedLockType lock (textLock);
    pendingBeat = b;
    beatDirty = true;
}

void SidProcessor::valueTreePropertyChanged (juce::ValueTree& t, const juce::Identifier& id)
{
    const auto n = id.toString();
    if (t == apvts.state && n == "song") readPattern();
    if (t == apvts.state && n == "tracker") readBeat();
    if (t == apvts.state && n.startsWith ("digi") && n.endsWith ("_data")) rebuildDigi (n.substring (4).getIntValue() - 1);
    if (t == apvts.state && (n.endsWith ("_bits") || n.endsWith ("_table") || n.endsWith ("_chord") || n.endsWith ("_ftable") || n.endsWith ("_ptable") || n.endsWith ("_atable"))) reparseTexts();
}

// ---------------------------------------------------------------------------------------------------------------
// DIGI: projektissa ominaisuudet "digi1_data" (base64, 8 bittiä), "digi1_rate" ja "digi1_name"
static juce::String digiKey (int slot, const char* what) { return "digi" + juce::String (slot + 1) + "_" + what; }

void SidProcessor::rebuildDigi (int slot)
{
    if (slot < 0 || slot >= sd::kDigiSlots) return;
    auto smp = std::make_shared<sd::DigiSample>();
    juce::MemoryBlock mb;
    const auto text = apvts.state.getProperty (digiKey (slot, "data"), "").toString();
    if (text.isNotEmpty() && mb.fromBase64Encoding (text) && mb.getSize() > 0)
    {
        const auto* d = static_cast<const int8_t*> (mb.getData());
        smp->data.assign (d, d + juce::jmin (mb.getSize(), (size_t) (sd::kDigiMaxSeconds * sd::kDigiStoreRate) + 1));
        smp->rate = juce::jlimit (1000.0, 48000.0, (double) apvts.state.getProperty (digiKey (slot, "rate"), 11025.0));
        smp->name = apvts.state.getProperty (digiKey (slot, "name"), "Sample").toString().toStdString();
    }
    else *smp = sd::factoryDigi (slot);
    std::shared_ptr<const sd::DigiSample> old;   // vapautuu lukon ulkopuolella
    const juce::SpinLock::ScopedLockType l (textLock);
    old = std::move (pendingDigi[(size_t) slot]);
    pendingDigi[(size_t) slot] = smp;
    uiDigi[(size_t) slot] = smp;
    digiChanged[(size_t) slot] = true;
    digiDirty = true;
}

std::shared_ptr<const sd::DigiSample> SidProcessor::digiSample (int slot) const { return uiDigi[(size_t) juce::jlimit (0, sd::kDigiSlots - 1, slot)]; }
bool SidProcessor::digiIsFactory (int slot) const { return apvts.state.getProperty (digiKey (slot, "data"), "").toString().isEmpty(); }

bool SidProcessor::loadDigi (int slot, const juce::File& file, juce::String& error)
{
    juce::AudioFormatManager fm;
    fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> rdr (fm.createReaderFor (file));
    if (rdr == nullptr || rdr->lengthInSamples <= 0 || rdr->sampleRate <= 0) { error = "can't read " + file.getFileName(); return false; }
    const int len = (int) juce::jmin (rdr->lengthInSamples, (juce::int64) (sd::kDigiMaxSeconds * rdr->sampleRate));
    juce::AudioBuffer<float> b (juce::jmax (1, (int) rdr->numChannels), len);
    if (! rdr->read (&b, 0, len, 0, true, true)) { error = "can't read " + file.getFileName(); return false; }
    // mono, taajuus alas keskiarvolla, huippu täyteen: neljään bittiin ei mahdu hiljaista samplea
    const double rate = juce::jmin (rdr->sampleRate, sd::kDigiStoreRate), step = rdr->sampleRate / rate;
    const int n = juce::jmax (1, (int) (len / step));
    std::vector<float> x ((size_t) n);
    float peak = 0;
    for (int i = 0; i < n; ++i)
    {
        const int a = juce::jmin (len - 1, (int) (i * step)), e = juce::jlimit (a + 1, len, (int) ((i + 1) * step));
        float sum = 0;
        for (int c = 0; c < b.getNumChannels(); ++c) for (int k = a; k < e; ++k) sum += b.getSample (c, k);
        x[(size_t) i] = sum / (float) ((e - a) * b.getNumChannels());
        peak = juce::jmax (peak, std::abs (x[(size_t) i]));
    }
    if (! (peak > 1.0e-5f) || ! std::isfinite (peak)) { error = file.getFileName() + " is silent"; return false; }
    juce::MemoryBlock mb ((size_t) n);
    for (int i = 0; i < n; ++i) static_cast<int8_t*> (mb.getData())[i] = (int8_t) juce::roundToInt (127.0f * x[(size_t) i] / peak);
    apvts.state.setProperty (digiKey (slot, "name"), file.getFileNameWithoutExtension(), nullptr);
    apvts.state.setProperty (digiKey (slot, "rate"), rate, nullptr);
    apvts.state.setProperty (digiKey (slot, "data"), mb.toBase64Encoding(), nullptr);   // viimeisenä: käynnistää muunnoksen
    return true;
}
void SidProcessor::clearDigi (int slot) { apvts.state.setProperty (digiKey (slot, "data"), "", nullptr); }

static const char* kTextSuffix[] = { "_table", "_chord", "_ftable", "_ptable", "_atable" };

void SidProcessor::reparseTexts()
{
    std::array<sd::BitProgram,3> bits;
    std::array<sd::Table, 3> tb;
    std::array<sd::ArpTable, 3> at;
    std::array<sd::Chord, 3> ch;
    std::array<sd::FilterTable, 3> ft;
    std::array<sd::PulseTable, 3> pt;
    for (int i = 0; i < 3; ++i)
    {
        std::string error;
        sd::BitProgram::parse(bitText(i).toStdString(),bits[i]);
        at[(size_t) i] = sd::parseArpTable (getTextK (i, 4).toStdString(), error);
        errors[(size_t) i * 5 + 4] = juce::String (error);
        tb[(size_t) i] = sd::parseTable (getTextK (i, 0).toStdString());
        ch[(size_t) i] = sd::parseChord (getTextK (i, 1).toStdString());
        ft[(size_t) i] = sd::parseFilterTable (getTextK (i, 2).toStdString());
        errors[(size_t) i * 5] = tb[(size_t) i].ok ? juce::String() : juce::String (tb[(size_t) i].error);
        errors[(size_t) i * 5 + 1] = ch[(size_t) i].ok ? juce::String() : juce::String ("use numbers like 0 4 7, or J47");
        errors[(size_t) i * 5 + 2] = ft[(size_t) i].ok ? juce::String() : juce::String (ft[(size_t) i].error);
        pt[(size_t) i] = sd::parsePulseTable (getTextK (i, 3).toStdString());
        errors[(size_t) i * 5 + 3] = pt[(size_t) i].ok ? juce::String() : juce::String (pt[(size_t) i].error);
    }
    const juce::SpinLock::ScopedLockType l (textLock);
    pendingBits=bits;
    pendingTable = tb;
    pendingArp = at;
    pendingChord = ch;
    pendingFilter = ft;
    pendingPulse = pt;
    textsDirty = true;
}

void SidProcessor::setTextK (int i, int kind, const juce::String& text)
{
    apvts.state.setProperty ("i" + juce::String (i + 1) + kTextSuffix[juce::jlimit (0, 4, kind)], text, nullptr);
}
juce::String SidProcessor::getTextK (int i, int kind) const
{
    return apvts.state.getProperty ("i" + juce::String (i + 1) + kTextSuffix[juce::jlimit (0, 4, kind)], kind == 1 ? "0 4 7" : "").toString();
}
juce::String SidProcessor::textErrorK (int i, int kind) const { return errors[(size_t) i * 5 + (size_t) juce::jlimit (0, 4, kind)]; }

void SidProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer& midi)
{
    juce::ScopedNoDenormals nd;
    const int n = buffer.getNumSamples();
    if ((int) bufL.size() < n) { bufL.resize ((size_t) n); bufR.resize ((size_t) n); }   // varmuuden vuoksi (isäntä lupasi pienemmän)

    if (textsDirty)
    {
        const juce::SpinLock::ScopedTryLockType l (textLock);
        if (l.isLocked())
        {
            for (int i = 0; i < 3; ++i) { instr[i].sidx.bits.program=pendingBits[i]; instr[(size_t) i].atable = pendingArp[(size_t) i]; instr[(size_t) i].table = pendingTable[(size_t) i]; instr[(size_t) i].chord = pendingChord[(size_t) i]; instr[(size_t) i].ftable = pendingFilter[(size_t) i]; instr[(size_t) i].ptable = pendingPulse[(size_t) i]; }
            textsDirty = false;
        }
    }
    if (digiDirty)
    {
        const juce::SpinLock::ScopedTryLockType l (textLock);
        if (l.isLocked())
        {
            for (size_t k = 0; k < digiChanged.size(); ++k)
                if (digiChanged[k]) { engine.setDigi ((int) k, pendingDigi[k].get()); std::swap (liveDigi[k], pendingDigi[k]); digiChanged[k] = false; }
            digiDirty = false;
        }
    }
    engine.setGlobal (rd.global());
    if (beatDirty)
    {
        const juce::SpinLock::ScopedTryLockType lock (textLock);
        if (lock.isLocked()) { engine.setBeat (pendingBeat); beatDirty = false; }
    }
    if (! beatDirty)
    {
        const int command = beatCommand.exchange (0);
        if (command) engine.runBeat (command > 0);
        const int kit = previewDrum.exchange (-1);
        if (kit >= 0) engine.auditionHit (kit);
    }
    for (int i = 0; i < 3; ++i) { rd.instr (i, instr[(size_t) i]); engine.setInstr (i, instr[(size_t) i]); }

    if(songDirty)
    {
        const juce::SpinLock::ScopedTryLockType lock (textLock);
        if(lock.isLocked()) { engine.setPattern(pendingPattern); songDirty=false; }
    }
    double bpm=120, ppq=0;
    bool running=false, positioned=false, connected=false;
    if(auto* ph=getPlayHead())
        if(auto pos=ph->getPosition())
        {
            connected=true;
            running=pos->getIsPlaying();
            if(auto b=pos->getBpm(); b && std::isfinite(*b) && *b>1 && *b<=999) bpm=*b;
            if(auto q=pos->getPpqPosition(); q && std::isfinite(*q) && std::abs(*q)<1.e10)
            { ppq=*q; positioned=true; }
        }
    const bool sync=rd.g.hostsync.b();
    const int cmd=songDirty ? 0:songCommand.exchange(0);
    const int preview=songDirty ? 0:songPreview.exchange(0);
    if(sync && running)
    {
        if(cmd==-1) hostMuted=true;
        if(cmd>0 || cmd==-2) hostMuted=false;
        if(hostMuted) engine.stopPattern();
        else if(!songDirty || engine.hosted())
            engine.syncHost(positioned ? ppq:fallbackBeat,bpm,rd.g.hostlpb.i(),n);
        fallbackBeat=(positioned ? ppq:fallbackBeat)+n*bpm/(60*fs);
    }
    else
    {
        if(engine.hosted() || cmd<0) engine.stopPattern();
        hostMuted=false;
        fallbackBeat=0;
        if(cmd>0) engine.startPattern(((cmd-1)/64)%4,(cmd-1)%64,cmd>256);
        else if(preview>0) engine.previewCell(preview/256,preview%256);
    }
    clockState=!sync ? 0:!connected ? 1:!running ? 2:hostMuted ? 3:positioned ? 4:5;
    clockBpm=juce::roundToInt(bpm*10);

    if (const int a = audition.exchange (-1); a >= 0) engine.playDigi (a);

    // MIDI näytetarkasti: renderöidään tapahtumien välit
    int done = 0;
    for (const auto meta : midi)
    {
        const auto m = meta.getMessage();
        const int at = juce::jlimit (0, n, meta.samplePosition);
        if (at > done) { engine.process (bufL.data() + done, bufR.data() + done, at - done, bpm); done = at; }
        if (m.isNoteOn()) engine.noteOn (m.getChannel(), m.getNoteNumber(), m.getFloatVelocity());
        else if (m.isNoteOff()) engine.noteOff (m.getChannel(), m.getNoteNumber());
        else if (m.isPitchWheel()) engine.pitchBend ((m.getPitchWheelValue() - 8192) / 8192.0);
        else if (m.isControllerOfType (1)) engine.modWheel (m.getControllerValue() / 127.0);
        else if (m.isSustainPedalOn()) engine.sustain (m.getChannel(), true);
        else if (m.isSustainPedalOff()) engine.sustain (m.getChannel(), false);
        else if (m.isAllNotesOff() || m.isAllSoundOff()) engine.allNotesOff();
    }
    if (done < n) engine.process (bufL.data() + done, bufR.data() + done, n - done, bpm);

    // tästä eteenpäin oikea kanava lasketaan vain 2SID-stereossa
    const int nch = engine.isStereo() ? 2 : 1;
    float* const ch[2] = { bufL.data(), bufR.data() };

    // DIRT: C64:n äänipolku piirin jälkeen
    {
        const float gr = rd.g.dirt_grit, hu = rd.g.dirt_hum, no = rd.g.dirt_noise, to = rd.g.dirt_tone, cr = rd.g.dirt_crush;
        if (gr > 0 || hu > 0 || no > 0 || to < 19999.0f || cr > 0)
            for (int c = 0; c < nch; ++c)
            {
                dirt[c].set (gr, hu, no, to, cr);
                for (int i = 0; i < n; ++i) ch[c][i] = dirt[c].process (ch[c][i]);
            }
    }

    // jälkisuotimet A ja B kirjastosta
    for (int k = 0; k < 2; ++k)
    {
        const auto& g = rd.g;
        const int t = (k == 0 ? g.fa_type : g.fb_type).i() - 1;
        if (t < 0) continue;
        if (t != postType[k]) { for (auto& f : post[k]) f.setType (t); postType[k] = t; }
        for (int c = 0; c < nch; ++c)
        {
            post[k][c].set (k == 0 ? g.fa_cut : g.fb_cut, k == 0 ? g.fa_res : g.fb_res, k == 0 ? g.fa_drive : g.fb_drive, k == 0 ? g.fa_char : g.fb_char, 0.3);
            for (int i = 0; i < n; ++i) ch[c][i] = (float) post[k][c].process (ch[c][i]);
        }
    }
    if (nch == 1) std::copy (bufL.begin(), bufL.begin() + n, bufR.begin());

    // kaiku (ping-pong), lähtö ja turvaketju
    const double beats = sd::delayBeats (rd.g.dly_time.i());
    const double secs = beats > 0 ? beats * 60.0 / bpm : -beats / 50.125;
    const float mixAmt = rd.g.dly_mix;
    echo.setMode (rd.g.dly_spread > 0.05f ? 1 : 0);
    echo.set (juce::jlimit (0.01, 2.4, secs), 1.0, rd.g.dly_fb, mixAmt);
    const float g = juce::Decibels::decibelsToGain ((float) rd.g.gain) * 1.05f;
    auto* L = buffer.getWritePointer (0);
    auto* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
    for (int i = 0; i < n; ++i)
    {
        float l = bufL[(size_t) i] * g, r = bufR[(size_t) i] * g;
        if (mixAmt > 0.0005f) echo.process (l, r);
        bufL[(size_t) i] = l;
        bufR[(size_t) i] = r;
    }
    safety.process (bufL.data(), bufR.data(), n);
    for (int i = 0; i < n; ++i)
    {
        if (R) { L[i] = bufL[(size_t) i]; R[i] = bufR[(size_t) i]; }
        else L[i] = nch == 1 ? bufL[(size_t) i] : 0.5f * (bufL[(size_t) i] + bufR[(size_t) i]);
    }

    // näyttö
    shownVoices = (engine.patternPosition() >= 0 || engine.global().mode == sd::mPoly) ? engine.activeVoices() : 3;   // 2SID:n toinen piiri soittaa samat nuotit
    for (int i = 0; i < 3; ++i) { shownArp[(size_t) i] = engine.arpTablePos (i); shownTable[(size_t) i] = engine.tablePos (i); shownFilter[(size_t) i] = engine.filterPos (i); shownPulse[(size_t) i] = engine.pulsePos (i); }
    songCursor=engine.patternPosition();
    beatRow = engine.beatPosition();
    beatRunning = engine.manualRunning();
    for (int k = 0; k < 3; ++k) borrowedKit[k] = engine.borrowedKit (k);
    shownDigi = engine.digiPlaying();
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
            // Vanha projekti voi aueta uuden presetin päälle. Puuttuva kytkin on aina pois.
            for (int i = 0; i < 3; ++i)
                for (auto key : { "vibtri", "pwmirror", "pulsespeed", "filterspeed" })
                {
                    const auto id = sd::ip (i, key);
                    if (! st.getChildWithProperty ("id", id).isValid())
                        st.appendChild (juce::ValueTree ("PARAM", { { "id", id }, { "value", 0.0f } }), nullptr);
                }
            auto ensure=[&](juce::String id,float value)
            {
                if(!st.getChildWithProperty("id",id).isValid())
                    st.appendChild(juce::ValueTree("PARAM",{{"id",id},{"value",value}}),nullptr);
            };
            ensure("hostsync",0); ensure("hostlpb",4); ensure("sidx",0); ensure("sidxfb",0); ensure("sidxtune",.48f);
            for(int i=0;i<3;++i)
                for(auto key:{"swarm","xfm","xram","xmorph"}) ensure(sd::ip(i,key),0);
            for(int i=0;i<64;i++) ensure(sd::ramId(i),float(sd::WaveRam::factory(i)));
            for(auto key:{"xdrift","xbleed","xdac","xsag","xclock"}) ensure(key,0);
            for(int i=0;i<3;i++)
            {
                ensure(sd::ip(i,"xrate"),8);
                for(auto key:{"xdepth","xbend","xrot"}) ensure(sd::ip(i,key),0);
            }
            songPreview=0;
            songCommand=-2;
            beatCommand = -1;
            previewDrum = -1;
            apvts.replaceState (st);
            readBeat();
            readPattern();
            apvts.state.addListener (this);
            reparseTexts();
            for (int k = 0; k < sd::kDigiSlots; ++k) rebuildDigi (k);
        }
}

#ifndef SD_NO_PLUGIN_ENTRY
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new SidProcessor(); }
#endif
