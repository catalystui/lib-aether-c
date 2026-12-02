cmake_minimum_required(VERSION 4.3.0)
project(aether C CXX)
if(PROJECT_IS_TOP_LEVEL)
    set_property(GLOBAL PROPERTY USE_FOLDERS ON)
endif()
include("${PROJECT_SOURCE_DIR}/cmake/CMakeInit.cmake" REQUIRED)
metadata("aether" 1 0 0 "beta.1" "Shared C ABI contracts for native system functionality relevant to human-computer interaction.")
configure("${TARGET_VENDOR}" "${TARGET_SYSTEM}" "${TARGET_ARCHITECTURE}")
define("cmake/CMakeConfig.h" "cmakecfg.h")

# Reuse a parent's Core targets; otherwise select one pinned source revision
# or an explicitly requested installed package for the entire build.
option(CATALYST_AETHER_USE_INSTALLED_CORE "Consume an installed catalyst-core package" OFF)
set(CATALYST_CORE_REVISION "v1.0.0-beta.5" CACHE STRING "Core source revision")
if(NOT TARGET Catalyst::catalyst)
    if(CATALYST_AETHER_USE_INSTALLED_CORE)
        find_package(catalyst-core 1.0.0 EXACT CONFIG REQUIRED GLOBAL)
    else()
        include(FetchContent)
        # An explicitly requested full Core installation needs every module.
        set(CORE_FETCH_OPTIONS EXCLUDE_FROM_ALL)
        if(CATALYST_CORE_INSTALL)
            set(CORE_FETCH_OPTIONS "")
        endif()
        FetchContent_Declare(
            catalyst-core
            GIT_REPOSITORY https://github.com/catalystui/lib-core-c.git
            GIT_TAG "${CATALYST_CORE_REVISION}"
            GIT_SUBMODULES cmake
            ${CORE_FETCH_OPTIONS}
        )
        FetchContent_MakeAvailable(catalyst-core)
    endif()
endif()
set(AETHER_CORE_TARGETS Catalyst::catalyst Catalyst::catmm_static Catalyst::catmm_shared Catalyst::catte_static Catalyst::catte_shared Catalyst::catst_static Catalyst::catst_shared)
if(TARGET_PLATFORM_WIN32)
    list(APPEND AETHER_CORE_TARGETS Catalyst::catcv_static Catalyst::catcv_shared)
endif()
foreach(CORE_TARGET IN LISTS AETHER_CORE_TARGETS)
    if(NOT TARGET ${CORE_TARGET})
        message(FATAL_ERROR "Aether requires the Core target ${CORE_TARGET}.")
    endif()
endforeach()

if(TARGET_PLATFORM_WIN32)
    set(ATHIDLIB_PLATFORM_SOURCES src/athidlib.win32.cpp)
elseif(TARGET_PLATFORM_LINUX)
    set(ATHIDLIB_PLATFORM_SOURCES
        src/athidlib.linux.cpp
        src/athidlib.linux.x11.cpp
        src/athidlib.linux.wayland.cpp
        src/athidlib.internal.linux.hpp
    )
elseif(TARGET_PLATFORM_DARWIN)
    enable_language(OBJCXX)
    set(ATHIDLIB_PLATFORM_SOURCES src/athidlib.darwin.mm)
else()
    set(ATHIDLIB_PLATFORM_SOURCES src/athidlib.unsupported.cpp)
endif()

add_library(athidlib_shared SHARED)
add_library(athidlib_static STATIC)
configure_target(
    NAME athid
    TARGETS athidlib_shared athidlib_static
    SOURCES
        src/athidlib.cpp
        src/athidlib.internal.hpp
        ${ATHIDLIB_PLATFORM_SOURCES}
)
foreach(TARGET_NAME athidlib_shared athidlib_static)
    target_include_directories(${TARGET_NAME} PUBLIC
        "${PROJECT_SOURCE_DIR}/include"
    )
    target_include_directories(${TARGET_NAME} PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(${TARGET_NAME} PUBLIC Catalyst::catalyst)
    if(TARGET_PLATFORM_WIN32)
        target_link_libraries(${TARGET_NAME} PRIVATE advapi32)
    endif()
endforeach()
target_compile_definitions(athidlib_shared PRIVATE ATHIDLIB_EXPORTS INTERFACE ATHIDLIB_USE_DLL)
target_link_libraries(athidlib_static PRIVATE Catalyst::catmm_static Catalyst::catte_static Catalyst::catst_static)
target_link_libraries(athidlib_shared PRIVATE Catalyst::catmm_shared Catalyst::catte_shared Catalyst::catst_shared)
if(TARGET_PLATFORM_WIN32)
    target_link_libraries(athidlib_static PRIVATE Catalyst::catcv_static)
    target_link_libraries(athidlib_shared PRIVATE Catalyst::catcv_shared)
endif()

add_library(Catalyst::athid_static ALIAS athidlib_static)
add_library(Catalyst::athid_shared ALIAS athidlib_shared)

option(CATALYST_AETHER_BUILD_TESTS "Build Aether's standalone verification programs" ${PROJECT_IS_TOP_LEVEL})
if(CATALYST_AETHER_BUILD_TESTS)
    define_test_executables(
        STATIC_DEPENDS
            athidlib_static
        SHARED_DEPENDS
            athidlib_shared
    )
endif()

# Install the Aether artifacts using the same runtime/development layout as Core.
# The publishing workflow also installs the pinned Core dependency.
option(CATALYST_AETHER_INSTALL "Install Aether libraries and headers" ${PROJECT_IS_TOP_LEVEL})
if(CATALYST_AETHER_INSTALL)
    install(TARGETS athidlib_static athidlib_shared
        RUNTIME DESTINATION .
        LIBRARY DESTINATION .
        ARCHIVE DESTINATION lib
    )
    if(TARGET_PLATFORM_LINUX OR TARGET_PLATFORM_DARWIN)
        foreach(TARGET_NAME athidlib_shared)
            get_target_property(ABI_NAME ${TARGET_NAME} CATALYST_ABI_NAME)
            get_target_property(LINKER_NAME ${TARGET_NAME} CATALYST_LINKER_NAME)
            install(FILES "$<TARGET_FILE_DIR:${TARGET_NAME}>/${ABI_NAME}" DESTINATION .)
            install(FILES "${CMAKE_ARCHIVE_OUTPUT_DIRECTORY}/${LINKER_NAME}" DESTINATION lib)
        endforeach()
    endif()
    install(DIRECTORY "${PROJECT_SOURCE_DIR}/include/" DESTINATION include
        FILES_MATCHING PATTERN "*.h" PATTERN "*.hpp")
    install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" "${PROJECT_SOURCE_DIR}/NOTICE"
        DESTINATION share/catalyst-aether)
endif()
