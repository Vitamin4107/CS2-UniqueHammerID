cmake_minimum_required(VERSION 3.10.0)
project("CS2 Force Hammer ID" VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if (MSVC)
    if (CMAKE_BUILD_TYPE MATCHES Debug)
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDllDebug")
    else()
        set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")
    endif()
endif()

if (NOT DEFINED OUTPUT_NAME)
	set(OUTPUT_NAME "cs2_force_hammer_id")
endif()

set(SDK_PATH            "${CMAKE_SOURCE_DIR}/../hl2sdk-cs2")
set(METAMOD_CORE_PATH   "${CMAKE_SOURCE_DIR}/../metamod-source/core")
set(METADATA_DIR        "${CMAKE_SOURCE_DIR}/metadata")
set(UTILS_PATH          "${CMAKE_SOURCE_DIR}/utils")

set(SOURCES             "${UTILS_PATH}/memory_utils.cpp"
	                    "${CMAKE_SOURCE_DIR}/${OUTPUT_NAME}.cpp"
	                    "${SDK_PATH}/tier1/generichash.cpp")

set(VERSION_IN   "${METADATA_DIR}/version.in")
set(VERSION_OUT  "${METADATA_DIR}/version.h")
set(RESOURCE_RC  "${METADATA_DIR}/version.rc")

# Ensure metadata directory exists before configuring file
file(MAKE_DIRECTORY "${METADATA_DIR}")

configure_file( "${VERSION_IN}"
                "${VERSION_OUT}"
                @ONLY)

if (NOT EXISTS "${RESOURCE_RC}")
    message(WARNING "Resource file not found ${RESOURCE_RC}")
    set(RESOURCE_RC "")
endif()

add_library(${OUTPUT_NAME} SHARED ${SOURCES} ${RESOURCE_RC})

set_target_properties(${OUTPUT_NAME} PROPERTIES OUTPUT_NAME "${OUTPUT_NAME}_mm")

target_compile_definitions(${OUTPUT_NAME} PRIVATE   COMPILER_MSVC
                                                    META_IS_SOURCE2
                                                    ENetworkDisconnectionReason=int)

target_include_directories(${OUTPUT_NAME} PRIVATE	"${CMAKE_SOURCE_DIR}"
                                                    "${METAMOD_CORE_PATH}"
                                                    "${METADATA_DIR}"
                                                    "${UTILS_PATH}"
                                                    "${METAMOD_CORE_PATH}/sourcehook"
                                                    "${SDK_PATH}/public"
                                                    "${SDK_PATH}/public/tier0"
                                                    "${SDK_PATH}/public/tier1"
                                                    "${SDK_PATH}/public/mathlib"
                                                    "${SOURCE2SDK_PATH}")

                                                    
target_link_options(${OUTPUT_NAME} PRIVATE  $<$<CONFIG:Debug>:/IGNORE:4099>
                                            "/NODEFAULTLIB:LIBCMTD")

target_link_libraries(${OUTPUT_NAME} PRIVATE    "${SDK_PATH}/lib/public/win64/interfaces.lib"
                                                "${SDK_PATH}/lib/public/win64/tier0.lib")