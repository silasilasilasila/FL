#include "../Source/ReverseReverbEngine.h"
#include <cstdio>
#include <random>
using namespace rr;

static std::vector<float> run (int block, const std::vector<float>& x, int windowSamples, float mix)
{
    ReverseReverbEngine e; e.prepare (44100.0, 5.0);
    e.setParams (windowSamples, 0.8f, 0.4f, 1.f, mix);
    std::vector<float> L = x, R = x;
    for (size_t i = 0; i < L.size(); i += (size_t) block)
    { int n = (int) std::min<size_t> ((size_t) block, L.size() - i); e.process (&L[i], &R[i], n); }
    return L;
}

int main()
{
    const int sr = 44100, N = sr * 10;
    std::mt19937 rng (1); std::uniform_real_distribution<float> d (-1.f, 1.f);
    std::vector<float> x (N, 0.f);
    const int burstAt = 4 * sr, burstLen = sr / 10;            // 100 ms noise burst at t = 4 s
    for (int i = 0; i < burstLen; ++i) x[(size_t) (burstAt + i)] = 0.5f * d (rng);

    ReverseReverbEngine probe; probe.prepare (sr, 5.0); probe.setParams (sr, 0.8f, 0.4f, 1.f, 1.f);
    const int W = probe.windowSamples(), lat = probe.latencySamples();
    std::printf ("window=%d samples, latency=%d samples\n", W, lat);

    // 1) wet-only envelope around the burst: should swell UP to burstAt+lat
    auto wet = run (512, x, sr, 1.0f);
    std::printf ("wet-only RMS per 100 ms (burst dry lands at t=%.2fs):\n", (burstAt + lat) / (double) sr);
    for (int t = 38; t < 58; ++t)
    {
        double s = 0; int a = t * sr / 10, b = a + sr / 10;
        for (int i = a; i < b; ++i) s += wet[(size_t) i] * wet[(size_t) i];
        std::printf ("  t=%.1fs  %.4f %s\n", t / 10.0, std::sqrt (s / (b - a)), std::string ((size_t) std::min (60.0, std::sqrt (s / (b - a)) * 600), '#').c_str());
    }

    // 2) block-size independence
    auto a = run (1, x, sr, 0.5f), b = run (477, x, sr, 0.5f), c = run (4096, x, sr, 0.5f);
    double dmax = 0; for (size_t i = 0; i < a.size(); ++i) dmax = std::max ({ dmax, (double) std::fabs (a[i]-b[i]), (double) std::fabs (a[i]-c[i]) });
    std::printf ("max diff across block sizes: %g\n", dmax);

    // 3) dry path alignment at mix=0: output should equal input delayed by latency
    auto dry = run (256, x, sr, 0.0f);
    double derr = 0; for (int i = lat + sr; i < N; ++i) derr = std::max (derr, (double) std::fabs (dry[(size_t) i] - x[(size_t) (i - lat)]));
    std::printf ("dry alignment error: %g\n", derr);

    // 4) level check with continuous noise: wet RMS / input RMS
    std::vector<float> n (sr * 8); for (auto& v : n) v = 0.3f * d (rng);
    auto wn = run (512, n, sr, 1.0f);
    double si = 0, so = 0; for (size_t i = sr * 3; i < n.size(); ++i) { si += n[i]*n[i]; so += wn[i]*wn[i]; }
    std::printf ("noise level wet/in: %.2f dB, peak %.2f\n", 10 * std::log10 (so / si), *std::max_element (wn.begin(), wn.end()));

    // 5) timing: worst-case grain at 5 s window
    ReverseReverbEngine big; big.prepare (48000.0, 5.0); big.setParams (5 * 48000, 1.f, 0.2f, 1.f, 1.f);
    std::vector<float> bl (48000 * 14 / 512 * 512, 0.1f), br = bl; auto t0 = std::chrono::steady_clock::now();
    for (size_t i = 0; i < bl.size(); i += 512) big.process (&bl[i], &br[i], 512);
    double ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - t0).count();
    std::printf ("14 s of audio at 5 s window took %.0f ms total (%.1fx realtime)\n", ms, 14000.0 / ms);
}
