xe_test_suite(xenia-apu-tests ${CMAKE_CURRENT_SOURCE_DIR}
  LINKS fmt xenia-base xenia-core xenia-cpu
)
target_include_directories(xenia-apu-tests PRIVATE ${PROJECT_SOURCE_DIR}/..)
