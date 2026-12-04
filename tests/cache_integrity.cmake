if(NOT DEFINED G4W_SOURCE_DIR OR NOT DEFINED G4W_TEST_DIR)
  message(FATAL_ERROR "Test paths are required")
endif()
file(MAKE_DIRECTORY "${G4W_TEST_DIR}")
set(archive "${G4W_TEST_DIR}/fixture.zip")
set(hash "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad")
file(WRITE "${archive}" "abc")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DARCHIVE=${archive}" "-DSHA256=${hash}"
  -P "${G4W_SOURCE_DIR}/cmake/verify-archive.cmake" RESULT_VARIABLE good)
if(NOT good EQUAL 0)
  message(FATAL_ERROR "Valid cached archive was rejected")
endif()
file(WRITE "${archive}" "corrupted")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DARCHIVE=${archive}" "-DSHA256=${hash}"
  -P "${G4W_SOURCE_DIR}/cmake/verify-archive.cmake" RESULT_VARIABLE bad
  OUTPUT_QUIET ERROR_QUIET)
if(bad EQUAL 0)
  message(FATAL_ERROR "Corrupt cached archive was accepted")
endif()
file(REMOVE "${archive}")
execute_process(COMMAND "${CMAKE_COMMAND}" "-DARCHIVE=${archive}" "-DSHA256=${hash}"
  -P "${G4W_SOURCE_DIR}/cmake/verify-archive.cmake" RESULT_VARIABLE missing
  OUTPUT_QUIET ERROR_QUIET)
if(missing EQUAL 0)
  message(FATAL_ERROR "Missing cached archive was accepted")
endif()
