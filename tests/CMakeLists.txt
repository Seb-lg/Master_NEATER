include(FetchContent)
FetchContent_Declare(googletest
	GIT_REPOSITORY https://github.com/google/googletest.git
	GIT_TAG v1.17.0
	GIT_SHALLOW ON
	SYSTEM)
set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)
set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(googletest)

add_executable(neater_tests
	NodeTest.cpp
	NeuralNetworkTest.cpp
	CrossoverTest.cpp
	CompatibilityTest.cpp
	SnakeWrapperTest.cpp
)
## whole archive: every core file is linked, so the coverage report also shows the untested ones
target_link_libraries(neater_tests PRIVATE "$<LINK_LIBRARY:WHOLE_ARCHIVE,neater_core>" GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(neater_tests DISCOVERY_MODE PRE_TEST
	PROPERTIES ENVIRONMENT "LLVM_PROFILE_FILE=${PROJECT_BINARY_DIR}/coverage/neater-%p.profraw")

## `cmake --build --preset coverage --target coverage`: runs the tests, then writes
## coverage/html/index.html and prints a per-file summary
if(NEATER_COVERAGE)
	get_filename_component(_llvm_bin "${CMAKE_CXX_COMPILER}" DIRECTORY)
	find_program(LLVM_PROFDATA NAMES llvm-profdata HINTS "${_llvm_bin}" REQUIRED)
	find_program(LLVM_COV NAMES llvm-cov HINTS "${_llvm_bin}" REQUIRED)

	set(_cov_dir "${PROJECT_BINARY_DIR}/coverage")
	set(_cov_ignore "(_deps|tests)/")
	add_custom_target(coverage
		COMMAND ${CMAKE_COMMAND} -E rm -rf "${_cov_dir}"
		COMMAND ${CMAKE_COMMAND} -E make_directory "${_cov_dir}"
		COMMAND ${CMAKE_CTEST_COMMAND} --test-dir "${PROJECT_BINARY_DIR}" --output-on-failure
		COMMAND ${CMAKE_COMMAND} -DLLVM_PROFDATA=${LLVM_PROFDATA} -DCOV_DIR=${_cov_dir}
			-P "${CMAKE_CURRENT_SOURCE_DIR}/MergeProfiles.cmake"
		COMMAND ${LLVM_COV} show $<TARGET_FILE:neater_tests> -instr-profile=${_cov_dir}/neater.profdata
			-format=html -output-dir=${_cov_dir}/html -show-line-counts-or-regions -show-branches=count
			-ignore-filename-regex=${_cov_ignore}
		COMMAND ${LLVM_COV} report $<TARGET_FILE:neater_tests> -instr-profile=${_cov_dir}/neater.profdata
			-ignore-filename-regex=${_cov_ignore}
		COMMAND ${CMAKE_COMMAND} -E echo "HTML report: ${_cov_dir}/html/index.html"
		DEPENDS neater_tests
		WORKING_DIRECTORY "${PROJECT_BINARY_DIR}"
		VERBATIM)
endif()
