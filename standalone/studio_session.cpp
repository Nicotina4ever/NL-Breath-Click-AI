#include "studio_session.h"
#include "core/util/atomic_file.h"
#include "core/util/json_validation.h"
#include <iomanip>

#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace bc {
namespace studio {
namespace {

std::string escape(const std::string& text) {
    std::string out;
    for (char c : text) {
        switch (c) {
            case '\\': out += "\\\\"; break;
            case '"': out += "\\\""; break;
            case '\n': out += "\\n"; break;
            case '\r': out += "\\r"; break;
            case '\t': out += "\\t"; break;
            default: out += c; break;
        }
    }
    return out;
}

const char* skipSpace(const char* p) {
    while (p && *p && std::isspace(static_cast<unsigned char>(*p))) ++p;
    return p;
}

const char* findKey(const std::string& json, const std::string& key) {
    const std::string needle = "\"" + key + "\"";
    size_t pos = json.find(needle);
    if (pos == std::string::npos) return nullptr;
    return std::strchr(json.c_str() + pos + needle.size(), ':');
}

bool readString(const std::string& json, const std::string& key, std::string& out) {
    const char* p = findKey(json, key);
    if (!p) return false;
    p = skipSpace(p + 1);
    if (*p != '"') return false;
    ++p;
    out.clear();
    while (*p && *p != '"') {
        if (*p == '\\' && p[1]) {
            ++p;
            switch (*p) {
                case 'n': out += '\n'; break;
                case 'r': out += '\r'; break;
                case 't': out += '\t'; break;
                default: out += *p; break;
            }
        } else {
            out += *p;
        }
        ++p;
    }
    return *p == '"';
}

bool readNumber(const std::string& json, const std::string& key, double& out) {
    const char* p = findKey(json, key);
    if (!p) return false;
    p = skipSpace(p + 1);
    char* end = nullptr;
    out = std::strtod(p, &end);
    return end != p;
}

bool readBool(const std::string& json, const std::string& key, bool& out) {
    const char* p = findKey(json, key);
    if (!p) return false;
    p = skipSpace(p + 1);
    if (std::strncmp(p, "true", 4) == 0) { out = true; return true; }
    if (std::strncmp(p, "false", 5) == 0) { out = false; return true; }
    return false;
}

std::vector<std::string> objectsInArray(const std::string& json, const std::string& key) {
    std::vector<std::string> result;
    const char* p = findKey(json, key);
    if (!p) return result;
    p = skipSpace(p + 1);
    if (*p != '[') return result;
    ++p;
    int depth = 0;
    std::string current;
    bool inString = false;
    for (; *p; ++p) {
        const char c = *p;
        if (inString) {
            current += c;
            if (c == '\\' && p[1]) current += *++p;
            else if (c == '"') inString = false;
            continue;
        }
        if (c == '"') {
            inString = true;
            current += c;
        } else if (c == '{') {
            if (depth == 0) current.clear();
            ++depth;
            current += c;
        } else if (c == '}') {
            --depth;
            current += c;
            if (depth == 0) result.push_back(current);
        } else if (depth > 0) {
            current += c;
        } else if (c == ']') {
            break;
        }
    }
    return result;
}

} // namespace

bool saveSession(const std::string& path, const SessionData& session,
                 std::string* error) {
    if (sameFilePath(path, session.sourcePath)) {
        if (error) *error = "la sessione non puo' sovrascrivere l'audio sorgente";
        return false;
    }
    std::ostringstream out;
    out << std::setprecision(17);
    std::string sourceRelative;
    std::string sourceSha;
    std::error_code relativeError;
    const std::filesystem::path sourceFs = std::filesystem::u8path(session.sourcePath);
    const std::filesystem::path sessionFs = std::filesystem::u8path(path);
    if (std::filesystem::exists(sourceFs, relativeError)) {
        sourceRelative = sourceFs.lexically_relative(sessionFs.parent_path()).u8string();
        if (sourceRelative == "." ) sourceRelative.clear();
        std::string hashError;
        sha256File(session.sourcePath, sourceSha, &hashError);
        if (!hashError.empty()) sourceSha.clear();
    }
    out << "{\n  \"schema\": 2,\n"
        << "  \"source\": \"" << escape(session.sourcePath) << "\",\n"
        << "  \"source_relative\": \"" << escape(sourceRelative) << "\",\n"
        << "  \"source_sha256\": \"" << escape(sourceSha) << "\",\n"
        << "  \"reduction_db\": " << session.reductionDb << ",\n"
        << "  \"fade_ms\": " << session.fadeMs << ",\n"
        << "  \"master_gain_db\": " << session.masterGainDb << ",\n"
        << "  \"regions\": [\n";
    for (size_t i = 0; i < session.regions.size(); ++i) {
        const EditRegion& r = session.regions[i];
        out << "    {\"kind\": " << static_cast<int>(r.kind)
            << ", \"start\": " << r.startSample
            << ", \"end\": " << r.endSample
            << ", \"reduction_db\": " << r.reductionDb
            << ", \"enabled\": " << (r.enabled ? "true" : "false")
            << ", \"repair\": " << (r.repair ? "true" : "false")
            << ", \"score\": " << r.score
            << ", \"from_detection\": " << (r.fromDetection ? "true" : "false")
            << ", \"approved\": " << (r.approved ? "true" : "false")
            << ", \"edit_mode\": " << r.editMode
            << ", \"keep_fraction\": " << r.keepFraction
            << ", \"fade_ms\": " << r.fadeMs
            << ", \"safety_margin_ms\": " << r.safetyMarginMs
            << ", \"applied\": " << (r.applied ? "true" : "false")
            << ", \"decision_source\": \"" << escape(r.decisionSource) << "\""
            << ", \"classification\": \"" << escape(r.classification) << "\""
            << ", \"training_eligible\": " << (r.trainingEligible ? "true" : "false")
            << ", \"learning_label\": \"" << escape(r.learningLabel) << "\"}";
        if (i + 1 < session.regions.size()) out << ",";
        out << "\n";
    }
    out << "  ],\n  \"corrections\": [\n";
    for (size_t i = 0; i < session.corrections.size(); ++i) {
        const Correction& c = session.corrections[i];
        out << "    {\"kind\": " << static_cast<int>(c.kind)
            << ", \"start\": " << c.startSample
            << ", \"end\": " << c.endSample
            << ", \"positive\": " << (c.positive ? "true" : "false")
            << ", \"source\": \"" << escape(c.source) << "\"}";
        if (i + 1 < session.corrections.size()) out << ",";
        out << "\n";
    }
    out << "  ],\n  \"events\": [\n";
    for (size_t i = 0; i < session.events.size(); ++i) {
        const Event& event = session.events[i];
        out << "    {\"start\": " << event.startSample
            << ", \"end\": " << event.endSample
            << ", \"score\": " << event.score
            << ", \"enabled\": " << (event.enabled ? "true" : "false")
            << ", \"approved\": " << (event.approved ? "true" : "false")
            << ", \"state\": \"" << escape(event.state) << "\""
            << ", \"mode\": \"" << editModeName(event.mode) << "\""
            << ", \"keep_fraction\": " << event.keepFraction
            << ", \"fade_ms\": " << event.fadeMs
            << ", \"safety_margin_ms\": " << event.safetyMarginMs
            << ", \"classification\": \"" << escape(event.classification) << "\""
            << ", \"decision_source\": \"" << escape(event.decisionSource) << "\""
            << ", \"training_eligible\": " << (event.trainingEligible ? "true" : "false")
            << ", \"source\": \"" << escape(event.source) << "\""
            << ", \"reason\": \"" << escape(event.reason) << "\""
            << ", \"dsp_score\": " << event.dspScore
            << ", \"ai_score\": " << event.aiScore
            << ", \"ai_max_probability\": " << event.aiMaxProbability << "}";
        if (i + 1 < session.events.size()) out << ",";
        out << "\n";
    }
    out << "  ]\n}\n";
    return writeTextAtomic(path, out.str(), error);
}

bool loadSession(const std::string& path, SessionData* output,
                 std::string* error) {
    if (!output) return false;
    SessionData pending;
    auto* session = &pending;
    std::ifstream in(std::filesystem::u8path(path), std::ios::binary);
    if (!in) {
        if (error) *error = "sessione non apribile";
        return false;
    }
    std::ostringstream buffer;
    buffer << in.rdbuf();
    const std::string json = buffer.str();
    if (!validJsonDocument(json)) {
        if (error) *error = "sessione JSON incompleta o non valida";
        return false;
    }
    double schema = 0;
    if (!readNumber(json, "schema", schema) || (schema != 1 && schema != 2)) {
        if (error) *error = "schema sessione non supportato";
        return false;
    }

    session->schema = 2;
    if (!readString(json, "source", session->sourcePath)) {
        if (error) *error = "sessione senza campo source";
        return false;
    }
    readString(json, "source_relative", session->sourceRelative);
    readString(json, "source_sha256", session->sourceSha256);
    if (!session->sourceRelative.empty() && !std::filesystem::exists(
            std::filesystem::u8path(session->sourcePath))) {
        std::error_code resolveError;
        const auto candidate = std::filesystem::u8path(path).parent_path() /
            std::filesystem::u8path(session->sourceRelative);
        if (std::filesystem::exists(candidate, resolveError)) {
            session->sourcePath = candidate.u8string();
        }
    }
    double number = 0.0;
    if (!session->sourceSha256.empty() && std::filesystem::exists(std::filesystem::u8path(session->sourcePath))) {
        std::string actual, hashError;
        if (!sha256File(session->sourcePath, actual, &hashError) || actual != session->sourceSha256) {
            if (error) *error = "audio sorgente cambiato: la sessione non viene applicata";
            return false;
        }
    }
    if (readNumber(json, "reduction_db", number)) session->reductionDb = static_cast<float>(number);
    if (readNumber(json, "fade_ms", number)) session->fadeMs = number;
    if (readNumber(json, "master_gain_db", number)) session->masterGainDb = static_cast<float>(number);

    session->regions.clear();
    for (const std::string& object : objectsInArray(json, "regions")) {
        EditRegion region;
        int kind = 0;
        double value = 0.0;
        if (readNumber(object, "kind", value)) kind = static_cast<int>(value);
        region.kind = kind == 1 ? DetectionKind::Click : DetectionKind::Breath;
        if (readNumber(object, "start", value)) region.startSample = static_cast<int64_t>(value);
        if (readNumber(object, "end", value)) region.endSample = static_cast<int64_t>(value);
        if (readNumber(object, "reduction_db", value)) region.reductionDb = static_cast<float>(value);
        readBool(object, "enabled", region.enabled);
        readBool(object, "repair", region.repair);
        if (readNumber(object, "score", value)) region.score = static_cast<float>(value);
        readBool(object, "from_detection", region.fromDetection);
        readBool(object, "approved", region.approved);
        if (readNumber(object, "edit_mode", value)) region.editMode = static_cast<int>(value);
        if (readNumber(object, "keep_fraction", value)) region.keepFraction = value;
        if (readNumber(object, "fade_ms", value)) region.fadeMs = value;
        if (readNumber(object, "safety_margin_ms", value)) region.safetyMarginMs = value;
        readBool(object, "applied", region.applied);
        readString(object, "decision_source", region.decisionSource);
        readString(object, "classification", region.classification);
        readBool(object, "training_eligible", region.trainingEligible);
        readString(object, "learning_label", region.learningLabel);
        session->regions.push_back(region);
    }
    session->events.clear();
    for (const std::string& object : objectsInArray(json, "events")) {
        Event event;
        double value = 0.0;
        if (readNumber(object, "start", value)) event.startSample = static_cast<int64_t>(value);
        if (readNumber(object, "end", value)) event.endSample = static_cast<int64_t>(value);
        if (readNumber(object, "score", value)) event.score = static_cast<float>(value);
        readBool(object, "enabled", event.enabled);
        readBool(object, "approved", event.approved);
        readString(object, "state", event.state);
        std::string mode;
        if (readString(object, "mode", mode)) editModeFromName(mode, &event.mode);
        if (readNumber(object, "keep_fraction", value)) event.keepFraction = value;
        if (readNumber(object, "fade_ms", value)) event.fadeMs = value;
        if (readNumber(object, "safety_margin_ms", value)) event.safetyMarginMs = value;
        readString(object, "classification", event.classification);
        readString(object, "decision_source", event.decisionSource);
        readBool(object, "training_eligible", event.trainingEligible);
        readString(object, "source", event.source);
        readString(object, "reason", event.reason);
        if (readNumber(object, "dsp_score", value)) event.dspScore = static_cast<float>(value);
        if (readNumber(object, "ai_score", value)) event.aiScore = static_cast<float>(value);
        if (readNumber(object, "ai_max_probability", value)) event.aiMaxProbability = static_cast<float>(value);
        session->events.push_back(event);
    }
    session->corrections.clear();
    for (const std::string& object : objectsInArray(json, "corrections")) {
        Correction correction;
        int kind = 0;
        double value = 0.0;
        if (readNumber(object, "kind", value)) kind = static_cast<int>(value);
        correction.kind = kind == 1 ? DetectionKind::Click : DetectionKind::Breath;
        if (readNumber(object, "start", value)) correction.startSample = static_cast<int64_t>(value);
        if (readNumber(object, "end", value)) correction.endSample = static_cast<int64_t>(value);
        readBool(object, "positive", correction.positive);
        readString(object, "source", correction.source);
        session->corrections.push_back(correction);
    }
    *output = std::move(pending);
    if (error) error->clear();
    return true;
}

} // namespace studio
} // namespace bc
