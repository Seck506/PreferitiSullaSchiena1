cmake_minimum_required(VERSION 3.24)
project(PreferitiSullaSchiena VERSION 1.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreadedDLL")

# Scarica la libreria già compilata invece di ricompilarla (se non è compatibile, la compila).
option(COMMONLIB_PREBUILT "" ON)
option(COMMONLIB_PREBUILT_MULTICONFIG "" ON)
set(BUILD_TESTS OFF CACHE BOOL "" FORCE)

include(FetchContent)
FetchContent_Declare(
	CommonLibSSE_NG
	GIT_REPOSITORY https://github.com/alandtse/CommonLibSSE-NG.git
	GIT_TAG v22.2.0
	GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(CommonLibSSE_NG)

if(NOT COMMAND add_commonlibsse_plugin)
	include("${commonlibsse_ng_SOURCE_DIR}/cmake/CommonLibSSE.cmake")
endif()

add_commonlibsse_plugin(${PROJECT_NAME}
	NAME "PreferitiSullaSchiena"
	AUTHOR "PreferitiSullaSchiena"
	VERSION ${PROJECT_VERSION}
	USE_ADDRESS_LIBRARY
	SOURCES src/main.cpp
)
target_compile_features(${PROJECT_NAME} PRIVATE cxx_std_23)
target_compile_definitions(${PROJECT_NAME} PRIVATE WIN32_LEAN_AND_MEAN NOMINMAX UNICODE _UNICODE)
target_precompile_headers(${PROJECT_NAME} PRIVATE src/PCH.h)
if(MSVC)
	target_compile_options(${PROJECT_NAME} PRIVATE /utf-8 /Zc:preprocessor /EHsc /bigobj)
endif()
