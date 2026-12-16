// SPDX-License-Identifier: MPL-2.0
#include "core/dsp/clip_detector.h"
#include <algorithm>
#include <cmath>

namespace bc {

ClipDetector::ClipDetector(const ClipDetectorConfig& config) : config_(config) {}
ClipDetector::~ClipDetector() = default;

void ClipDetector::setSensitivity(float sensitivity) {
    config_.sensitivity = std::clamp(sensitivity, 0.0f, 1.0f);
}

void ClipDetector::reset() {}

ClipScore ClipDetector::processBlock(const float* samples, size_t count) {
    ClipScore score;
    if (!samples || count == 0) return score;
    int clipped = 0;
    float peak = 0.0f;
    for (size_t i = 0; i < count; ++i) {
        const float magnitude = std::fabs(samples[i]);
        peak = std::max(peak, magnitude);
        if (magnitude >= config_.clipLevel) ++clipped;
    }
    score.clippedSamples = clipped;
    score.peak = peak;
    score.density = static_cast<float>(clipped) / static_cast<float>(count);
    score.score = std::clamp(score.density, 0.0f, 1.0f);
    score.detected = clipped > 0;
    return score;
}

std::vector<Detection> detectClipping(const float* x, size_t count, double rate,
                                      const DetectorSettings& settings,
                                      const std::function<bool()>& cancelled) {
    std::vector<Detection> out;
    if (!x || count < 2 || !std::isfinite(rate) || rate <= 0 || rate > 768000) return out;

    const float sensitivity = std::clamp(settings.clickSensitivity, 0.0f, 1.0f);
    // Un sample e' troncato se vicino al full scale. La soglia scende con la
    // sensibilita': piu' sensibile, piu' sample considerati "al full scale".
    const float clipLevel = 0.999f - 0.02f * sensitivity;
    // Frazione minima di sample troncati per finestra "al full scale".
    const float densityFraction = 0.5f - 0.2f * sensitivity;
    // Durata minima per non confondere un clip con un picco isolato.
    const int minClipMs = std::max(2, static_cast<int>(4.0 - 2.0 * sensitivity));

    const size_t window = std::max<size_t>(16, static_cast<size_t>(rate * 0.005));
    const size_t frames = count / window;
    if (frames == 0) return out;

    std::vector<int> clippedCount(frames);
    std::vector<float> peak(frames);
    for (size_t f = 0; f < frames; ++f) {
        if ((f & 255) == 0 && cancelled && cancelled()) return {};
        int clipped = 0;
        float peakValue = 0.0f;
        const size_t begin = f * window;
        const size_t end = std::min(count, begin + window);
        for (size_t i = begin; i < end; ++i) {
            const float magnitude = std::fabs(x[i]);
            peakValue = std::max(peakValue, magnitude);
            if (magnitude >= clipLevel) ++clipped;
        }
        clippedCount[f] = clipped;
        peak[f] = peakValue;
    }

    // Una finestra e' "al full scale" se la densita' supera la soglia.
    std::vector<bool> active(frames);
    for (size_t f = 0; f < frames; ++f) {
        const float density = static_cast<float>(clippedCount[f]) / static_cast<float>(window);
        active[f] = density >= densityFraction && peak[f] >= clipLevel;
    }

    // Raggruppa le finestre attive contigue in regioni.
    const int64_t minSamples = static_cast<int64_t>(rate * minClipMs / 1000.0);
    for (size_t f = 0; f < frames;) {
        if ((f & 255) == 0 && cancelled && cancelled()) return {};
        if (!active[f]) { ++f; continue; }
        const size_t begin = f;
        size_t end = f + 1;
        while (end < frames && active[end]) ++end;
        f = end;

        const int64_t start = static_cast<int64_t>(begin * window);
        const int64_t stop = static_cast<int64_t>(std::min(count, end * window));
        if (stop - start < minSamples) continue;

        // Raffina i confini: taglia i campioni non troncati ai bordi.
        int64_t a = start, b = stop;
        while (a < b && std::fabs(x[static_cast<size_t>(a)]) < clipLevel) ++a;
        while (b > a + 1 && std::fabs(x[static_cast<size_t>(b - 1)]) < clipLevel) --b;
        if (b - a < minSamples) continue;

        int clipped = 0;
        float peakValue = 0.0f;
        for (int64_t i = a; i < b; ++i) {
            const float magnitude = std::fabs(x[static_cast<size_t>(i)]);
            peakValue = std::max(peakValue, magnitude);
            if (magnitude >= clipLevel) ++clipped;
        }
        const float density = static_cast<float>(clipped) / static_cast<float>(b - a);

        Detection d;
        d.kind = DetectionKind::Click;
        d.startSample = a;
        d.endSample = b;
        d.peakScore = std::clamp(density, 0.0f, 1.0f);
        d.meanScore = d.peakScore;
        d.dspScore = d.peakScore;
        d.classification = "clipping";
        d.reason = "DSP: regione al full scale (clipping); distorsione irreversibile, valutare de-clipping o attenuazione";
        if (d.peakScore >= settings.clickThreshold) out.push_back(d);
    }

    std::sort(out.begin(), out.end(), [](const Detection& a, const Detection& b) {
        return a.startSample < b.startSample;
    });
    return out;
}

} // namespace bc