#include "core/learning/personal_profile.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <filesystem>
#include <fstream>
#include <map>
#include <numeric>
#include <sstream>

namespace bc {
namespace {

float clamp01(float value) {
    return std::max(0.0f, std::min(1.0f, value));
}

float sigmoid(float value) {
    if (value > 40.0f) return 1.0f;
    if (value < -40.0f) return 0.0f;
    return 1.0f / (1.0f + std::exp(-value));
}

std::vector<float> featureVector(const LearningFeatures& features) {
    // Feature normalizzate: il profilo non dipende dalla scala del file.
    const float duration = std::max(0.0f, std::min(2.0f, features.durationMs / 500.0f));
    const float rms = clamp01((features.rmsDb + 80.0f) / 80.0f);
    const float zcr = std::max(0.0f, std::min(1.0f, features.zeroCrossRate));
    const float mean = std::max(0.0f, std::min(1.0f, features.meanAbs * 4.0f));
    return {clamp01(features.modelScore), duration, rms, zcr, mean};
}

std::string timestamp() {
    const std::time_t now = std::time(nullptr);
    std::tm local = {};
#ifdef _WIN32
    localtime_s(&local, &now);
#else
    localtime_r(&now, &local);
#endif
    char buffer[32] = {};
    std::strftime(buffer, sizeof(buffer), "%Y-%m-%dT%H:%M:%S", &local);
    return buffer;
}

struct Split {
    std::vector<LearningExample> train;
    std::vector<LearningExample> validation;
    std::string validationSource;
};

bool splitExamples(const std::vector<LearningExample>& examples, Split& split) {
    std::vector<std::string> sources;
    for (const LearningExample& example : examples) {
        if (example.label != LearningLabel::BreathConfirmed &&
            example.label != LearningLabel::MissedBreath &&
            example.label != LearningLabel::FalsePositive) {
            continue;
        }
        sources.push_back(example.sourcePath);
    }
    std::sort(sources.begin(), sources.end());
    sources.erase(std::unique(sources.begin(), sources.end()), sources.end());
    if (sources.size() < 2) return false;

    for (const std::string& candidate : sources) {
        Split attempt;
        attempt.validationSource = candidate;
        for (const LearningExample& example : examples) {
            if (example.label != LearningLabel::BreathConfirmed &&
                example.label != LearningLabel::MissedBreath &&
                example.label != LearningLabel::FalsePositive) {
                continue;
            }
            if (example.sourcePath == candidate) attempt.validation.push_back(example);
            else attempt.train.push_back(example);
        }
        const int trainPos = static_cast<int>(std::count_if(
            attempt.train.begin(), attempt.train.end(), [](const LearningExample& e) {
                return e.label == LearningLabel::BreathConfirmed ||
                       e.label == LearningLabel::MissedBreath;
            }));
        const int trainNeg = static_cast<int>(attempt.train.size()) - trainPos;
        const int valPos = static_cast<int>(std::count_if(
            attempt.validation.begin(), attempt.validation.end(),
            [](const LearningExample& e) {
                return e.label == LearningLabel::BreathConfirmed ||
                       e.label == LearningLabel::MissedBreath;
            }));
        const int valNeg = static_cast<int>(attempt.validation.size()) - valPos;
        if (trainPos >= 3 && trainNeg >= 3 && valPos >= 2 && valNeg >= 2) {
            split = std::move(attempt);
            return true;
        }
    }
    return false;
}

float predictProba(const PersonalProfile& profile, const LearningFeatures& features) {
    const std::vector<float> x = featureVector(features);
    const float z = profile.bias +
                    profile.weightScore * x[0] +
                    profile.weightDuration * x[1] +
                    profile.weightRms * x[2] +
                    profile.weightZcr * x[3] +
                    profile.weightMean * x[4];
    return sigmoid(z);
}

} // namespace

const char* learningLabelName(LearningLabel label) {
    switch (label) {
        case LearningLabel::BreathConfirmed: return "breath_confirmed";
        case LearningLabel::FalsePositive: return "false_positive";
        case LearningLabel::MissedBreath: return "missed_breath";
        case LearningLabel::EditorialExclusion: return "editorial_exclusion";
        default: return "unverified";
    }
}

LearningLabel learningLabelFromName(const std::string& name) {
    if (name == "breath_confirmed") return LearningLabel::BreathConfirmed;
    if (name == "false_positive") return LearningLabel::FalsePositive;
    if (name == "missed_breath") return LearningLabel::MissedBreath;
    if (name == "editorial_exclusion") return LearningLabel::EditorialExclusion;
    return LearningLabel::Unverified;
}

float PersonalProfile::probability(const LearningFeatures& features) const {
    return predictProba(*this, features);
}

LearningFeatures extractLearningFeatures(const AudioBuffer& audio,
                                         int64_t startFrame, int64_t endFrame,
                                         float modelScore) {
    LearningFeatures features;
    features.modelScore = clamp01(modelScore);
    const int channels = std::max(1, audio.channels);
    const int64_t total = audio.frameCount();
    const int64_t start = std::max<int64_t>(0, startFrame);
    const int64_t end = std::min<int64_t>(total, endFrame);
    if (end <= start) return features;
    double sumSquares = 0.0;
    double sumAbs = 0.0;
    int64_t crossings = 0;
    int64_t previousSign = 0;
    for (int64_t frame = start; frame < end; ++frame) {
        double mono = 0.0;
        for (int c = 0; c < channels; ++c) {
            const size_t index = static_cast<size_t>(frame * channels + c);
            if (index < audio.samples.size()) mono += audio.samples[index];
        }
        mono /= channels;
        sumSquares += mono * mono;
        sumAbs += std::abs(mono);
        const int64_t sign = mono > 0.0 ? 1 : (mono < 0.0 ? -1 : 0);
        if (sign != 0 && previousSign != 0 && sign != previousSign) ++crossings;
        if (sign != 0) previousSign = sign;
    }
    const int64_t frames = end - start;
    features.durationMs = 1000.0f * static_cast<float>(frames) / std::max(1, audio.sampleRate);
    const double rms = std::sqrt(sumSquares / std::max<int64_t>(1, frames));
    features.rmsDb = rms > 1e-12 ? static_cast<float>(20.0 * std::log10(rms)) : -160.0f;
    features.meanAbs = static_cast<float>(sumAbs / std::max<int64_t>(1, frames));
    features.zeroCrossRate = static_cast<float>(crossings) / std::max<int64_t>(1, frames);
    return features;
}

std::vector<LearningExample> collectLearningExamples(const AudioDocument& document) {
    std::vector<LearningExample> examples;
    const AudioBuffer& audio = document.audio();
    for (const EditRegion& region : document.regions()) {
        const LearningLabel label = learningLabelFromName(region.learningLabel);
        if (label == LearningLabel::Unverified || label == LearningLabel::EditorialExclusion) {
            continue;
        }
        LearningExample example;
        example.label = label;
        example.sourcePath = document.sourcePath();
        example.features = extractLearningFeatures(audio, region.startSample,
                                                   region.endSample, region.score);
        examples.push_back(example);
    }
    return examples;
}

bool trainPersonalProfile(const std::vector<LearningExample>& examples,
                          PersonalProfile& profile, std::string* error) {
    profile = PersonalProfile{};
    const int positives = static_cast<int>(std::count_if(
        examples.begin(), examples.end(), [](const LearningExample& e) {
            return e.label == LearningLabel::BreathConfirmed ||
                   e.label == LearningLabel::MissedBreath;
        }));
    const int negatives = static_cast<int>(std::count_if(
        examples.begin(), examples.end(), [](const LearningExample& e) {
            return e.label == LearningLabel::FalsePositive;
        }));
    if (positives < 6 || negatives < 6) {
        if (error) {
            *error = "servono almeno 6 respiri confermati e 6 falsi positivi "
                     "verificati; trovati " + std::to_string(positives) + " e " +
                     std::to_string(negatives);
        }
        return false;
    }
    Split split;
    if (!splitExamples(examples, split)) {
        if (error) {
            *error = "servono esempi validati da almeno due registrazioni "
                     "distinte, con respiri e falsi positivi in entrambe";
        }
        return false;
    }

    float bias = 0.0f;
    float w0 = 0.0f;
    float w1 = 0.0f;
    float w2 = 0.0f;
    float w3 = 0.0f;
    float w4 = 0.0f;
    const float learningRate = 0.12f;
    for (int iteration = 0; iteration < 500; ++iteration) {
        float gradBias = 0.0f;
        float grad0 = 0.0f;
        float grad1 = 0.0f;
        float grad2 = 0.0f;
        float grad3 = 0.0f;
        float grad4 = 0.0f;
        for (const LearningExample& example : split.train) {
            const std::vector<float> x = featureVector(example.features);
            const float target = (example.label == LearningLabel::BreathConfirmed ||
                                  example.label == LearningLabel::MissedBreath) ? 1.0f : 0.0f;
            const float z = bias + w0 * x[0] + w1 * x[1] + w2 * x[2] + w3 * x[3] + w4 * x[4];
            const float p = sigmoid(z);
            const float d = p - target;
            gradBias += d;
            grad0 += d * x[0];
            grad1 += d * x[1];
            grad2 += d * x[2];
            grad3 += d * x[3];
            grad4 += d * x[4];
        }
        const float n = static_cast<float>(std::max<size_t>(1, split.train.size()));
        const float regularization = 0.005f;
        bias -= learningRate * gradBias / n;
        w0 -= learningRate * (grad0 / n + regularization * w0);
        w1 -= learningRate * (grad1 / n + regularization * w1);
        w2 -= learningRate * (grad2 / n + regularization * w2);
        w3 -= learningRate * (grad3 / n + regularization * w3);
        w4 -= learningRate * (grad4 / n + regularization * w4);
    }

    PersonalProfile candidate;
    candidate.valid = true;
    candidate.bias = bias;
    candidate.weightScore = w0;
    candidate.weightDuration = w1;
    candidate.weightRms = w2;
    candidate.weightZcr = w3;
    candidate.weightMean = w4;
    candidate.valid = true;

    auto eval = [&](float threshold) {
        int tp = 0, tn = 0, fp = 0, fn = 0;
        for (const LearningExample& example : split.validation) {
            const bool positive = example.label == LearningLabel::BreathConfirmed ||
                                  example.label == LearningLabel::MissedBreath;
            const float p = predictProba(candidate, example.features);
            const bool predicted = p >= threshold;
            if (positive && predicted) ++tp;
            else if (positive) ++fn;
            else if (!predicted) ++tn;
            else ++fp;
        }
        const double sensitivity = (tp + fn) > 0 ? static_cast<double>(tp) / (tp + fn) : 0.0;
        const double specificity = (tn + fp) > 0 ? static_cast<double>(tn) / (tn + fp) : 0.0;
        return 0.5 * (sensitivity + specificity);
    };

    const double baseline = eval(0.5);
    float bestThreshold = 0.5f;
    double bestAccuracy = baseline;
    for (int step = 20; step <= 80; ++step) {
        const float threshold = static_cast<float>(step) / 100.0f;
        const double accuracy = eval(threshold);
        if (accuracy > bestAccuracy || (std::abs(accuracy - bestAccuracy) < 1e-9 &&
                                        std::abs(threshold - 0.5f) < std::abs(bestThreshold - 0.5f))) {
            bestAccuracy = accuracy;
            bestThreshold = threshold;
        }
    }
    const double improvement = bestAccuracy - baseline;
    // Un profilo gia' molto accurato non deve essere rifiutato solo perche' il
    // baseline è altrettanto alto: in quel caso non peggiora nulla.
    const bool improvementOk = improvement >= 0.03 ||
        (bestAccuracy >= 0.90 && baseline >= 0.85);
    if (bestAccuracy < 0.65 || !improvementOk) {
        if (error) {
            *error = "profilo non attivato: la validazione indipendente non supera "
                     "il modello generale (accuratezza bilanciata " +
                     std::to_string(bestAccuracy) + ", miglioramento " +
                     std::to_string(improvement) + ")";
        }
        return false;
    }

    candidate.threshold = bestThreshold;
    candidate.positives = positives;
    candidate.negatives = negatives;
    candidate.validationExamples = static_cast<int>(split.validation.size());
    candidate.validationBalancedAccuracy = bestAccuracy;
    candidate.baselineBalancedAccuracy = baseline;
    candidate.createdAt = timestamp();
    std::vector<std::string> sources;
    for (const LearningExample& example : examples) {
        sources.push_back(example.sourcePath);
    }
    std::sort(sources.begin(), sources.end());
    sources.erase(std::unique(sources.begin(), sources.end()), sources.end());
    candidate.sources = sources;
    profile = candidate;
    if (error) error->clear();
    return true;
}

bool savePersonalProfile(const std::string& path, const PersonalProfile& profile,
                         std::string* error) {
    std::error_code directoryError;
    const std::filesystem::path fsPath = std::filesystem::u8path(path);
    if (!fsPath.parent_path().empty()) {
        std::filesystem::create_directories(fsPath.parent_path(), directoryError);
    }
    std::ofstream out(fsPath, std::ios::binary | std::ios::trunc);
    if (!out) {
        if (error) *error = "impossibile scrivere il profilo personale";
        return false;
    }
    out << "schema=1\n"
        << "valid=" << (profile.valid ? 1 : 0) << "\n"
        << "bias=" << profile.bias << "\n"
        << "weightScore=" << profile.weightScore << "\n"
        << "weightDuration=" << profile.weightDuration << "\n"
        << "weightRms=" << profile.weightRms << "\n"
        << "weightZcr=" << profile.weightZcr << "\n"
        << "weightMean=" << profile.weightMean << "\n"
        << "threshold=" << profile.threshold << "\n"
        << "positives=" << profile.positives << "\n"
        << "negatives=" << profile.negatives << "\n"
        << "validationExamples=" << profile.validationExamples << "\n"
        << "validationBalancedAccuracy=" << profile.validationBalancedAccuracy << "\n"
        << "baselineBalancedAccuracy=" << profile.baselineBalancedAccuracy << "\n"
        << "createdAt=" << profile.createdAt << "\n";
    for (const std::string& source : profile.sources) {
        out << "source=" << source << "\n";
    }
    if (error) error->clear();
    return true;
}

bool loadPersonalProfile(const std::string& path, PersonalProfile& profile,
                         std::string* error) {
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary);
    if (!in) {
        if (error) *error = "profilo personale non trovato";
        return false;
    }
    std::map<std::string, std::string> values;
    std::vector<std::string> sources;
    std::string line;
    while (std::getline(in, line)) {
        if (!line.empty() && line.back() == '\r') line.pop_back();
        const size_t eq = line.find('=');
        if (eq == std::string::npos) continue;
        const std::string key = line.substr(0, eq);
        const std::string value = line.substr(eq + 1);
        if (key == "source") sources.push_back(value);
        else values[key] = value;
    }
    auto number = [&](const char* key, float fallback) {
        const auto it = values.find(key);
        if (it == values.end()) return fallback;
        try { return std::stof(it->second); } catch (...) { return fallback; }
    };
    PersonalProfile loaded;
    loaded.valid = number("valid", 0.0f) != 0.0f;
    loaded.bias = number("bias", 0.0f);
    loaded.weightScore = number("weightScore", 0.0f);
    loaded.weightDuration = number("weightDuration", 0.0f);
    loaded.weightRms = number("weightRms", 0.0f);
    loaded.weightZcr = number("weightZcr", 0.0f);
    loaded.weightMean = number("weightMean", 0.0f);
    loaded.threshold = number("threshold", 0.5f);
    loaded.positives = static_cast<int>(number("positives", 0.0f));
    loaded.negatives = static_cast<int>(number("negatives", 0.0f));
    loaded.validationExamples = static_cast<int>(number("validationExamples", 0.0f));
    loaded.validationBalancedAccuracy = number("validationBalancedAccuracy", 0.0f);
    loaded.baselineBalancedAccuracy = number("baselineBalancedAccuracy", 0.0f);
    const auto created = values.find("createdAt");
    if (created != values.end()) loaded.createdAt = created->second;
    loaded.sources = std::move(sources);
    if (!loaded.valid) {
        if (error) *error = "il file non contiene un profilo valido";
        return false;
    }
    profile = loaded;
    if (error) error->clear();
    return true;
}

} // namespace bc
