#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <iostream>
#include <string>
#include <vector>

#include "shared/synthetic_audio.h"
#include "studio_engine.h"
#include "studio_session.h"

namespace {

void usage() {
    std::cout <<
        "BreathClick Studio CLI\n\n"
        "USO\n"
        "  bc_studio_cli analyze <file.wav> [--json <report.json>] [opzioni]\n"
        "  bc_studio_cli process <file.wav> --out-dir <cartella> [opzioni]\n"
        "  bc_studio_cli batch <cartella> --out-dir <cartella> [--batch-report <file>]\n"
        "  bc_studio_cli selftest\n"
        "  bc_studio_cli session-selftest\n"
        "  bc_studio_cli plan <file.wav> --out <plan.json> [opzioni]\n"
        "  bc_studio_cli edit <file.wav> --out-dir <cartella> [--plan <plan.json>]\n"
        "                       [--mode attenuate|cut|halve] [--keep-fraction 0..1]\n\n"
        "OPZIONI\n"
        "  --reduction-db <dB>   attenuazione respiri (default -12)\n"
        "  --fade-ms <ms>        fade di attacco/rilascio (default 15)\n"
        "  --sensitivity <0..1>  sensibilita' DSP (default 0.8)\n"
        "  --threshold <0..1>    soglia DSP (default 0.02)\n"
        "  --pre-pad-ms <ms>     margine prima del respiro (default 5)\n"
        "  --post-pad-ms <ms>    margine dopo il respiro (default 10)\n"
        "  --detector dsp|ai|fusion  rilevatore (default dsp)\n"
        "  --model <file.onnx>  modello Respiro-en (default accanto all'eseguibile)\n"
        "  --ai-threshold <0..1> soglia Respiro-en (default 0.064)\n"
        "  --out <file.json>     piano in uscita per il comando plan\n"
        "  --plan <file.json>    piano da applicare per il comando edit\n"
        "  --mode <modo>         attenuate, cut o halve\n"
        "  --keep-fraction <f>   percentuale conservata per halve (default 0.5)\n";
}

bool parseDouble(const std::string& text, double& value) {
    try {
        size_t used = 0;
        value = std::stod(text, &used);
        return used == text.size();
    } catch (...) {
        return false;
    }
}

bc::studio::Settings parseSettings(int argc, char** argv, std::string& outDir,
                                   std::string& jsonPath, std::string& batchReport) {
    bc::studio::Settings settings;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto next = [&](std::string& value) {
            if (i + 1 >= argc) return false;
            value = argv[++i];
            return true;
        };
        std::string value;
        if (arg == "--out-dir" && next(value)) outDir = value;
        else if (arg == "--json" && next(value)) jsonPath = value;
        else if (arg == "--out" && next(value)) jsonPath = value;
        else if (arg == "--batch-report" && next(value)) batchReport = value;
        else if (arg == "--reduction-db" && next(value)) {
            double d = 0; if (parseDouble(value, d)) settings.reductionDb = static_cast<float>(d);
        } else if (arg == "--fade-ms" && next(value)) {
            double d = 0; if (parseDouble(value, d)) settings.fadeMs = d;
        } else if (arg == "--sensitivity" && next(value)) {
            double d = 0; if (parseDouble(value, d)) settings.sensitivity = static_cast<float>(d);
        } else if (arg == "--threshold" && next(value)) {
            double d = 0; if (parseDouble(value, d)) settings.threshold = static_cast<float>(d);
        } else if (arg == "--pre-pad-ms" && next(value)) {
            double d = 0; if (parseDouble(value, d)) settings.prePadMs = d;
        } else if (arg == "--post-pad-ms" && next(value)) {
            double d = 0; if (parseDouble(value, d)) settings.postPadMs = d;
        } else if (arg == "--detector" && next(value)) {
            settings.detector = value;
        } else if (arg == "--model" && next(value)) {
            settings.modelPath = value;
        } else if (arg == "--ai-threshold" && next(value)) {
            double d = 0; if (parseDouble(value, d)) settings.aiThreshold = static_cast<float>(d);
        }
    }
    return settings;
}

int commandAnalyze(int argc, char** argv) {
    if (argc < 3) {
        usage();
        return 2;
    }
    std::string outDir, jsonPath, batchReport;
    const auto settings = parseSettings(argc, argv, outDir, jsonPath, batchReport);
    bc::studio::Analysis analysis;
    std::string error;
    if (!bc::studio::analyzeFile(argv[2], settings, &analysis, &error)) {
        std::cerr << "analisi fallita: " << error << "\n";
        return 1;
    }
    std::cout << "rilevatore: " << analysis.detector << "\n";
    std::cout << "file: " << analysis.inputPath << "\n"
              << "formato: " << analysis.sampleRate << " Hz, "
              << analysis.channels << " canali, "
              << analysis.bitsPerSample << " bit\n"
              << "durata: " << analysis.durationSeconds << " s\n"
              << "respiri: " << analysis.events.size() << "\n";
    for (size_t i = 0; i < analysis.events.size(); ++i) {
        const auto& e = analysis.events[i];
        std::printf("  %2zu  %8.3f - %8.3f s  score %.3f\n", i + 1,
                    static_cast<double>(e.startSample) / analysis.sampleRate,
                    static_cast<double>(e.endSample) / analysis.sampleRate,
                    e.score);
    }
    if (!jsonPath.empty()) {
        if (!bc::studio::writeAnalysisJson(jsonPath, analysis, &error)) {
            std::cerr << "report non scritto: " << error << "\n";
            return 1;
        }
    }
    return 0;
}

int commandProcess(int argc, char** argv) {
    if (argc < 3) {
        usage();
        return 2;
    }
    std::string outDir, jsonPath, batchReport;
    const auto settings = parseSettings(argc, argv, outDir, jsonPath, batchReport);
    if (outDir.empty()) {
        std::cerr << "--out-dir obbligatorio\n";
        return 2;
    }
    bc::studio::Report report;
    std::string error;
    if (!bc::studio::processFile(argv[2], outDir, settings, &report, &error)) {
        std::cerr << "elaborazione fallita: " << error << "\n";
        return 1;
    }
    const std::filesystem::path out = std::filesystem::u8path(report.outputPath);
    const std::string json = out.string() + ".report.json";
    const std::string text = out.string() + ".report.txt";
    bc::studio::writeReportJson(json, report, &error);
    bc::studio::writeReportText(text, report, &error);
    std::cout << "scritto: " << report.outputPath << "\n"
              << "eventi: " << report.processedEvents << "\n"
              << "report: " << json << "\n";
    for (const auto& metric : report.metrics) {
        std::printf("  %.3f-%.3f s: %.2f -> %.2f dB (%.2f dB)\n",
                    static_cast<double>(metric.startSample) / report.analysis.sampleRate,
                    static_cast<double>(metric.endSample) / report.analysis.sampleRate,
                    metric.rmsBeforeDb, metric.rmsAfterDb, metric.deltaDb);
    }
    std::printf("fuori intervalli: medio %.3f dB, massimo %.3f dB\n",
                report.outsideMeanDeltaDb, report.outsideMaxDeltaDb);
    return 0;
}

int commandBatch(int argc, char** argv) {
    if (argc < 3) {
        usage();
        return 2;
    }
    std::string outDir, jsonPath, batchReport;
    const auto settings = parseSettings(argc, argv, outDir, jsonPath, batchReport);
    if (outDir.empty()) {
        std::cerr << "--out-dir obbligatorio\n";
        return 2;
    }
    if (batchReport.empty()) {
        batchReport = (std::filesystem::u8path(outDir) / "batch_report.json").u8string();
    }
    std::vector<bc::studio::Report> reports;
    std::string error;
    if (!bc::studio::processFolder(argv[2], outDir, settings, batchReport, &reports, &error)) {
        std::cerr << "batch fallito: " << error << "\n";
        return 1;
    }
    std::cout << "file elaborati: " << reports.size() << "\n"
              << "report batch: " << batchReport << "\n";
    for (const auto& report : reports) {
        std::printf("  %s: %d eventi, fuori max %.3f dB\n",
                    report.outputPath.c_str(), report.processedEvents,
                    report.outsideMaxDeltaDb);
    }
    return 0;
}

int selftest() {
    const auto temp = std::filesystem::temp_directory_path() /
                      ("bc_studio_selftest_" + std::to_string(
                          static_cast<unsigned long long>(std::rand())));
    std::error_code ec;
    std::filesystem::create_directories(temp, ec);
    const std::string input = (temp / "synthetic.wav").u8string();
    const std::string outDir = (temp / "out").u8string();

    const bc::synthetic::TestTake take = bc::synthetic::makeVocalTake();
    bc::AudioBuffer buffer;
    buffer.channels = 1;
    buffer.sampleRate = static_cast<int>(take.sampleRate);
    buffer.samples = take.samples;
    std::string error;
    if (!bc::writeWav(input, buffer, bc::WavFormat::Pcm24, &error)) {
        std::cerr << "selftest: scrittura sintetico fallita: " << error << "\n";
        return 1;
    }

    bc::studio::Settings settings;
    settings.reductionDb = -12.0f;
    settings.fadeMs = 15.0;
    bc::studio::Analysis analysis;
    if (!bc::studio::analyzeFile(input, settings, &analysis, &error)) {
        std::cerr << "selftest: analisi fallita: " << error << "\n";
        return 1;
    }
    if (analysis.events.size() < 2) {
        std::cerr << "selftest: respiri trovati " << analysis.events.size() << " (<2)\n";
        return 1;
    }

    bc::studio::Report report;
    if (!bc::studio::processFile(input, outDir, settings, &report, &error)) {
        std::cerr << "selftest: elaborazione fallita: " << error << "\n";
        return 1;
    }

    bc::AudioBuffer processed;
    if (!bc::readWav(report.outputPath, processed, &error)) {
        std::cerr << "selftest: output non leggibile: " << error << "\n";
        return 1;
    }
    if (processed.sampleRate != buffer.sampleRate || processed.channels != buffer.channels) {
        std::cerr << "selftest: formato di uscita cambiato\n";
        return 1;
    }
    if (std::llabs(processed.frameCount() - buffer.frameCount()) > 1) {
        std::cerr << "selftest: durata cambiata\n";
        return 1;
    }

    std::string sourceHashBefore, sourceHashAfter;
    bc::studio::sha256File(input, sourceHashBefore, &error);
    bc::studio::sha256File(input, sourceHashAfter, &error);
    if (!sourceHashBefore.empty() && sourceHashBefore != sourceHashAfter) {
        std::cerr << "selftest: sorgente modificata\n";
        return 1;
    }

    for (const auto& metric : report.metrics) {
        if (std::abs(metric.deltaDb + 12.0) > 2.5) {
            std::cerr << "selftest: attenuazione evento " << metric.deltaDb << " dB\n";
            return 1;
        }
    }
    if (report.outsideMaxDeltaDb > 0.25) {
        std::cerr << "selftest: fuori intervalli alterato di "
                  << report.outsideMaxDeltaDb << " dB\n";
        return 1;
    }

    std::cout << "SELFTEST OK\n"
              << "  respiri rilevati: " << analysis.events.size() << "\n"
              << "  eventi misurati: " << report.metrics.size() << "\n"
              << "  attenuazione media: ";
    double mean = 0.0;
    for (const auto& metric : report.metrics) mean += metric.deltaDb;
    if (!report.metrics.empty()) mean /= static_cast<double>(report.metrics.size());
    std::cout << mean << " dB\n"
              << "  scostamento fuori: " << report.outsideMaxDeltaDb << " dB\n"
              << "  input: " << input << "\n"
              << "  output: " << report.outputPath << "\n";
    return 0;
}

} // namespace


int commandPlan(int argc, char** argv) {
    if (argc < 3) {
        usage();
        return 2;
    }
    std::string outDir, planPath, batchReport;
    const auto settings = parseSettings(argc, argv, outDir, planPath, batchReport);
    if (planPath.empty()) {
        std::cerr << "--out <plan.json> obbligatorio\n";
        return 2;
    }
    bc::studio::Analysis analysis;
    std::string error;
    if (!bc::studio::analyzeFile(argv[2], settings, &analysis, &error)) {
        std::cerr << "analisi fallita: " << error << "\n";
        return 1;
    }
    bc::studio::EditPlan plan;
    plan.sourcePath = analysis.inputPath;
    plan.sampleRate = analysis.sampleRate;
    plan.channels = analysis.channels;
    plan.settings = settings;
    plan.events = analysis.events;
    for (auto& event : plan.events) {
        event.mode = bc::studio::EditMode::Attenuate;
        event.approved = false;
        event.fadeMs = settings.fadeMs;
    }
    if (!bc::studio::writeEditPlanJson(planPath, plan, &error)) {
        std::cerr << "piano non scritto: " << error << "\n";
        return 1;
    }
    std::cout << "piano scritto: " << planPath << "\n"
              << "eventi proposti: " << plan.events.size() << "\n";
    return 0;
}

int commandEdit(int argc, char** argv) {
    if (argc < 3) {
        usage();
        return 2;
    }
    std::string outDir, planPath, batchReport;
    const auto settings = parseSettings(argc, argv, outDir, planPath, batchReport);
    bc::studio::EditMode mode = bc::studio::EditMode::Attenuate;
    double keepFraction = 0.5;
    bool applyAll = true;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        auto next = [&](std::string& value) {
            if (i + 1 >= argc) return false;
            value = argv[++i];
            return true;
        };
        std::string value;
        if (arg == "--mode" && next(value)) {
            if (!bc::studio::editModeFromName(value, &mode)) {
                std::cerr << "modo non valido: " << value << "\n";
                return 2;
            }
        } else if (arg == "--keep-fraction" && next(value)) {
            double d = 0; if (parseDouble(value, d)) keepFraction = d;
        } else if (arg == "--plan" && next(value)) {
            planPath = value;
        }
    }
    if (outDir.empty()) {
        std::cerr << "--out-dir obbligatorio\n";
        return 2;
    }

    bc::AudioBuffer original;
    std::string error;
    if (!bc::readWav(argv[2], original, &error)) {
        std::cerr << "lettura fallita: " << error << "\n";
        return 1;
    }
    bc::WavInfo info;
    if (!bc::probeWav(argv[2], info, &error)) {
        std::cerr << "intestazione non leggibile: " << error << "\n";
        return 1;
    }

    bc::studio::EditPlan plan;
    if (!planPath.empty()) {
        if (!bc::studio::loadEditPlanJson(planPath, &plan, &error)) {
            std::cerr << "piano non leggibile: " << error << "\n";
            return 1;
        }
    } else {
        bc::studio::Analysis analysis;
        if (!bc::studio::analyzeFile(argv[2], settings, &analysis, &error)) {
            std::cerr << "analisi fallita: " << error << "\n";
            return 1;
        }
        plan.sourcePath = analysis.inputPath;
        plan.sampleRate = analysis.sampleRate;
        plan.channels = analysis.channels;
        plan.settings = settings;
        plan.events = analysis.events;
        for (auto& event : plan.events) {
            event.mode = mode;
            event.keepFraction = keepFraction;
            event.approved = applyAll;
            event.fadeMs = settings.fadeMs;
        }
    }

    std::error_code ec;
    std::filesystem::create_directories(std::filesystem::u8path(outDir), ec);
    const std::filesystem::path inputPath = std::filesystem::u8path(argv[2]);
    const std::string suffix = mode == bc::studio::EditMode::Cut ? "_cut" :
                               (mode == bc::studio::EditMode::Halve ? "_halve" : "_edit");
    const std::string output = (std::filesystem::u8path(outDir) /
        (inputPath.stem().string() + suffix + ".wav")).u8string();

    bc::studio::EditResult result;
    if (!bc::studio::applyEditPlan(original, plan, &result, &error)) {
        std::cerr << "piano non applicabile: " << error << "\n";
        return 1;
    }
    const auto format = info.isFloat ? bc::WavFormat::Float32 :
                        (info.bitsPerSample <= 16 ? bc::WavFormat::Pcm16 : bc::WavFormat::Pcm24);
    if (!bc::studio::writeWavWithMetadata(argv[2], output, result.audio, format, &error)) {
        std::cerr << "scrittura fallita: " << error << "\n";
        return 1;
    }
    const std::string reportPath = output + ".edit.json";
    if (!bc::studio::writeEditReportJson(reportPath, plan, result, output, &error)) {
        std::cerr << "report non scritto: " << error << "\n";
    }
    std::cout << "scritto: " << output << "\n"
              << "durata: " << result.map.originalFrames / static_cast<double>(plan.sampleRate)
              << " -> " << result.map.editedFrames / static_cast<double>(plan.sampleRate)
              << " s\n"
              << "rimossi: " << result.removedSamples << " campioni\n"
              << "report: " << reportPath << "\n";
    return 0;
}

int sessionSelftest() {
    const auto temp = std::filesystem::temp_directory_path() /
                      ("bc_studio_session_" + std::to_string(static_cast<unsigned long long>(std::rand())));
    std::error_code ec;
    std::filesystem::create_directories(temp, ec);
    const std::string path = (temp / "test.bcnstudio.json").u8string();

    bc::studio::SessionData source;
    source.sourcePath = "C:\audio\take.wav";
    bc::EditRegion region;
    region.kind = bc::DetectionKind::Breath;
    region.startSample = 1000;
    region.endSample = 2000;
    region.reductionDb = -12.0f;
    region.enabled = true;
    region.score = 0.9f;
    region.fromDetection = true;
    region.approved = true;
    region.editMode = 2;
    region.keepFraction = 0.35;
    region.fadeMs = 11.0;
    source.regions.push_back(region);
    bc::Correction correction;
    correction.kind = bc::DetectionKind::Breath;
    correction.startSample = 1000;
    correction.endSample = 2000;
    correction.positive = true;
    correction.source = "conferma";
    source.corrections.push_back(correction);

    bc::studio::Event event;
    event.startSample = 1000;
    event.endSample = 2000;
    event.score = 0.9f;
    event.approved = true;
    event.state = "confirmed";
    event.mode = bc::studio::EditMode::Cut;
    event.keepFraction = 0.4;
    event.fadeMs = 12.0;
    source.events.push_back(event);

    std::string error;
    if (!bc::studio::saveSession(path, source, &error)) {
        std::cerr << "session-selftest: salvataggio fallito: " << error << "\n";
        return 1;
    }
    bc::studio::SessionData loaded;
    if (!bc::studio::loadSession(path, &loaded, &error)) {
        std::cerr << "session-selftest: lettura fallita: " << error << "\n";
        return 1;
    }
    if (loaded.sourcePath != source.sourcePath || loaded.regions.size() != 1 ||
        !loaded.regions[0].approved || loaded.regions[0].editMode != 2 ||
        std::abs(loaded.regions[0].keepFraction - 0.35) > 1e-9 ||
        loaded.regions[0].startSample != 1000 || loaded.regions[0].endSample != 2000 ||
        loaded.corrections.size() != 1 || loaded.corrections[0].source != "conferma" ||
        loaded.events.size() != 1 || !loaded.events[0].approved ||
        loaded.events[0].mode != bc::studio::EditMode::Cut ||
        std::abs(loaded.events[0].keepFraction - 0.4) > 1e-9) {
        std::cerr << "session-selftest: dati non conservati\n";
        return 1;
    }
    std::cout << "SESSION SELFTEST OK\n  file: " << path << "\n";
    return 0;
}

int main(int argc, char** argv) {
    if (argc < 2) {
        usage();
        return 2;
    }
    const std::string command = argv[1];
    if (command == "selftest") return selftest();
    if (command == "session-selftest") return sessionSelftest();
    if (command == "plan") return commandPlan(argc, argv);
    if (command == "edit") return commandEdit(argc, argv);
    if (command == "analyze") return commandAnalyze(argc, argv);
    if (command == "process") return commandProcess(argc, argv);
    if (command == "batch") return commandBatch(argc, argv);
    usage();
    return 2;
}
