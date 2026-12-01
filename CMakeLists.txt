cmake_minimum_required(VERSION 3.24)
project(Master_NEATER LANGUAGES CXX)

option(NEATER_GRAPHICS "Build the SFML 3 window (Graphical). OFF: drawing calls are no-ops" OFF)
option(NEATER_TESTS "Build the GoogleTest unit tests" ON)
option(NEATER_COVERAGE "Instrument the code for LLVM source-based coverage (clang only)" OFF)
option(NEATER_SANITIZE "Build with AddressSanitizer and UndefinedBehaviorSanitizer" OFF)
option(NEATER_WERROR "Turn warnings into errors" OFF)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
	set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

if(CMAKE_CXX_COMPILER_ID STREQUAL "Clang" AND CMAKE_CXX_COMPILER_VERSION VERSION_LESS 20)
	message(WARNING "clang ${CMAKE_CXX_COMPILER_VERSION} found, the project targets clang 20+")
endif()

find_package(Threads REQUIRED)

## Warnings and instrumentation shared by every target of the project (not by GoogleTest / SFML)
add_library(neater_options INTERFACE)
target_compile_options(neater_options INTERFACE -Wall -Wextra -Wpedantic -Wshadow -Wnon-virtual-dtor)
if(NEATER_WERROR)
	target_compile_options(neater_options INTERFACE -Werror)
endif()
if(NEATER_SANITIZE)
	target_compile_options(neater_options INTERFACE -fsanitize=address,undefined -fno-omit-frame-pointer -fno-sanitize-recover=undefined)
	target_link_options(neater_options INTERFACE -fsanitize=address,undefined)
endif()
if(NEATER_COVERAGE)
	if(NOT CMAKE_CXX_COMPILER_ID MATCHES "Clang")
		message(FATAL_ERROR "NEATER_COVERAGE needs clang (LLVM source-based coverage)")
	endif()
	target_compile_options(neater_options INTERFACE -fprofile-instr-generate -fcoverage-mapping)
	target_link_options(neater_options INTERFACE -fprofile-instr-generate)
endif()

## Core: NEAT, NEATER and the Snake environment, everything the tests need
add_library(neater_core STATIC
	src/NEATER/NEAT/Node.cpp
	src/NEATER/NEAT/Connection.cpp
	src/NEATER/NEAT/NeuralNetwork.cpp
	src/NEATER/NEAT/Specie.cpp
	src/NEATER/NEAT/Genus.cpp
	src/NEATER/Zone.cpp
	src/NEATER/NEATERNeuralNetwork.cpp
	src/NEATER/NEATERSpecie.cpp
	src/NEATER/NEATERGenus.cpp
	src/SnakeWrapper.cpp
)
target_include_directories(neater_core PUBLIC
	${PROJECT_SOURCE_DIR}
	${PROJECT_SOURCE_DIR}/src
	${PROJECT_SOURCE_DIR}/src/NEATER
)
target_link_libraries(neater_core PUBLIC neater_options Threads::Threads)

## Graphics: SFML 3 window, or no-op stubs
if(NEATER_GRAPHICS)
	find_package(SFML 3 COMPONENTS Graphics Window System QUIET)
	if(NOT SFML_FOUND)
		message(STATUS "SFML 3 not found, fetching it (brew install sfml / apt install libsfml-dev avoids this)")
		include(FetchContent)
		FetchContent_Declare(SFML
			GIT_REPOSITORY https://github.com/SFML/SFML.git
			GIT_TAG 3.0.2
			GIT_SHALLOW ON
			EXCLUDE_FROM_ALL
			SYSTEM)
		set(SFML_BUILD_AUDIO OFF CACHE BOOL "" FORCE)
		set(SFML_BUILD_NETWORK OFF CACHE BOOL "" FORCE)
		if(APPLE)
			## SFML 3.0.2's Objective-C++ trips over an error clang 20+ turned on by default
			string(APPEND CMAKE_OBJCXX_FLAGS " -Wno-error=incompatible-pointer-types")
		endif()
		FetchContent_MakeAvailable(SFML)
	endif()
	target_sources(neater_core PRIVATE src/Graphical/Graphical.cpp)
	target_link_libraries(neater_core PUBLIC SFML::Graphics SFML::Window SFML::System)
else()
	target_sources(neater_core PRIVATE src/Graphical/GraphicalNone.cpp)
endif()

## Executable
add_executable(Master_NEATER Main.cpp)
target_link_libraries(Master_NEATER PRIVATE neater_core)

## Tests and coverage
if(NEATER_TESTS)
	enable_testing()
	add_subdirectory(tests)
endif()
