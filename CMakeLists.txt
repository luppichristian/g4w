cmake_minimum_required(VERSION 3.25)
project(g4w LANGUAGES C)

if(NOT WIN32 OR NOT CMAKE_SIZEOF_VOID_P EQUAL 8)
  message(FATAL_ERROR "g4w requires native Windows x64")
endif()
include(CheckCSourceCompiles)
check_c_source_compiles("#if !defined(_M_X64) && !defined(__x86_64__)
#error g4w requires x64
#endif
int main(void) { return 0; }" G4W_TARGET_IS_X64)
if(NOT G4W_TARGET_IS_X64)
  message(FATAL_ERROR "g4w requires an x64 compiler target")
endif()

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

function(g4w_owned_target target)
  target_include_directories(${target} PUBLIC "${PROJECT_SOURCE_DIR}/include")
  if(MSVC)
    target_compile_options(${target} PRIVATE /W4 /WX)
  else()
    target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
  endif()
endfunction()

add_library(g4w_core STATIC src/core/bootstrap.c)
g4w_owned_target(g4w_core)
add_library(g4w_harness STATIC src/harness/bootstrap.c)
g4w_owned_target(g4w_harness)
target_link_libraries(g4w_harness PUBLIC g4w_core)
add_library(g4w_inference STATIC src/inference/bootstrap.c)
g4w_owned_target(g4w_inference)
target_link_libraries(g4w_inference PUBLIC g4w_core)
add_executable(g4w src/cli/main.c)
g4w_owned_target(g4w)
target_link_libraries(g4w PRIVATE g4w_harness g4w_inference)

enable_testing()
add_test(NAME bootstrap_smoke COMMAND "${CMAKE_COMMAND}"
  "-DG4W_EXECUTABLE=$<TARGET_FILE:g4w>" -P "${PROJECT_SOURCE_DIR}/tests/smoke.cmake")
set_tests_properties(bootstrap_smoke PROPERTIES LABELS "T01;core")
