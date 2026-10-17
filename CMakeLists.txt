cmake_minimum_required(VERSION 4.3)
project(next_random_file VERSION 0.1.0 LANGUAGES CXX
	DESCRIPTION "Randomly select a file from the specified folder without repetition.")

set(CMAKE_CXX_STANDARD 20)


option(NEXT_RANDOM_FILE_BUILD_CLI "Whether to build CLI tools." ${PROJECT_IS_TOP_LEVEL})


include(${PROJECT_SOURCE_DIR}/cmake/CPM.cmake)


# lib.
CPMAddPackage("gh:hanickadot/compile-time-regular-expressions#v3.11.0")

set(MAIN_PACKAGE_NAME ${PROJECT_NAME})
set(MAIN_LIB_TARGET_NAME ${PROJECT_NAME})

add_library(${MAIN_LIB_TARGET_NAME} STATIC src/${MAIN_LIB_TARGET_NAME}.cpp)
add_library(${MAIN_PACKAGE_NAME}::${MAIN_LIB_TARGET_NAME} ALIAS ${MAIN_LIB_TARGET_NAME})

target_sources(
	${MAIN_LIB_TARGET_NAME} PUBLIC
	FILE_SET ${MAIN_LIB_TARGET_NAME}_public_headers
	TYPE HEADERS
	BASE_DIRS include
	FILES include/${MAIN_PACKAGE_NAME}/${MAIN_LIB_TARGET_NAME}.hpp
)

target_link_libraries(${MAIN_LIB_TARGET_NAME} PRIVATE ctre::ctre)


# cli.
set(CLI_NAMES ${PROJECT_NAME})

if(NEXT_RANDOM_FILE_BUILD_CLI)
	CPMAddPackage("gh:CLIUtils/CLI11@2.7.2")

	foreach(CLI_NAME ${CLI_NAMES})
		set(CLI_TARGET_NAME cli_${CLI_NAME})

		add_executable(${CLI_TARGET_NAME} cli/${CLI_NAME}.cpp)
		set_target_properties(${CLI_TARGET_NAME} PROPERTIES OUTPUT_NAME ${CLI_NAME})

		target_link_libraries(${CLI_TARGET_NAME} PRIVATE ${MAIN_LIB_TARGET_NAME})
		target_link_libraries(${CLI_TARGET_NAME} PRIVATE CLI11::CLI11)

		target_compile_definitions(${CLI_TARGET_NAME} PRIVATE
			CLI_NAME="${CLI_NAME}"
			CLI_VERSION="${PROJECT_VERSION}"
			CLI_DESCRIPTION="${PROJECT_DESCRIPTION}")
	endforeach()
endif()
