# ============================================================================
#  tests — verifica automatica del motore
# ============================================================================
project(bc_tests LANGUAGES CXX)

add_executable(bc_tests test_core.cpp)

target_include_directories(bc_tests PRIVATE
    "${CMAKE_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/core/include")

target_link_libraries(bc_tests PRIVATE ai_breathclick_core)

if(MSVC)
    target_link_options(bc_tests PRIVATE "/WHOLEARCHIVE:ai_breathclick_core")
endif()

set_target_properties(bc_tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    FOLDER "tests")

bc_deploy_runtime_dependencies(bc_tests)

add_test(NAME bc_tests COMMAND bc_tests)
set_tests_properties(bc_tests PROPERTIES
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:bc_tests>"
    TIMEOUT 600)

# ---------------------------------------------------------------------------
#  Prove del documento dell'editor (modello di editing e cronologia)
# ---------------------------------------------------------------------------
add_executable(bc_document_tests test_document.cpp)

target_include_directories(bc_document_tests PRIVATE
    "${CMAKE_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/core/include")

target_link_libraries(bc_document_tests PRIVATE ai_breathclick_core)

if(MSVC)
    target_link_options(bc_document_tests PRIVATE "/WHOLEARCHIVE:ai_breathclick_core")
endif()

set_target_properties(bc_document_tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    FOLDER "tests")

bc_deploy_runtime_dependencies(bc_document_tests)

add_test(NAME bc_document_tests COMMAND bc_document_tests)
set_tests_properties(bc_document_tests PROPERTIES
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:bc_document_tests>"
    TIMEOUT 600)

# ---------------------------------------------------------------------------
#  Rilevatore di silenzio con isteresi
# ---------------------------------------------------------------------------
add_executable(bc_silence_tests test_silence.cpp)

target_include_directories(bc_silence_tests PRIVATE
    "${CMAKE_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/core/include")

target_link_libraries(bc_silence_tests PRIVATE ai_breathclick_core)

if(MSVC)
    target_link_options(bc_silence_tests PRIVATE "/WHOLEARCHIVE:ai_breathclick_core")
endif()

set_target_properties(bc_silence_tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    FOLDER "tests")

bc_deploy_runtime_dependencies(bc_silence_tests)

add_test(NAME bc_silence_tests COMMAND bc_silence_tests)
set_tests_properties(bc_silence_tests PROPERTIES
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:bc_silence_tests>"
    TIMEOUT 120)

# ---------------------------------------------------------------------------
#  Feature dei segmenti e candidati larghi
# ---------------------------------------------------------------------------
add_executable(bc_feature_tests test_features.cpp)

target_include_directories(bc_feature_tests PRIVATE
    "${CMAKE_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/core/include")

target_link_libraries(bc_feature_tests PRIVATE ai_breathclick_core)

if(MSVC)
    target_link_options(bc_feature_tests PRIVATE "/WHOLEARCHIVE:ai_breathclick_core")
endif()

set_target_properties(bc_feature_tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    FOLDER "tests")

bc_deploy_runtime_dependencies(bc_feature_tests)

add_test(NAME bc_feature_tests COMMAND bc_feature_tests)
set_tests_properties(bc_feature_tests PROPERTIES
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:bc_feature_tests>"
    TIMEOUT 120)

# ---------------------------------------------------------------------------
#  Progetto multi-file: roundtrip, percorsi relativi e riscrittura atomica.
# ---------------------------------------------------------------------------
add_executable(bc_project_tests
    test_project.cpp
    "${CMAKE_SOURCE_DIR}/standalone/studio_project.cpp")

target_include_directories(bc_project_tests PRIVATE
    "${CMAKE_SOURCE_DIR}"
    "${CMAKE_SOURCE_DIR}/core/include"
    "${CMAKE_SOURCE_DIR}/standalone")

target_link_libraries(bc_project_tests PRIVATE ai_breathclick_core)
if(MSVC)
    target_link_options(bc_project_tests PRIVATE "/WHOLEARCHIVE:ai_breathclick_core")
endif()
set_target_properties(bc_project_tests PROPERTIES
    CXX_STANDARD 17
    CXX_STANDARD_REQUIRED ON
    RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
    FOLDER "tests")
bc_deploy_runtime_dependencies(bc_project_tests)

add_test(NAME bc_project_tests COMMAND bc_project_tests)
set_tests_properties(bc_project_tests PROPERTIES
    WORKING_DIRECTORY "$<TARGET_FILE_DIR:bc_project_tests>"
    TIMEOUT 120)
