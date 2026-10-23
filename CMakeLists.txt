cmake_minimum_required(VERSION 3.16)

project(AI_BreathClick
    VERSION 0.2.0
    DESCRIPTION "Riduzione automatica di respiri e click in registrazioni vocali"
    LANGUAGES C CXX)

# ============================================================================
#  Impostazioni globali
# ============================================================================
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_C_STANDARD 99)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_INCLUDE_CURRENT_DIR ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

enable_testing()

# ============================================================================
#  Percorsi delle dipendenze
#  I percorsi possono essere sovrascritti da variabili d'ambiente, cosi' il
#  progetto si compila anche se le dipendenze sono altrove.
# ============================================================================
set(THIRD_PARTY_DIR "${CMAKE_SOURCE_DIR}/third_party")

# ============================================================================
#  Opzioni
# ============================================================================
# ---------------------------------------------------------------------------
#  Componenti attivi di BreathClick Studio.
#  VST3 ed estensione C++ REAPER non fanno parte della build corrente:
#  l'integrazione REAPER P1 e' congelata in reaper/ e vive sul branch locale
#  dedicato, senza essere compilata da questa configurazione.
# ---------------------------------------------------------------------------
option(BC_BUILD_CLI       "Compila la CLI offline e le utilita' di test" ON)
option(BC_BUILD_EDITOR    "Compila la GUI/editor condivisa"             ON)
option(BC_BUILD_STUDIO    "Compila BreathClick Studio"                 ON)
option(BC_BUILD_TESTS     "Compila i test"                              ON)

if(NOT BC_BUILD_CLI AND NOT BC_BUILD_STUDIO)
    message(FATAL_ERROR "Nessun componente selezionato: abilitare almeno BC_BUILD_CLI o BC_BUILD_STUDIO")
endif()

# ============================================================================
#  kissfft — compilato dai sorgenti
#  In precedenza veniva linkata una libreria precompilata (kissfft-float.lib)
#  e FFTW3, che non era utilizzata da nessuna riga di codice. Compilarla dai
#  sorgenti elimina una dipendenza binaria fragile e garantisce coerenza di
#  architettura e CRT.
# ============================================================================
add_library(kissfft STATIC
    "${THIRD_PARTY_DIR}/kissfft/kiss_fft.c"
    "${THIRD_PARTY_DIR}/kissfft/kiss_fftr.c")

target_include_directories(kissfft PUBLIC "${THIRD_PARTY_DIR}/kissfft")

if(MSVC)
    # kissfft e' C: alcuni avvisi di conversione non sono azionabili qui.
    target_compile_options(kissfft PRIVATE /W0)
else()
    target_compile_options(kissfft PRIVATE -w)
endif()

set_target_properties(kissfft PROPERTIES FOLDER "third_party")

# ============================================================================
add_subdirectory(third_party/lame)
# Il codec MP3 e' opzionale: l'applicazione non lo importa all'avvio.
# La DLL viene comunque costruita e copiata accanto agli eseguibili.
foreach(bc_codec_target bc_studio bc_studio_cli bc_editor)
    if(TARGET ${bc_codec_target} AND TARGET mp3lame)
        add_dependencies(${bc_codec_target} mp3lame)
        add_custom_command(TARGET ${bc_codec_target} POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_if_different
                    "$<TARGET_FILE:mp3lame>" "$<TARGET_FILE_DIR:${bc_codec_target}>"
            COMMENT "Copia codec MP3 accanto all'eseguibile")
    endif()
endforeach()

# ============================================================================
add_subdirectory(core)

if(BC_BUILD_CLI)
    add_subdirectory(cli)
endif()

if(BC_BUILD_EDITOR)
    add_subdirectory(editor)
endif()

if(BC_BUILD_STUDIO)
    add_subdirectory(standalone)
endif()

if(BC_BUILD_TESTS)
    add_subdirectory(tests)
endif()

# ============================================================================
#  Opzioni di compilazione
# ============================================================================
if(MSVC)
    add_compile_options(/W4 /permissive- /utf-8 /wd4101 /wd4244 /wd4267 /wd4996 /MP)
    add_compile_definitions(_USE_MATH_DEFINES NOMINMAX _CRT_SECURE_NO_WARNINGS)
else()
    add_compile_options(-Wall -Wextra -Wno-unused-parameter)
endif()

# ============================================================================
#  Riepilogo
# ============================================================================
message(STATUS "")
message(STATUS "================ Riepilogo configurazione ================")
message(STATUS "  Versione          : ${PROJECT_VERSION}")
message(STATUS "  CLI offline       : ${BC_BUILD_CLI}")
message(STATUS "  Editor waveform   : ${BC_BUILD_EDITOR}")
message(STATUS "  Test              : ${BC_BUILD_TESTS}")
message(STATUS "  Accelerazione NPU : rimossa (non funzionante)")
message(STATUS "  Inferenza         : DSP su CPU, nessun runtime esterno")
message(STATUS "==========================================================")
message(STATUS "")
