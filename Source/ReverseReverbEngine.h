// ReverseReverbEngine.h
// JUCE-free DSP core for the Reverse Reverb effect.
//
// How it works (per overlapping grain, hop = window / 2):
//   1. Take the last W input samples, apply a Hann window.
//   2. Reverse them in time.
//   3. Run the reversed audio through a stereo Freeverb-style reverb.
//   4. Reverse the result again and overlap-add it into the output.
// Because the reverb tail was created on time-reversed audio, after the second
// reversal it becomes a swell that BUILDS UP into each sound.
// To line the swell up with the original sound, the dry signal is delayed by
// the same amount, which is reported to the host as plugin latency.
#pragma once
#include <vector>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <cstdint>

namespace rr
{
// ---------------------------------------------------------------- Freeverb --
class Freeverb
{
public:
    void prepare (double sampleRate)
    {
        static const int combTune[8]    = { 1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617 };
        static const int allpassTune[4] = { 556, 441, 341, 225 };
        const double k = sampleRate / 44100.0;
        const int spread = (int) std::lround (23 * k);
        for (int c = 0; c < 2; ++c)
        {
            for (int i = 0; i < 8; ++i)
                comb[c][i].resize ((int) std::lround (combTune[i] * k) + (c ? spread : 0));
            for (int i = 0; i < 4; ++i)
                ap[c][i].resize ((int) std::lround (allpassTune[i] * k) + (c ? spread : 0));
        }
        clear();
    }

    void setDecay (float room01, float damp01)
    {
        feedback = room01 * 0.28f + 0.70f;   // classic Freeverb mapping
        damp1 = damp01 * 0.4f;
        damp2 = 1.0f - damp1;
    }

    void clear()
    {
        for (int c = 0; c < 2; ++c)
        {
            for (auto& x : comb[c]) x.clear();
            for (auto& x : ap[c])   x.clear();
        }
    }

    inline void process (float inL, float inR, float& outL, float& outR)
    {
        const float in = (inL + inR) * 0.015f;
        float sum[2] = { 0.f, 0.f };
        for (int c = 0; c < 2; ++c)
        {
            for (auto& cf : comb[c])
            {
                float o = cf.buf[cf.pos];
                cf.store = o * damp2 + cf.store * damp1;
                cf.buf[cf.pos] = in + cf.store * feedback;
                if (++cf.pos >= (int) cf.buf.size()) cf.pos = 0;
                sum[c] += o;
            }
            for (auto& a : ap[c])
            {
                float b = a.buf[a.pos];
                float o = -sum[c] + b;
                a.buf[a.pos] = sum[c] + b * 0.5f;
                if (++a.pos >= (int) a.buf.size()) a.pos = 0;
                sum[c] = o;
            }
        }
        outL = sum[0];
        outR = sum[1];
    }

private:
    struct Line
    {
        std::vector<float> buf; int pos = 0; float store = 0.f;
        void resize (int n) { buf.assign ((size_t) std::max (1, n), 0.f); pos = 0; store = 0.f; }
        void clear() { std::fill (buf.begin(), buf.end(), 0.f); pos = 0; store = 0.f; }
    };
    Line comb[2][8];
    Line ap[2][4];
    float feedback = 0.84f, damp1 = 0.2f, damp2 = 0.8f;
};

// ------------------------------------------------------------------ Engine --
class ReverseReverbEngine
{
public:
    static constexpr float wetGain = 1.3f;        // makes wet roughly level-matched to dry (measured with noise)
    static constexpr int   quantum = 64;          // window length is a multiple of this

    void prepare (double sampleRate, double maxWindowSeconds)
    {
        sr = sampleRate;
        maxWindow = quantise ((int) std::ceil (maxWindowSeconds * sr));
        size_t n = 1; while ((int) n < maxWindow + 8) n <<= 1;
        mask = (int) n - 1;
        for (int c = 0; c < 2; ++c) { in[c].assign (n, 0.f); ola[c].assign (n, 0.f); grain[c].assign ((size_t) maxWindow, 0.f); }
        reverb.prepare (sr);
        fadeLen = std::max (16, (int) (0.02 * sr));
        window = 0;
        setWindow (quantise ((int) sr));
        mixSmoothed = mixTarget;
        reset();
    }

    void reset()
    {
        for (int c = 0; c < 2; ++c) { std::fill (in[c].begin(), in[c].end(), 0.f); std::fill (ola[c].begin(), ola[c].end(), 0.f); }
        wpos = rpos = 0;
        hopCounter = window / 2;
        reverb.clear();
    }

    // windowSamples: length of one reverse "grain". Latency reported to host = latencySamples().
    void setParams (int windowSamples, float decay01, float damping01, float width01, float mix01)
    {
        int w = quantise (std::clamp (windowSamples, quantum * 4, maxWindow));
        if (w != window) setWindow (w);
        reverb.setDecay (std::clamp (decay01, 0.f, 1.f), std::clamp (damping01, 0.f, 1.f));
        width = std::clamp (width01, 0.f, 1.f);
        mixTarget = std::clamp (mix01, 0.f, 1.f);
    }

    int latencySamples() const { return window - 1; }
    int windowSamples()  const { return window; }

    void process (float* L, float* R, int numSamples)
    {
        const float smooth = 1.0f - std::exp (-1.0f / (0.01f * (float) sr));
        for (int i = 0; i < numSamples; ++i)
        {
            const float xl = L[i], xr = R[i];
            in[0][(size_t) (wpos & mask)] = xl;
            in[1][(size_t) (wpos & mask)] = xr;

            if (--hopCounter <= 0) { renderGrain(); hopCounter = window / 2; }

            const float dl = in[0][(size_t) ((wpos - (window - 1)) & mask)];
            const float dr = in[1][(size_t) ((wpos - (window - 1)) & mask)];
            ++wpos;

            float wl = ola[0][(size_t) (rpos & mask)], wr = ola[1][(size_t) (rpos & mask)];
            ola[0][(size_t) (rpos & mask)] = 0.f; ola[1][(size_t) (rpos & mask)] = 0.f;
            ++rpos;

            // stereo width on the wet signal (mid/side)
            const float mid = 0.5f * (wl + wr), side = 0.5f * (wl - wr) * width;
            wl = mid + side; wr = mid - side;

            mixSmoothed += (mixTarget - mixSmoothed) * smooth;
            L[i] = dl * (1.f - mixSmoothed) + wl * wetGain * mixSmoothed;
            R[i] = dr * (1.f - mixSmoothed) + wr * wetGain * mixSmoothed;
        }
    }

private:
    int quantise (int x) const { return std::max (quantum, (x / quantum) * quantum); }

    void setWindow (int w)
    {
        window = w;
        hann.resize ((size_t) w);
        for (int i = 0; i < w; ++i)
            hann[(size_t) i] = 0.5f * (1.f - std::cos (6.283185307179586f * (float) i / (float) w));
        for (int c = 0; c < 2; ++c) std::fill (ola[c].begin(), ola[c].end(), 0.f);
        hopCounter = w / 2;
    }

    void renderGrain()
    {
        const int W = window;
        // 1+2: window and reverse the most recent W samples (wpos is the newest sample)
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < W; ++i)
                grain[c][(size_t) (W - 1 - i)] = in[c][(size_t) ((wpos - W + 1 + i) & mask)] * hann[(size_t) i];

        // 3: reverb the reversed audio (in place)
        reverb.clear();
        for (int j = 0; j < W; ++j)
        {
            float ol, orr;
            reverb.process (grain[0][(size_t) j], grain[1][(size_t) j], ol, orr);
            grain[0][(size_t) j] = ol; grain[1][(size_t) j] = orr;
        }

        // 4: reverse back, short fade-in, overlap-add starting at the current read position
        for (int c = 0; c < 2; ++c)
            for (int i = 0; i < W; ++i)
            {
                float f = i < fadeLen ? 0.5f * (1.f - std::cos (3.14159265f * (float) i / (float) fadeLen)) : 1.f;
                ola[c][(size_t) ((rpos + i) & mask)] += grain[c][(size_t) (W - 1 - i)] * f;
            }
    }

    double sr = 44100.0;
    int maxWindow = 0, window = 0, mask = 0, fadeLen = 0, hopCounter = 0;
    int64_t wpos = 0, rpos = 0;
    float width = 1.f, mixTarget = 0.5f, mixSmoothed = 0.5f;
    std::vector<float> in[2], ola[2], grain[2], hann;
    Freeverb reverb;
};
} // namespace rr
