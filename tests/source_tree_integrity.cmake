if(NOT DEFINED G4W_SOURCE_DIR OR NOT DEFINED G4W_TEST_DIR)
  message(FATAL_ERROR "Test paths are required")
endif()
file(MAKE_DIRECTORY "${G4W_TEST_DIR}")
file(WRITE "${G4W_TEST_DIR}/a.txt" "abc")
set(expected "ebc642b306105289b01bbf230020db373baadb7aaac340e2392f14a735650705")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DROOT=${G4W_TEST_DIR}" "-DEXPECTED=${expected}"
  -P "${G4W_SOURCE_DIR}/cmake/verify-source-tree.cmake" RESULT_VARIABLE valid)
if(NOT valid EQUAL 0)
  message(FATAL_ERROR "Valid source tree was rejected")
endif()
file(WRITE "${G4W_TEST_DIR}/a.txt" "corrupted")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DROOT=${G4W_TEST_DIR}" "-DEXPECTED=${expected}"
  -P "${G4W_SOURCE_DIR}/cmake/verify-source-tree.cmake" RESULT_VARIABLE bad
  OUTPUT_QUIET ERROR_QUIET)
if(bad EQUAL 0)
  message(FATAL_ERROR "Corrupt source tree was accepted")
endif()
file(WRITE "${G4W_TEST_DIR}/a.txt" "abc")
file(WRITE "${G4W_TEST_DIR}/extra.txt" "unexpected")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DROOT=${G4W_TEST_DIR}" "-DEXPECTED=${expected}"
  -P "${G4W_SOURCE_DIR}/cmake/verify-source-tree.cmake" RESULT_VARIABLE extra
  OUTPUT_QUIET ERROR_QUIET)
if(extra EQUAL 0)
  message(FATAL_ERROR "Unexpected source tree file was accepted")
endif()
file(REMOVE "${G4W_TEST_DIR}/extra.txt")
file(REMOVE "${G4W_TEST_DIR}/a.txt")
