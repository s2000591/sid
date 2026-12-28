#pragma once
#include <cassert>
#include "EngineSettings.h"
#include "Pattern.h"
#include "../lib/kirjasto/include/Classics.h"

namespace sd
{
// One persistent signal path per physical chip. No transport or register writes.
class ChipMixer
{
public:
    static constexpr int blockSize = 32;
    struct Tap
    {
        const SidXSettings* settings = nullptr;
        double phase = 0, hz = 0, env = 0, width = .5;
    };
    using Taps = std::array<Tap, 3>;
    struct Gains { float left, right; };

    void prepare(double rate, unsigned seed)
    {
        fs = rate;
        slew = 1 - std::exp(-200/fs);
        pole = 1 - std::exp(-220/fs);
        lp.prepare(fs, seed);
        clearVoices();
    }

    void reset()
    {
        lp.reset();
        clearVoices();
    }

    bool needsPhase(int k, bool on) const { return on || voices[k].crossLevel > 0; }
    bool hasTail() const
    {
        return !voices[0].silent() || !voices[1].silent() || !voices[2].silent();
    }

    static Gains gains(int chip, int count, bool pattern, bool stereo, const Global& g)
    {
        if (pattern && count > 1)
        {
            const float pan = chip == 0 ? -.38f : chip == 1 ? .38f : 0.f;
            const float gain = 1.f / std::sqrt(float(count));
            return {gain*(1-pan), gain*(1+pan)};
        }
        if (!stereo) return {1,1};
        const float w = float(std::clamp(g.width, 0., 1.));
        const float nearGain = g.mode == mPoly ? 1.f : .5f*(1.f+w);
        const float farGain = g.mode == mPoly ? 1.f-w : .5f*(1.f-w);
        return (chip&1) ? Gains{farGain,nearGain} : Gains{nearGain,farGain};
    }

    void mix(const short* dry, const Taps& taps, const Global& g, Pattern::LP filter,
             Gains pan, float* left, float* right, int n)
    {
        assert(n > 0 && n <= blockSize);
        float extra[blockSize] {};
        for (int k = 0; k < 3; ++k)
        {
            auto& osc = voices[k];
            if (!g.sidxOn && osc.silent()) continue;
            const auto& v = taps[k];
            const auto& src = taps[(k+2)%3];
            assert(v.settings);
            const Neighbour mod{src.phase, src.hz, src.env, v.width};
            osc.add(extra, n, fs, v.hz, v.env*g.vol/15., *v.settings, g.sidxOn, mod, &g.waveRam, g.wear);
        }

        const bool wet = filter.mode != 0;
        const double target = 60*std::exp2(filter.cutoff*.08);
        if (wet)
        {
            if (amount == 0) { lp.reset(); cutoff = target; }
            lp.setVariant(filter.mode-1);
            lp.setResonance(filter.resonance*.008);
            lp.setDrive(filter.drive*.01);
        }
        const double send = g.sidxOn ? g.sidxFeedback : 0;
        const double tune = 110*std::exp2(5*g.sidxTune);
        for (int i = 0; i < n; ++i)
        {
            float x = float(dry[i]) * (1.f/32768.f) + extra[i];
            x = supply.process(x, g.wear, g.sidxOn, slew);
            if (send > 0 || feedback.gain > 0)
                x = feedback.process(x, send, tune, fs, slew, pole);
            if (wet || amount > 0)
            {
                amount = std::clamp(amount + float((wet ? 200 : -200)/fs), 0.f, 1.f);
                cutoff += (target-cutoff)*slew;
                lp.setCutoff(cutoff);
                x += amount*(.5f*lp.process(2*x)-x);
            }
            left[i] += x*pan.left;
            right[i] += x*pan.right;
        }
    }

private:
    void clearVoices()
    {
        voices = {};
        feedback = {};
        supply = {};
        amount = 0;
        cutoff = 2000;
    }
    std::array<SidXVoice,3> voices {};
    FilterReturn feedback;
    Supply supply;
    kh::Korg35 lp;
    float amount = 0;
    double fs = 48000, slew = 0, pole = 0, cutoff = 2000;
};
}
