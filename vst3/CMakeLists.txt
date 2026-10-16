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
# bundle: onnxruntime.dll, il provider CUDA e cuDNN quando presenti.
bc_deploy_runtime_dependencies(BreathClickVST3)

# Modello VAD accanto al plugin.
if(EXISTS "${MODELS_DIR}/breath-detector.onnx")
    add_custom_command(TARGET BreathClickVST3 POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:BreathClickVST3>/models"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${MODELS_DIR}/breath-detector.onnx"
            "$<TARGET_FILE_DIR:BreathClickVST3>/models/"
        COMMENT "Copia il modello VAD accanto al plugin")
endif()

# ---------------------------------------------------------------------------
#  Bundle VST3
#  Struttura richiesta dallo standard e dal validator di Steinberg:
#     BreathClickVST3.vst3/Contents/x86_64-win/BreathClickVST3.vst3
#  Le DLL delle dipendenze e il modello vanno nella stessa cartella del binario,
#  perche' e' li' che Windows le cerca.
# ---------------------------------------------------------------------------
set(VST3_BUNDLE_DIR "${VST3_INSTALL_DIR}/BreathClickVST3.vst3/Contents/x86_64-win")
set(VST3_BUNDLE_RESOURCES "${VST3_INSTALL_DIR}/BreathClickVST3.vst3/Contents/Resources")

install(TARGETS BreathClickVST3
    RUNTIME DESTINATION "${VST3_BUNDLE_DIR}"
    LIBRARY DESTINATION "${VST3_BUNDLE_DIR}")

# Dipendenze di runtime dentro il bundle.
install(FILES
    "${CMAKE_BINARY_DIR}/bin/Release/onnxruntime.dll"
    DESTINATION "${VST3_BUNDLE_DIR}" OPTIONAL)

if(BC_HAS_CUDA AND BC_DEPLOY_GPU_RUNTIME)
    install(FILES
        "${CMAKE_BINARY_DIR}/bin/Release/onnxruntime_providers_cuda.dll"
        "${CMAKE_BINARY_DIR}/bin/Release/onnxruntime_providers_shared.dll"
        DESTINATION "${VST3_BUNDLE_DIR}" OPTIONAL)
    foreach(dll IN LISTS BC_CUDNN_DLLS)
        get_filename_component(dllName "${dll}" NAME)
        install(FILES "${CMAKE_BINARY_DIR}/bin/Release/${dllName}"
            DESTINATION "${VST3_BUNDLE_DIR}" OPTIONAL)
    endforeach()
endif()

if(EXISTS "${MODELS_DIR}/breath-detector.onnx")
    install(FILES "${MODELS_DIR}/breath-detector.onnx"
        DESTINATION "${VST3_BUNDLE_DIR}/models")
endif()
