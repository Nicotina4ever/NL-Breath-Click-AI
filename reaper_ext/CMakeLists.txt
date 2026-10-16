# ============================================================================
#  reaper_ext — estensione REAPER
#
#  Una sola unita' di compilazione: l'estensione e' compatta e tenere insieme
#  registrazione, azioni e utility evita header condivisi superflui.
# ============================================================================
project(reaper_breathclick LANGUAGES CXX)

add_library(reaper_breathclick SHARED
    src/reaper_breathclick.cpp)

target_include_directories(reaper_breathclick PRIVATE
    "${CMAKE_SOURCE_DIR}/core/include"
    "${REAPER_SDK_ROOT}"
    "${REAPER_SDK_ROOT}/WDL")

target_link_libraries(reaper_breathclick PRIVATE ai_breathclick_core)

if(MSVC)
    target_link_options(reaper_breathclick PRIVATE
        "/WHOLEARCHIVE:ai_breathclick_core")
    # Le estensioni REAPER non devono esportare i simboli del runtime C++.
    set_target_properties(reaper_breathclick PROPERTIES
        PREFIX ""
        SUFFIX ".dll"
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
        FOLDER "reaper")
else()
    set_target_properties(reaper_breathclick PROPERTIES
        PREFIX ""
        CXX_STANDARD 17
        CXX_STANDARD_REQUIRED ON
        LIBRARY_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
        FOLDER "reaper")
endif()

# onnxruntime.dll (e, se richiesto, provider CUDA e cuDNN) devono stare accanto
# alla DLL dell'estensione: REAPER la carica da %APPDATA%\REAPER\UserPlugins.
bc_deploy_runtime_dependencies(reaper_breathclick)

if(EXISTS "${MODELS_DIR}/breath-detector.onnx")
    add_custom_command(TARGET reaper_breathclick POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory
            "$<TARGET_FILE_DIR:reaper_breathclick>/models"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${MODELS_DIR}/breath-detector.onnx"
            "$<TARGET_FILE_DIR:reaper_breathclick>/models/"
        COMMENT "Copia il modello VAD accanto all'estensione")
endif()

set(REAPER_INSTALL_DIR "${CMAKE_BINARY_DIR}/dist/REAPER/UserPlugins" CACHE PATH
    "Cartella in cui installare l'estensione (UserPlugins di REAPER)")

install(TARGETS reaper_breathclick
    LIBRARY DESTINATION "${REAPER_INSTALL_DIR}"
    RUNTIME DESTINATION "${REAPER_INSTALL_DIR}")

# Le dipendenze di runtime vanno installate INSIEME alla DLL, non solo copiate
# accanto ai binari di compilazione.
#
# Senza questo, `cmake --install` produceva una cartella con la sola
# reaper_breathclick.dll: REAPER la caricava, non trovava onnxruntime.dll e
# l'estensione falliva in blocco. Le azioni non comparivano e non c'era modo di
# capire perche', perche' l'errore avviene prima che l'estensione possa
# scrivere qualcosa nella console.
install(FILES "${CMAKE_BINARY_DIR}/bin/Release/onnxruntime.dll"
        DESTINATION "${REAPER_INSTALL_DIR}" OPTIONAL)

if(BC_HAS_CUDA AND BC_DEPLOY_GPU_RUNTIME)
    install(FILES
        "${CMAKE_BINARY_DIR}/bin/Release/onnxruntime_providers_cuda.dll"
        "${CMAKE_BINARY_DIR}/bin/Release/onnxruntime_providers_shared.dll"
        DESTINATION "${REAPER_INSTALL_DIR}" OPTIONAL)
    foreach(dll IN LISTS BC_CUDNN_DLLS)
        get_filename_component(dllName "${dll}" NAME)
        install(FILES "${CMAKE_BINARY_DIR}/bin/Release/${dllName}"
                DESTINATION "${REAPER_INSTALL_DIR}" OPTIONAL)
    endforeach()
endif()

# Il modello VAD sta in una sottocartella: l'estensione lo cerca come
# <cartella dell'estensione>/models/breath-detector.onnx.
if(EXISTS "${MODELS_DIR}/breath-detector.onnx")
    install(FILES "${MODELS_DIR}/breath-detector.onnx"
            DESTINATION "${REAPER_INSTALL_DIR}/models")
endif()
