#include "core/util/atomic_file.h"
#include "core/util/json_validation.h"
#include "standalone/studio_session.h"
#include "standalone/studio_project.h"
#include <filesystem>
#include <fstream>
#include <sstream>
#include <iostream>
#include <chrono>
#include <windows.h>

namespace {
int fail(const char* message) { std::cerr << "FAIL: " << message << '\n'; return 1; }
std::string read(const std::filesystem::path& path) {
    std::ifstream in(path, std::ios::binary); std::ostringstream out; out << in.rdbuf(); return out.str();
}
}
int main() {
    const auto root = std::filesystem::temp_directory_path() /
        ("bc_persistence_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(root);
    const auto file = root / "state.json";
    std::string error;
    if (!bc::writeTextAtomic(file.u8string(), "previous", &error)) return fail("first save");
    HANDLE lock = CreateFileW(file.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr);
    if (lock == INVALID_HANDLE_VALUE) return fail("failure injection lock");
    const bool wrote = bc::writeTextAtomic(file.u8string(), "replacement", &error);
    CloseHandle(lock);
    if (wrote || error.empty() || read(file) != "previous") return fail("previous save lost on replacement failure");
    if (!bc::writeTextAtomic(file.u8string(), "replacement", &error) || read(file) != "replacement")
        return fail("atomic retry");
    for (const char* text : {"{", "{\"source\":\"x\"", "{\"x\":1,}", "{\"x\":1,\"x\":2}",
                            "[1,]", "{\"x\":NaN}", "{\"x\":1e999}", "{\"x\":01}", "{}garbage"}) {
        if (bc::validJsonDocument(text)) return fail("invalid JSON accepted");
    }
    if (!bc::validJsonDocument("{\"x\":[true,false,null,-1.2e3,\"quote\\\"\\\\\"]}")) return fail("valid JSON rejected");

    const auto audio = root / "voce.wav";
    std::ofstream(audio) << "synthetic source bytes";
    bc::studio::SessionData session;
    session.sourcePath = audio.u8string();
    bc::EditRegion region;
    region.startSample = 12; region.endSample = 456;
    region.learningLabel = "breath_confirmed"; region.trainingEligible = true; region.decisionSource = "user";
    session.regions.push_back(region);
    const auto path = root / L"sessione_è.bcnstudio.json";
    if (!bc::studio::saveSession(path.u8string(), session, &error)) return fail("session unicode save");
    bc::studio::SessionData loaded;
    if (!bc::studio::loadSession(path.u8string(), &loaded, &error) || loaded.regions.size() != 1 ||
        loaded.regions[0].learningLabel != region.learningLabel || !loaded.regions[0].trainingEligible)
        return fail("session labels roundtrip");
    if (bc::studio::saveSession(audio.u8string(), session, &error) || read(audio) != "synthetic source bytes")
        return fail("session overwrote original");
    const auto valid = read(path);
    std::ofstream(path) << valid.substr(0, valid.size() / 2);
    if (bc::studio::loadSession(path.u8string(), &loaded, &error) || loaded.regions.size() != 1)
        return fail("truncated session replaced work");
    bc::writeTextAtomic(path.u8string(), valid);
    std::ofstream(audio) << "changed synthetic source";
    if (bc::studio::loadSession(path.u8string(), &loaded, &error)) return fail("source fingerprint ignored");

    bc::studio::ProjectData project;
    bc::studio::ProjectFile entry;
    entry.sourcePath = audio.u8string(); project.files.push_back(entry);
    if (!bc::studio::saveProjectFile(file.u8string(), project, &error)) return fail("project save");
    if (!bc::studio::loadProjectFile(file.u8string(), &project, &error)) return fail("project load");
    std::ofstream(file) << "{\"schema\":1,\"files\":[";
    if (bc::studio::loadProjectFile(file.u8string(), &project, &error) || project.files.size() != 1)
        return fail("truncated project replaced work");
    if (bc::studio::saveProjectFile(audio.u8string(), project, &error)) return fail("project overwrote original");
    std::cout << "PERSISTENCE TESTS OK: atomic failure/retry, strict JSON, source integrity, session labels\n";
    return 0;
}
