# Tests for AntUI

if(ANTUI_BUILD_TESTS)
  add_executable(antui_tests test_main.cc)
  target_link_libraries(antui_tests PRIVATE antui::antui)

  # Add test
  add_test(NAME antui_unit_tests COMMAND antui_tests)
endif()
