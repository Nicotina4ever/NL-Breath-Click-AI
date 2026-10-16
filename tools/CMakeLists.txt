# ============================================================================
#  tools — diagnostica e verifica
# ============================================================================
project(bc_tools LANGUAGES CXX)

# ---------------------------------------------------------------------------
#  bc_plugin_check: carica e collauda il plugin VST3
#  (solo se il plugin e' stato compilato)
# ---------------------------------------------------------------------------
if(BC_BUILD_VST3 AND TARGET BreathClickVST3)
    add_executable(bc_plugin_check
        plugin_check.cpp
        # sdk_hosting non include l'implementazione di caricamento moduli ne'
        # PlugProvider: vanno aggiunti esplicitamente.
        "${VST3_SDK_ROOT}/public.sdk/source/vst/hosting/module_win32.cpp"
        "${VST3_SDK_ROOT}/public.sdk/source/vst/hosting/plugprovider.cpp")

    target_include_directories(bc_plugin_check PRIVATE
        "${VST3_SDK_ROOT}"
        "${VST3_SDK_ROOT}/public.sdk/source/vst"
        "${VST3_SDK_ROOT}/public.sdk/source/vst/hosting"
        "${VST3_SDK_ROOT}/pluginterfaces/vst"
        "${VST3_SDK_ROOT}/pluginterfaces/base")

    target_link_libraries(bc_plugin_check PRIVATE
        sdk_hosting
        sdk
        sdk_common
        base
        pluginterfaces)

    if(WIN32)
        target_link_libraries(bc_plugin_check PRIVATE shell32 ole32 oleaut32)
    endif()

    set_target_properties(bc_plugin_check PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin"
        FOLDER "tools")

    add_dependencies(bc_plugin_check BreathClickVST3)

    add_test(NAME vst3_plugin_check
        COMMAND bc_plugin_check "$<TARGET_FILE:BreathClickVST3>")
    set_tests_properties(vst3_plugin_check PROPERTIES
        WORKING_DIRECTORY "$<TARGET_FILE_DIR:BreathClickVST3>"
        TIMEOUT 300)

    # -----------------------------------------------------------------------
    #  Validator ufficiale Steinberg
    #  E' il controllo autorevole sulla conformita' del plugin allo standard.
    #  Richiede il bundle installato, quindi la prova di installazione fa da
    #  fixture per quella di validazione.
    # -----------------------------------------------------------------------
    if(TARGET validator)
        add_test(NAME vst3_bundle_install
            COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_BINARY_DIR}"
                    --config $<CONFIG>)
        set_tests_properties(vst3_bundle_install PROPERTIES
            FIXTURES_SETUP vst3_bundle
            TIMEOUT 600)

        add_test(NAME vst3_validator
            COMMAND validator "${VST3_INSTALL_DIR}/BreathClickVST3.vst3")
        set_tests_properties(vst3_validator PROPERTIES
            FIXTURES_REQUIRED vst3_bundle
            TIMEOUT 600)
    endif()
endif()
