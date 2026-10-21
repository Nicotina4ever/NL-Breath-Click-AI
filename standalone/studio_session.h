#pragma once

#include <string>
#include <vector>

#include "core/edit/audio_document.h"

namespace bc {
namespace studio {

struct SessionData {
    int schema = 1;
    std::string sourcePath;
    std::vector<EditRegion> regions;
    std::vector<Correction> corrections;
    FadeSettings fade;
    float masterGainDb = 0.0f;
    float reductionDb = -12.0f;
    double fadeMs = 15.0;
};

bool saveSession(const std::string& path, const SessionData& session,
                 std::string* error = nullptr);
bool loadSession(const std::string& path, SessionData* session,
                 std::string* error = nullptr);

} // namespace studio
} // namespace bc
