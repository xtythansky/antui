# Examples for AntUI

if(ANTUI_BUILD_EXAMPLES)
  add_executable(basic_example basic_example.cc)
  target_link_libraries(basic_example PRIVATE antui::antui)

  add_executable(conch_example conch_example.cc)
  target_link_libraries(conch_example PRIVATE antui::antui)
endif()
