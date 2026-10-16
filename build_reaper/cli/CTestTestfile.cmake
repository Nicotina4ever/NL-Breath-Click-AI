# CMake generated Testfile for 
# Source directory: K:/AI/Auto_Editing/AI_BreathClick/cli
# Build directory: K:/AI/Auto_Editing/AI_BreathClick/build_reaper/cli
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if(CTEST_CONFIGURATION_TYPE MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test(bc_cli_selftest "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/Debug/bc_cli.exe" "selftest")
  set_tests_properties(bc_cli_selftest PROPERTIES  TIMEOUT "600" WORKING_DIRECTORY "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/Debug" _BACKTRACE_TRIPLES "K:/AI/Auto_Editing/AI_BreathClick/cli/CMakeLists.txt;38;add_test;K:/AI/Auto_Editing/AI_BreathClick/cli/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test(bc_cli_selftest "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/Release/bc_cli.exe" "selftest")
  set_tests_properties(bc_cli_selftest PROPERTIES  TIMEOUT "600" WORKING_DIRECTORY "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/Release" _BACKTRACE_TRIPLES "K:/AI/Auto_Editing/AI_BreathClick/cli/CMakeLists.txt;38;add_test;K:/AI/Auto_Editing/AI_BreathClick/cli/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
  add_test(bc_cli_selftest "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/MinSizeRel/bc_cli.exe" "selftest")
  set_tests_properties(bc_cli_selftest PROPERTIES  TIMEOUT "600" WORKING_DIRECTORY "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/MinSizeRel" _BACKTRACE_TRIPLES "K:/AI/Auto_Editing/AI_BreathClick/cli/CMakeLists.txt;38;add_test;K:/AI/Auto_Editing/AI_BreathClick/cli/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test(bc_cli_selftest "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/RelWithDebInfo/bc_cli.exe" "selftest")
  set_tests_properties(bc_cli_selftest PROPERTIES  TIMEOUT "600" WORKING_DIRECTORY "K:/AI/Auto_Editing/AI_BreathClick/build_reaper/bin/RelWithDebInfo" _BACKTRACE_TRIPLES "K:/AI/Auto_Editing/AI_BreathClick/cli/CMakeLists.txt;38;add_test;K:/AI/Auto_Editing/AI_BreathClick/cli/CMakeLists.txt;0;")
else()
  add_test(bc_cli_selftest NOT_AVAILABLE)
endif()
