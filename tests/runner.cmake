execute_process(COMMAND "${TEST}" fixture COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${RUNNER}" vmf_l1_3x3 cpu input.png result.png COMMAND_ERROR_IS_FATAL ANY)
execute_process(COMMAND "${TEST}" compare COMMAND_ERROR_IS_FATAL ANY)
