## Merges the .profraw files written by every test process (one per test with gtest_discover_tests)
file(GLOB _raw "${COV_DIR}/*.profraw")
if(NOT _raw)
	message(FATAL_ERROR "No .profraw in ${COV_DIR}: was the build configured with NEATER_COVERAGE=ON?")
endif()
execute_process(COMMAND "${LLVM_PROFDATA}" merge -sparse -o "${COV_DIR}/neater.profdata" ${_raw}
		COMMAND_ERROR_IS_FATAL ANY)
