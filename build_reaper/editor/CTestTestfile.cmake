# CMake generated Testfile for 
# Source directory: K:/AI/Auto_Editing/AI_BreathClick/editor
# Build directory: K:/AI/Auto_Editing/AI_BreathClick/build_reaper/editor
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if(CTEST_CONFIGURATION_TYPE MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test(editor_smoke "powershell" "-NoProfile" "-ExecutionPolicy" "Bypass" "-File" "K:/AI/Auto_Editing/AI_BreathClick/editor/smoke_test.ps1" "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/Debug/bc_editor.exe" "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/Debug/bc_cli.exe")
  set_tests_properties(editor_smoke PROPERTIES  FOLDER "editor" TIMEOUT "180" _BACKTRACE_TRIPLES "K:/AI/Auto_Editing/AI_BreathClick/editor/CMakeLists.txt;54;add_test;K:/AI/Auto_Editing/AI_BreathClick/editor/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test(editor_smoke "powershell" "-NoProfile" "-ExecutionPolicy" "Bypass" "-File" "K:/AI/Auto_Editing/AI_BreathClick/editor/smoke_test.ps1" "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/Release/bc_editor.exe" "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/Release/bc_cli.exe")
  set_tests_properties(editor_smoke PROPERTIES  FOLDER "editor" TIMEOUT "180" _BACKTRACE_TRIPLES "K:/AI/Auto_Editing/AI_BreathClick/editor/CMakeLists.txt;54;add_test;K:/AI/Auto_Editing/AI_BreathClick/editor/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
  add_test(editor_smoke "powershell" "-NoProfile" "-ExecutionPolicy" "Bypass" "-File" "K:/AI/Auto_Editing/AI_BreathClick/editor/smoke_test.ps1" "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/MinSizeRel/bc_editor.exe" "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/MinSizeRel/bc_cli.exe")
  set_tests_properties(editor_smoke PROPERTIES  FOLDER "editor" TIMEOUT "180" _BACKTRACE_TRIPLES "K:/AI/Auto_Editing/AI_BreathClick/editor/CMakeLists.txt;54;add_test;K:/AI/Auto_Editing/AI_BreathClick/editor/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test(editor_smoke "powershell" "-NoProfile" "-ExecutionPolicy" "Bypass" "-File" "K:/AI/Auto_Editing/AI_BreathClick/editor/smoke_test.ps1" "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/RelWithDebInfo/bc_editor.exe" "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/RelWithDebInfo/bc_cli.exe")
  set_tests_properties(editor_smoke PROPERTIES  FOLDER "editor" TIMEOUT "180" _BACKTRACE_TRIPLES "K:/AI/Auto_Editing/AI_BreathClick/editor/CMakeLists.txt;54;add_test;K:/AI/Auto_Editing/AI_BreathClick/editor/CMakeLists.txt;0;")
else()
  add_test(editor_smoke NOT_AVAILABLE)
endif()
