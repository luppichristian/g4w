execute_process(COMMAND "${PROBE}" "${MODEL}.missing" RESULT_VARIABLE missing OUTPUT_VARIABLE out ERROR_VARIABLE err)
if(NOT missing EQUAL 2)
  message(FATAL_ERROR "Missing-model control returned ${missing}\n${out}\n${err}")
endif()
execute_process(COMMAND "${PROBE}" "${MODEL}" RESULT_VARIABLE result OUTPUT_VARIABLE out ERROR_VARIABLE err)
file(WRITE "${OUTPUT}" "${out}")
file(WRITE "${OUTPUT}.stderr" "${err}")
if(NOT result EQUAL 0 OR NOT out MATCHES "OPEN status=0 milliseconds=[0-9]+" OR
   NOT out MATCHES "WARMUP index=0 status=0" OR NOT out MATCHES "SAMPLE index=5 status=0[^\n]*correct=1" OR
   NOT out MATCHES "SUMMARY samples=5 failures=0")
  message(FATAL_ERROR "Stock baseline probe failed: ${result}\n${out}\nSee ${OUTPUT}.stderr")
endif()
