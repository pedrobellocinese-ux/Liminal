#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// DSP di Liminal, senza dipendenze da JUCE.
struct LiminalDsp
{
    static constexpr double twoPi = 6.283185307179586;
    static constexpr double baseDelay = 4.0;

    double sr = 44100.0, phase = 0.0, periodMs = 500.0, smooth = 0.0;
    float env = 0.0f, level = 0.0f, attack = 0.0f, release = 0.0f;
    std::vector<float> buf[2];
    int size = 0, pos = 0;
    uint32_t seed = 0x1234567;

    void prepare (double sampleRate, double startPeriodMs, float startLevel)
    {
        sr = sampleRate;
        size = (int) (sr * 0.05) + 8;   // 50 ms, abbondante
        for (auto& b : buf) b.assign ((size_t) size, 0.0f);
        pos = 0; phase = 0.0; env = 0.0f;
        periodMs = startPeriodMs; level = startLevel;
        smooth  = 1.0 - std::exp (-1.0 / (0.2 * sr));
        attack  = (float) (1.0 - std::exp (-1.0 / (0.002 * sr)));
        release = (float) (1.0 - std::exp (-1.0 / (0.080 * sr)));
    }

    float noise()
    {
        seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5;
        return (float) seed / 2147483648.0f - 1.0f;
    }

    // Interpolazione cubica (Hermite)
    float read (int ch, double delay) const
    {
        double r = pos - delay;
        while (r < 0) r += size;
        const int i = (int) r;
        const float f = (float) (r - i);
        const float a = buf[ch][(size_t) ((i - 1 + size) % size)], b = buf[ch][(size_t) (i % size)];
        const float c = buf[ch][(size_t) ((i + 1) % size)],        d = buf[ch][(size_t) ((i + 2) % size)];
        return b + 0.5f * f * (c - a + f * (2*a - 5*b + 4*c - d + f * (3*(b - c) + d - a)));
    }

    void process (float** data, int channels, int n, double targetMs, float targetLevel)
    {
        const double k = std::pow (2.0, 20.0 / 1200.0) - 1.0;   // 20 cent

        for (int s = 0; s < n; ++s)
        {
            periodMs += smooth * (targetMs - periodMs);
            level += (float) smooth * (targetLevel - level);

            const double periodSamples = periodMs * 0.001 * sr;
            // il pitch dipende dalla derivata del ritardo: 0 > -20 > 0 > +20 > 0
            const double delay = baseDelay + k * periodSamples / twoPi * (1.0 - std::cos (twoPi * phase));

            float wet[2] = { 0, 0 }, peak = 0;
            for (int ch = 0; ch < channels; ++ch)
            {
                buf[ch][(size_t) pos] = data[ch][s];
                wet[ch] = read (ch, delay);
                peak = std::max (peak, std::abs (wet[ch]));
            }

            // il rumore segue il volume del suono
            env += (peak > env ? attack : release) * (peak - env);

            for (int ch = 0; ch < channels; ++ch)
                data[ch][s] = wet[ch] + noise() * env * level;

            pos = (pos + 1) % size;
            phase += 1.0 / periodSamples;
            if (phase >= 1.0) phase -= 1.0;
        }
    }
};
