cmake_minimum_required(VERSION 3.16)

project(AI_BreathClick
    VERSION 3.0.0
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

if(DEFINED ENV{VST3_SDK_DIR})
    set(VST3_SDK_ROOT "$ENV{VST3_SDK_DIR}")
else()
    set(VST3_SDK_ROOT "${CMAKE_SOURCE_DIR}/VST_SDK/vst3sdk")
endif()

if(DEFINED ENV{REAPER_SDK_DIR})
    set(REAPER_SDK_ROOT "$ENV{REAPER_SDK_DIR}")
else()
    set(REAPER_SDK_ROOT "${THIRD_PARTY_DIR}/reaper_sdk")
endif()

# ============================================================================
#  Opzioni
# ============================================================================
# ---------------------------------------------------------------------------
#  VST3 ed estensione REAPER: SPENTI per default.
#
#  Non perche' non funzionino, ma perche' non servono piu' al flusso normale.
#
#  L'estensione viene caricata da REAPER a OGNI avvio, anche quando non la si
#  usa. L'integrazione con REAPER ora si fa con gli script Lua in reaper_lua/:
#  sono file di testo, REAPER li legge solo quando lanci l'azione, e il modello
#  AI non entra mai in REAPER perche' gira in un processo separato.
#
#  Il VST3 serve solo per un'analisi in tempo reale, che non e' il caso d'uso.
#  Chi vuole provarli li accende con -DBC_BUILD_VST3=ON -DBC_BUILD_REAPER=ON.
# ---------------------------------------------------------------------------
option(BC_BUILD_VST3      "Compila il plugin VST3 (non necessario)"      OFF)
option(BC_BUILD_REAPER    "Compila l'estensione REAPER (non necessaria)" OFF)
option(BC_BUILD_CLI       "Compila la CLI offline"                       ON)
option(BC_BUILD_EDITOR    "Compila l'editor waveform"                    ON)
option(BC_BUILD_STUDIO    "Compila BreathClick Studio e la CLI condivisa" ON)
option(BC_BUILD_TESTS     "Compila i test"                               ON)

if(NOT BC_BUILD_VST3 AND NOT BC_BUILD_REAPER AND NOT BC_BUILD_CLI)
    message(FATAL_ERROR "Nessun componente selezionato: abilitare almeno uno tra "
                        "BC_BUILD_VST3, BC_BUILD_REAPER, BC_BUILD_CLI")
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

if(BC_BUILD_VST3)
    if(EXISTS "${VST3_SDK_ROOT}/CMakeLists.txt")
        # VSTGUI non serve: la GUI di questo plugin e' scritta direttamente su
        # Win32. Disabilitarlo evita di compilare centinaia di file inutili
        # (e gli errori di compilazione della versione SDK presente).
        set(SMTG_ENABLE_VSTGUI_SUPPORT OFF CACHE BOOL "VSTGUI disabilitato: GUI Win32 diretta" FORCE)

        add_subdirectory("${VST3_SDK_ROOT}" "${CMAKE_BINARY_DIR}/vst3sdk_build")
        smtg_enable_vst3_sdk()
        add_subdirectory(vst3)
    else()
        message(WARNING "VST3 SDK non trovato in ${VST3_SDK_ROOT}: plugin VST3 non compilato")
    endif()
endif()

if(BC_BUILD_REAPER)
    if(EXISTS "${REAPER_SDK_ROOT}/reaper_plugin.h")
        add_subdirectory(reaper_ext)
    else()
        message(WARNING "REAPER SDK non trovato in ${REAPER_SDK_ROOT}: estensione non compilata")
    endif()
endif()

add_subdirectory(tools)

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
message(STATUS "  Plugin VST3       : ${BC_BUILD_VST3}")
message(STATUS "  Estensione REAPER : ${BC_BUILD_REAPER}")
message(STATUS "  CLI offline       : ${BC_BUILD_CLI}")
message(STATUS "  Editor waveform   : ${BC_BUILD_EDITOR}")
message(STATUS "  Test              : ${BC_BUILD_TESTS}")
message(STATUS "  Accelerazione NPU : rimossa (non funzionante)")
message(STATUS "  Inferenza         : DSP su CPU, nessun runtime esterno")
message(STATUS "==========================================================")
message(STATUS "")
