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
set(CATALYST_CORE_REVISION "3858cea10e0fdbe5329f9a927be7a1c1578d023a" CACHE STRING "Core source revision")
if(NOT TARGET Catalyst::catalyst)
    if(CATALYST_AETHER_USE_INSTALLED_CORE)
        find_package(catalyst-core 1.0.0 EXACT CONFIG REQUIRED GLOBAL)
    else()
        include(FetchContent)
        FetchContent_Declare(
            catalyst-core
            GIT_REPOSITORY https://github.com/catalystui/lib-core-c.git
            GIT_TAG "${CATALYST_CORE_REVISION}"
            GIT_SUBMODULES cmake
        )
        FetchContent_MakeAvailable(catalyst-core)
    endif()
endif()
foreach(CORE_TARGET Catalyst::catalyst Catalyst::catmm_static Catalyst::catmm_shared Catalyst::catte_static Catalyst::catte_shared Catalyst::catst_static Catalyst::catst_shared)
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

add_library(Catalyst::athid_static ALIAS athidlib_static)
add_library(Catalyst::athid_shared ALIAS athidlib_shared)

# An installed Core may be outside Aether's runtime directory. Permit CMake
# to resolve its shared library location during the build, retaining the
# existing relative install RPATH for distribution.
get_target_property(CORE_IMPORTED Catalyst::catmm_shared IMPORTED)
if(CORE_IMPORTED AND (TARGET_PLATFORM_LINUX OR TARGET_PLATFORM_DARWIN))
    set_target_properties(athidlib_shared PROPERTIES
        BUILD_WITH_INSTALL_RPATH FALSE
        BUILD_RPATH_USE_ORIGIN TRUE
    )
endif()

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
