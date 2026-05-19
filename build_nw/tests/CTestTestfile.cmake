# CMake generated Testfile for 
# Source directory: D:/OmniKillerNexus/modules/okn-network/tests
# Build directory: D:/OmniKillerNexus/modules/okn-network/build_nw/tests
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if(CTEST_CONFIGURATION_TYPE MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test([=[okn-network_tests]=] "D:/OmniKillerNexus/modules/okn-network/build_nw/tests/Debug/okn-network_tests.exe")
  set_tests_properties([=[okn-network_tests]=] PROPERTIES  _BACKTRACE_TRIPLES "D:/OmniKillerNexus/modules/okn-network/tests/CMakeLists.txt;14;add_test;D:/OmniKillerNexus/modules/okn-network/tests/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test([=[okn-network_tests]=] "D:/OmniKillerNexus/modules/okn-network/build_nw/tests/Release/okn-network_tests.exe")
  set_tests_properties([=[okn-network_tests]=] PROPERTIES  _BACKTRACE_TRIPLES "D:/OmniKillerNexus/modules/okn-network/tests/CMakeLists.txt;14;add_test;D:/OmniKillerNexus/modules/okn-network/tests/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
  add_test([=[okn-network_tests]=] "D:/OmniKillerNexus/modules/okn-network/build_nw/tests/MinSizeRel/okn-network_tests.exe")
  set_tests_properties([=[okn-network_tests]=] PROPERTIES  _BACKTRACE_TRIPLES "D:/OmniKillerNexus/modules/okn-network/tests/CMakeLists.txt;14;add_test;D:/OmniKillerNexus/modules/okn-network/tests/CMakeLists.txt;0;")
elseif(CTEST_CONFIGURATION_TYPE MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test([=[okn-network_tests]=] "D:/OmniKillerNexus/modules/okn-network/build_nw/tests/RelWithDebInfo/okn-network_tests.exe")
  set_tests_properties([=[okn-network_tests]=] PROPERTIES  _BACKTRACE_TRIPLES "D:/OmniKillerNexus/modules/okn-network/tests/CMakeLists.txt;14;add_test;D:/OmniKillerNexus/modules/okn-network/tests/CMakeLists.txt;0;")
else()
  add_test([=[okn-network_tests]=] NOT_AVAILABLE)
endif()
