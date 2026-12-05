if(NOT DEFINED G4W_PATCH_ROOT OR NOT DEFINED G4W_PATCH_FILE OR NOT DEFINED G4W_PROJECT_ROOT)
  message(FATAL_ERROR "Patch root, file and project root are required")
endif()
find_program(g4w_git NAMES git REQUIRED)
set(g4w_git_env "${CMAKE_COMMAND}" -E env --unset=GIT_CONFIG_COUNT
  --unset=GIT_DIR --unset=GIT_WORK_TREE --unset=GIT_INDEX_FILE
  "GIT_CONFIG_NOSYSTEM=1" "GIT_CONFIG_GLOBAL=NUL" "GIT_CEILING_DIRECTORIES=${G4W_PROJECT_ROOT}")
execute_process(COMMAND ${g4w_git_env} "${g4w_git}" apply --check --no-index "${G4W_PATCH_FILE}"
  WORKING_DIRECTORY "${G4W_PATCH_ROOT}" RESULT_VARIABLE g4w_patch_check)
if(NOT g4w_patch_check EQUAL 0)
  message(FATAL_ERROR "Local patch does not apply cleanly")
endif()
execute_process(COMMAND ${g4w_git_env} "${g4w_git}" apply --no-index "${G4W_PATCH_FILE}"
  WORKING_DIRECTORY "${G4W_PATCH_ROOT}" RESULT_VARIABLE g4w_patch_result)
if(NOT g4w_patch_result EQUAL 0)
  message(FATAL_ERROR "Failed to apply local patch")
endif()
