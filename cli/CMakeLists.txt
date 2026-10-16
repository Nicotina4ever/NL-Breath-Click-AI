# ============================================================================
#  cli — strumento offline bc_cli
# ============================================================================
project(bc_cli LANGUAGES CXX)

set(CLI_SOURCES main.cpp)
if(WIN32)
    list(APPEND CLI_SOURCES "${CMAKE_SOURCE_DIR}/assets/breathclick.rc")
endif()

add_executable(bc_cli ${CLI_SOURCES})

target_include_directories(bc_cli PRIVATE
    "${CMAKE_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/core/include")

target_link_libraries(bc_cli PRIVATE ai_breathclick_core)

if(MSVC)
    target_link_options(bc_cli PRIVATE "/WHOLEARCHIVE:ai_breathclick_core")
endif()

set_target_properties(bc_cli PROPERTIES
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    FOLDER "tools")

bc_deploy_runtime_dependencies(bc_cli)

# ---------------------------------------------------------------------------
#  Copia dei modelli accanto all'eseguibile, cosi' `bc_cli analyze` trova il
#  gate vocale senza dover indicare percorsi.
# ---------------------------------------------------------------------------
if(EXISTS "${MODELS_DIR}/breath-detector.onnx")
    add_custom_command(TARGET bc_cli POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E make_directory "$<TARGET_FILE_DIR:bc_cli>/models"
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${MODELS_DIR}/breath-detector.onnx"
            "$<TARGET_FILE_DIR:bc_cli>/models/"
        COMMENT "Copia il modello VAD accanto a bc_cli")
endif()

# Test di verifica funzionale: se il selftest fallisce, la build fallisce.
add_test(NAME bc_cli_selftest COMMAND bc_cli selftest)
set_tests_properties(bc_cli_selftest PROPERTIES
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:bc_cli>"
    TIMEOUT 600)
