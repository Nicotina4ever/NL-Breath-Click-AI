#include "standalone/studio_engine.h"
#include "standalone/studio_session.h"
#include "core/learning/personal_profile.h"
#include <cmath>
#include <chrono>
#include <filesystem>
#include <iostream>
#include <stdexcept>

using namespace bc;
using namespace bc::studio;
static void check(bool ok, const char* message) { if (!ok) throw std::runtime_error(message); }
static EditPlan planFor(const AudioDocument& doc) {
    EditPlan p; p.sampleRate = doc.sampleRate(); p.channels = doc.channels();
    p.sourcePath = doc.sourcePath(); p.settings.crossfadeMs = 0;
    for (const auto& r : doc.regions()) p.events.push_back(eventFromRegion(r));
    return p;
}

int main() try {
    const auto root = std::filesystem::temp_directory_path() / ("bc_rc2_" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
    std::filesystem::create_directories(root);
    AudioBuffer source; source.sampleRate = 48000; source.channels = 2;
    source.samples.assign(48000 * 2, .2f);
    const auto input = (root / "synthetic.wav").u8string(); std::string error;
    check(writeWav(input, source, WavFormat::Float32, &error), "fixture WAV");
    AudioDocument doc; check(doc.load(input, &error), "load");
    const auto original = doc.audio().samples;
    EditResult out;
    for (int mode : {0, 3, 1, 2}) {
        const auto undo = doc.undoDepth();
        check(doc.applyManualRange(10000, 20000, mode, -12, 2) >= 0, "manual in empty region");
        check(doc.audio().samples == original && doc.undoDepth() == undo + 1, "original/single Undo");
        auto plan = planFor(doc);
        plan.settings.crossfadeMs = 5; // manual duration must remain exact with GUI defaults
        check(applyEditPlan(doc.audio(), plan, &out, &error), "render manual");
        const int64_t removed = mode == 1 ? 10000 : mode == 2 ? 5000 : 0;
        check(out.audio.frameCount() == 48000 - removed, "mode duration");
        check(out.map.mapOriginal(30000) == 30000 - removed && out.map.mapEdited(30000 - removed) == 30000, "TimeMap");
        if (mode == 0) check(std::abs(out.audio.samples[15000 * 2] - .2f * std::pow(10.f, -.6f)) < 1e-7, "attenuation samples");
        if (mode == 3) check(out.audio.samples[15000 * 2] == 0 && out.audio.samples[500 * 2] == .2f, "silence samples");
        SessionData session; session.sourcePath = input; session.regions = doc.regions(); session.events = plan.events;
        session.detector = "fusion";
        const auto path = (root / "manual.bcnstudio.json").u8string();
        check(saveSession(path, session, &error), "save manual");
        SessionData loaded; check(loadSession(path, &loaded, &error), "load manual");
        check(loaded.regions.size() == 1 && loaded.regions[0].manualOperation && loaded.detector == "fusion", "manual persistence");
        plan.events = loaded.events;
        EditResult reloaded; check(applyEditPlan(doc.audio(), plan, &reloaded, &error), "render saved");
        check(reloaded.audio.samples == out.audio.samples, "preview/export samples identical");
        check(doc.undo() && doc.regions().empty() && doc.redo(), "manual Undo/Redo");
        check(doc.restoreManualRange(10000, 20000) == 1 && doc.regions().empty(), "restore manual");
        check(doc.undo() && doc.regions().size() == 1, "restore Undo");
        check(doc.redo() && doc.regions().empty(), "restore Redo");
    }
    // Overlap attenuations: strongest reduction once, never a product.
    Event a; a.enabled = a.approved = true; a.startSample = 10000; a.endSample = 20000;
    a.reductionDb = -12.f; a.fadeMs = 0;
    EditPlan p = planFor(doc); p.events = {a,a};
    check(applyEditPlan(doc.audio(), p, &out, &error), "overlap");
    check(std::abs(out.audio.samples[15000 * 2] - .2f * std::pow(10.f, -.6f)) < 1e-7, "duplicate attenuation");
    a.enabled = false; p.events = {a};
    check(applyEditPlan(doc.audio(), p, &out, &error) && out.audio.samples == original && out.appliedEvents == 0, "excluded unchanged");
    a.kind = DetectionKind::Click; a.repair = true; a.enabled = true; a.endSample = a.startSample + 120;
    p.events = {a}; EditResult single; check(applyEditPlan(doc.audio(), p, &single, &error), "single click");
    p.events = {a,a}; check(applyEditPlan(doc.audio(), p, &out, &error) && out.audio.samples == single.audio.samples, "duplicate click repair");
    // Negative truth stays negative even if editorially included.
    EditRegion negative; negative.startSample = 21000; negative.endSample = 23000;
    negative.fromDetection = true; negative.enabled = negative.approved = false;
    negative.learningLabel = "false_positive"; negative.trainingEligible = true; negative.decisionSource = "user";
    int index = doc.addRegion(negative); negative.enabled = negative.approved = true; doc.updateRegion(index, negative);
    auto examples = collectLearningExamples(doc);
    check(examples.size() == 1 && examples[0].label == LearningLabel::FalsePositive, "editorial decision changed negative label");
    Event e = eventFromRegion(negative); check(e.state == "rejected", "negative converted to confirmed");
    e.classification = "shared"; e.aiScore = .8f; e.aiMaxProbability = .9f; e.dspScore = .3f;
    auto d = detectionFromEvent(e); AudioDocument fresh; check(fresh.load(input, &error), "fresh");
    fresh.reconcileRegions({d}, EditSettings{});
    fresh.setAnalysisProvenance({"fusion", 100});
    const auto exportUndo = fresh.undoDepth();
    fresh.markRegionApplied(0, true);
    check(fresh.undoDepth() == exportUndo && fresh.regions()[0].decisionSource == "automatic", "export altered review provenance/history");
    check(eventFromRegion(fresh.regions()[0]).aiScore == .8f && fresh.regions()[0].classification == "shared", "Fusion bridge");
    SessionData session; session.sourcePath = input; session.regions = fresh.regions(); session.events = {eventFromRegion(fresh.regions()[0])};
    session.analysis = fresh.analysisProvenance();
    const auto sessionPath = (root / "fusion.bcnstudio.json").u8string();
    check(saveSession(sessionPath, session, &error) && loadSession(sessionPath, &session, &error), "Fusion session");
    check(session.regions[0].aiMaxProbability == .9f && session.events[0].aiScore == .8f, "Fusion serialisation");
    check(session.analysis.detector == "fusion" && session.analysis.aiFrames == 100, "effective detector persistence");
    p.events = session.events;
    p.analysis = session.analysis;
    const auto planPath = (root / "fusion.plan.json").u8string();
    check(writeEditPlanJson(planPath, p, &error) && loadEditPlanJson(planPath, &p, &error), "Fusion plan");
    check(p.events[0].aiScore == .8f && p.events[0].classification == "shared", "Fusion plan lost score");
    check(p.analysis.aiFrames == 100, "effective detector plan");
    check(fresh.undo() && fresh.analysisProvenance().detector.empty() && fresh.redo() && fresh.analysisProvenance().aiFrames == 100, "analysis provenance Undo/Redo");
    check(doc.audio().samples == original, "source buffer changed");
    std::cout << "RC2 AUDIO OK: manual modes, silence, TimeMap, restore, Undo/Redo, exclusions, overlap, click, labels, Fusion bridge\n";
    return 0;
} catch (const std::exception& error) { std::cerr << "RC2 FAILED: " << error.what() << "\n"; return 1; }
