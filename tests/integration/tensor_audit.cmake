execute_process(COMMAND "${AUDIT}" "${MODEL}.missing" override RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(NOT result EQUAL 2)
  message(FATAL_ERROR "Audit accepted an unavailable model: ${result}\n${output}\n${errors}")
endif()
execute_process(COMMAND "${AUDIT}" "${MODEL}" default RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(NOT result EQUAL 1 OR NOT output MATCHES "token_embd.weight\tCPU_Mapped" OR NOT output MATCHES "host=1")
  message(FATAL_ERROR "Default placement control did not reject the host embedding: ${result}\n${output}\n${errors}")
endif()
execute_process(COMMAND "${AUDIT}" "${MODEL}" override RESULT_VARIABLE result OUTPUT_VARIABLE output ERROR_VARIABLE errors)
if(NOT result EQUAL 0 OR NOT output MATCHES "token_embd.weight\tCUDA0" OR
   NOT output MATCHES "output.weight\tCUDA0" OR NOT output MATCHES "host=0" OR
   NOT output MATCHES "CAPACITY layout=partitioned total=1536 per_seq=512 sequences=3" OR
   NOT output MATCHES "CAPACITY layout=unified total=1024 per_seq=1024 sequences=3" OR
   NOT output MATCHES "KV layout=partitioned before=1,2,3 after=1,0,3" OR
   NOT output MATCHES "KV layout=unified before=1,2,3 after=1,0,3" OR
   NOT output MATCHES "LIMIT layout=partitioned filled=512 rejected=1 resumed=0" OR
   NOT output MATCHES "LIMIT layout=unified filled=1021 rejected=1 resumed=0" OR
   NOT output MATCHES "REPLAY layout=partitioned tokens=129" OR
   NOT output MATCHES "REPLAY layout=unified tokens=129" OR
   NOT output MATCHES "GENERATED_REPLAY layout=partitioned accepted=16 matched=8" OR
   NOT output MATCHES "GENERATED_REPLAY layout=unified accepted=16 matched=8" OR
   NOT output MATCHES "WDDM phase=partitioned_full budget=[0-9]+ usage=[0-9]+" OR
   NOT output MATCHES "WDDM phase=unified_full budget=[0-9]+ usage=[0-9]+" OR
   NOT output MATCHES "WDDM phase=partitioned_replay budget=[0-9]+ usage=[0-9]+" OR
   NOT output MATCHES "WDDM phase=unified_replay budget=[0-9]+ usage=[0-9]+")
  message(FATAL_ERROR "Override placement audit failed: ${result}\n${output}\n${errors}")
endif()
