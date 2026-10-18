# ============================================================================
#  vst3 — plugin BreathClick AI Reducer
# ============================================================================
project(BreathClickVST3 LANGUAGES CXX)

set(VST3_INSTALL_DIR "${CMAKE_BINARY_DIR}/dist/VST3" CACHE PATH
    "Cartella in cui installare il bundle VST3")

set(PLUGIN_SOURCES
    BreathClickVST3/plugin.cpp
    BreathClickVST3/processor.cpp
    BreathClickVST3/controller.cpp
    BreathClickVST3/runtime_state.cpp
    BreathClickVST3/analysis_engine.cpp
    BreathClickVST3/editor.cpp)

# L'icona finisce dentro il binario del plugin: e' cosi' che Windows la mostra
# nel browser dei plugin del DAW.
if(WIN32)
    list(APPEND PLUGIN_SOURCES "${CMAKE_SOURCE_DIR}/assets/breathclick.rc")
endif()

add_library(BreathClickVST3 MODULE ${PLUGIN_SOURCES})

target_include_directories(BreathClickVST3 PRIVATE
    "${CMAKE_CURRENT_SOURCE_DIR}/BreathClickVST3"
    "${CMAKE_SOURCE_DIR}/core/include"
    "${VST3_SDK_ROOT}"
    "${VST3_SDK_ROOT}/public.sdk/source/vst")

target_link_libraries(BreathClickVST3 PRIVATE
    ai_breathclick_core
    sdk
    sdk_hosting
    base
    pluginterfaces)

if(MSVC)
    target_link_options(BreathClickVST3 PRIVATE "/WHOLEARCHIVE:ai_breathclick_core")
    target_link_libraries(BreathClickVST3 PRIVATE comctl32 gdi32 user32)
endif()

set_target_properties(BreathClickVST3 PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    PREFIX ""
    OUTPUT_NAME "BreathClickVST3"
    # Su Windows il binario di un plugin VST3 usa l'estensione .vst3.
    SUFFIX ".vst3"
    # Con i generatori multi-configurazione (Visual Studio) CMake aggiunge da
    # sola la sottocartella della configurazione: non va indicata qui.
    LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    FOLDER "vst3")

# Le DLL delle dipendenze devono stare accanto alla DLL del plugin, dentro il
# bundle. Oggi il plugin non ha dipendenze di inferenza: il rilevamento e' DSP
# puro. Il pacchetto AI aggiunge onnxruntime.dll in un secondo momento.
bc_deploy_runtime_dependencies(BreathClickVST3)

# Modello VAD accanto al plugin.
