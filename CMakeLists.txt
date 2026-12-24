cmake_minimum_required(VERSION 3.16)

# The version is written in the header
set_property(
    DIRECTORY APPEND PROPERTY CMAKE_CONFIGURE_DEPENDS include/udu/udu.hpp)
file(READ include/udu/udu.hpp header)
set(version "")
foreach(part MAJOR MINOR PATCH)
    if(NOT header MATCHES "#define UDUPP_VERSION_${part} ([0-9]+)")
        message(FATAL_ERROR "There is no UDUPP_VERSION_${part} in udu.hpp")
    endif()
    list(APPEND version ${CMAKE_MATCH_1})
endforeach()
string(REPLACE ";" "." version "${version}")
string(REGEX MATCH "#define UDUPP_VERSION_SUFFIX \"([^\"]*)\"" _ "${header}")
set(version_text ${version}${CMAKE_MATCH_1})

project(
    udupp
    VERSION ${version}
    HOMEPAGE_URL https://github.com/r-quantities/udupp
    LANGUAGES CXX)

# Not when another project includes this one, with add_subdirectory()
set(main OFF)
if(CMAKE_SOURCE_DIR STREQUAL CMAKE_CURRENT_SOURCE_DIR)
    set(main ON)
endif()
if(main AND NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release)
endif()
option(UDUPP_TESTS "Build the tests" ${main})
option(UDUPP_WARNINGS "Enable strict warnings" OFF)
option(UDUPP_FUZZ "Build the libFuzzer target (Clang)" OFF)
option(UDUPP_UDUNITS2 "Build a replacement of the library of udunits2" OFF)
option(UDUPP_BENCH "Build the comparison of speed (needs udunits2)" OFF)
set(UDUPP_SANITIZE "" CACHE STRING "Sanitizers, for example address,undefined")
set(CMAKE_EXPORT_COMPILE_COMMANDS ${main})

if(MSVC)
    add_compile_options(/utf-8)
endif()
if(UDUPP_WARNINGS AND MSVC)
    add_compile_options(/W4)
elseif(UDUPP_WARNINGS)
    add_compile_options(-Wall -Wextra -Wpedantic -Wshadow -Wconversion)
endif()
if(UDUPP_SANITIZE)
    add_compile_options(
        -fsanitize=${UDUPP_SANITIZE} -fno-sanitize-recover=all -g)
    add_link_options(-fsanitize=${UDUPP_SANITIZE})
endif()

# Versions with the same beginning are compatible: 0.1 and, from 1.0 on, 1
if(PROJECT_VERSION_MAJOR EQUAL 0)
    set(compatible 0.${PROJECT_VERSION_MINOR})
    set(compatibility SameMinorVersion)
else()
    set(compatible ${PROJECT_VERSION_MAJOR})
    set(compatibility SameMajorVersion)
endif()

set(builtin ${CMAKE_CURRENT_BINARY_DIR}/builtin.cpp)
add_custom_command(
    OUTPUT ${builtin}
    COMMAND
        ${CMAKE_COMMAND} -DINPUT=${CMAKE_CURRENT_SOURCE_DIR}/data/units.yaml
        -DOUTPUT=${builtin} -P ${CMAKE_CURRENT_SOURCE_DIR}/cmake/embed.cmake
    DEPENDS data/units.yaml cmake/embed.cmake)

find_package(Threads REQUIRED)
set(sources
    src/exact.cpp
    src/calendar.cpp
    src/core.cpp
    src/parser.cpp
    src/registry.cpp
    src/database.cpp
    src/units.cpp
    src/convert.cpp
    src/mixed.cpp
    src/system.cpp
    ${builtin})
add_library(udupp ${sources})
# The name that find_package() gives it
add_library(udupp::udupp ALIAS udupp)
target_compile_features(udupp PUBLIC cxx_std_20)
set_target_properties(
    udupp PROPERTIES CXX_EXTENSIONS OFF POSITION_INDEPENDENT_CODE ON
                     VERSION ${PROJECT_VERSION} SOVERSION ${compatible})
target_include_directories(
    udupp PUBLIC $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
                 $<INSTALL_INTERFACE:include>
    PRIVATE src)
target_link_libraries(udupp PUBLIC Threads::Threads)
get_target_property(type udupp TYPE)
if(type STREQUAL SHARED_LIBRARY)
    # Only what udu.hpp declares is visible
    set(shared_flag -DUDUPP_SHARED)
    target_compile_definitions(
        udupp PUBLIC UDUPP_SHARED PRIVATE UDUPP_BUILD)
    set_target_properties(
        udupp PROPERTIES CXX_VISIBILITY_PRESET hidden
                         VISIBILITY_INLINES_HIDDEN ON)
endif()

add_executable(udu tools/udu.cpp)
target_link_libraries(udu PRIVATE udupp)

include(GNUInstallDirs)
set(udupp_data ${CMAKE_INSTALL_DATADIR}/udupp)
set(udupp_package ${CMAKE_INSTALL_LIBDIR}/cmake/udupp)
install(TARGETS udupp udu EXPORT udupp-targets)
install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(FILES data/units.yaml DESTINATION ${udupp_data})
install(EXPORT udupp-targets NAMESPACE udupp:: DESTINATION ${udupp_package})
include(CMakePackageConfigHelpers)
write_basic_package_version_file(
    udupp-config-version.cmake COMPATIBILITY ${compatibility})
install(FILES cmake/udupp-config.cmake
              ${CMAKE_CURRENT_BINARY_DIR}/udupp-config-version.cmake
        DESTINATION ${udupp_package})

# For pkg-config. The prefix is written later, by the installation, because
# cmake --install may change it
set(PREFIX @CMAKE_INSTALL_PREFIX@)
foreach(dir INCLUDEDIR LIBDIR DATADIR)
    set(${dir} ${CMAKE_INSTALL_${dir}})
    if(NOT IS_ABSOLUTE "${${dir}}")
        string(PREPEND ${dir} "\${prefix}/")
    endif()
endforeach()
set(pc ${CMAKE_CURRENT_BINARY_DIR}/udupp.pc)
configure_file(cmake/udupp.pc.in ${pc}.in @ONLY)
install(CODE "configure_file([[${pc}.in]] [[${pc}]] @ONLY)")
install(FILES ${pc} DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig)

install(FILES LICENSE COPYRIGHT DESTINATION ${CMAKE_INSTALL_DOCDIR})

# The library of udunits2, implemented by udu++. It has the same name as the
# original one, and replaces it where it is installed.
if(UDUPP_UDUNITS2 AND MSVC)
    message(FATAL_ERROR "The headers of UDUNITS-2 redefine snprintf() with "
                        "Visual Studio. On Windows, use MinGW-w64.")
endif()
if(UDUPP_UDUNITS2)
    enable_language(C)
    set(compat ${CMAKE_CURRENT_SOURCE_DIR}/compat)
    add_library(
        udunits2 SHARED
        compat/src/converter.cpp
        compat/src/errors.cpp
        compat/src/format.cpp
        compat/src/identifiers.cpp
        compat/src/system.cpp
        compat/src/text.cpp
        compat/src/times.cpp
        compat/src/units.cpp)
    target_include_directories(
        udunits2 PUBLIC $<BUILD_INTERFACE:${compat}/include>
                        $<INSTALL_INTERFACE:include>
        PRIVATE src)
    target_compile_definitions(
        udunits2
        PRIVATE
            UDUPP_DATABASE="${CMAKE_INSTALL_FULL_DATADIR}/udupp/units.yaml")
    if(type STREQUAL SHARED_LIBRARY)
        # It uses the inner parts, which the shared library hides
        add_library(udupp_inner STATIC EXCLUDE_FROM_ALL ${sources})
        target_compile_features(udupp_inner PUBLIC cxx_std_20)
        set_target_properties(
            udupp_inner PROPERTIES CXX_EXTENSIONS OFF
                                   POSITION_INDEPENDENT_CODE ON)
        target_include_directories(udupp_inner PUBLIC include PRIVATE src)
        target_link_libraries(udupp_inner PUBLIC Threads::Threads)
        # Both use the same generated file
        add_dependencies(udupp_inner udupp)
        target_link_libraries(udunits2 PRIVATE udupp_inner)
    else()
        target_link_libraries(udunits2 PRIVATE udupp)
    endif()
    set_target_properties(
        udunits2
        PROPERTIES CXX_EXTENSIONS OFF CXX_VISIBILITY_PRESET hidden
                   VISIBILITY_INLINES_HIDDEN ON
                   # Those of the original, which do not depend on ours
                   SOVERSION 0 VERSION 0.1.0)
    if(UNIX AND NOT APPLE)
        # Nothing of udu++ nor of the C++ library is visible
        target_link_options(
            udunits2 PRIVATE LINKER:--version-script,${compat}/udunits2.map)
        set_target_properties(
            udunits2 PROPERTIES LINK_DEPENDS ${compat}/udunits2.map)
    endif()
    install(TARGETS udunits2)
    install(DIRECTORY compat/include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
endif()

if(UDUPP_TESTS)
    enable_testing()
    # Each file of tests/unit is a test
    set(parts version grammar exact algebra writing naming offsets conversion
              logarithms dates sums mixed errors definitions installed repeated
              removed database round_trip threads)
    list(TRANSFORM parts REPLACE "(.+)" "tests/unit/\\1.cpp" OUTPUT_VARIABLE files)
    add_executable(udupp_tests tests/unit/main.cpp ${files})
    target_include_directories(udupp_tests PRIVATE src)
    target_compile_definitions(
        udupp_tests
        PRIVATE UDUPP_TESTS="${CMAKE_CURRENT_SOURCE_DIR}/tests/unit")
    target_link_libraries(udupp_tests PRIVATE udupp)
    if(type STREQUAL SHARED_LIBRARY)
        # The test of exact arithmetic is the only one of the inner parts
        target_sources(udupp_tests PRIVATE src/exact.cpp)
    endif()
    foreach(part ${parts})
        add_test(NAME ${part} COMMAND udupp_tests ${part})
    endforeach()
    find_program(UDUPP_SH sh)
    if(UDUPP_SH)
        add_test(NAME cli COMMAND ${UDUPP_SH}
                                  ${CMAKE_CURRENT_SOURCE_DIR}/tests/cli.sh
                                  $<TARGET_FILE:udu>)
    endif()

    # The same program with both libraries of udunits2, if the original is there
    if(UDUPP_UDUNITS2)
        find_library(math m)
        add_executable(udunits2_test tests/compat/udunits2.c)
        set_target_properties(udunits2_test PROPERTIES LINKER_LANGUAGE CXX)
        target_link_libraries(udunits2_test PRIVATE udunits2 $<$<BOOL:${math}>:m>)
        add_test(NAME udunits2 COMMAND udunits2_test udupp)
        find_path(UDUNITS2_INCLUDE udunits2.h PATH_SUFFIXES udunits2)
        find_library(UDUNITS2_LIBRARY udunits2)
        if(UDUNITS2_INCLUDE AND UDUNITS2_LIBRARY)
            add_executable(udunits2_original tests/compat/udunits2.c)
            target_include_directories(
                udunits2_original SYSTEM PRIVATE ${UDUNITS2_INCLUDE})
            target_link_libraries(
                udunits2_original PRIVATE ${UDUNITS2_LIBRARY}
                                          $<$<BOOL:${math}>:m>)
            add_test(NAME udunits2_original COMMAND udunits2_original)
        endif()

        # The tests of UDUNITS-2 itself, without changes. They need POSIX
        find_path(CUNIT_INCLUDE CUnit/Basic.h)
        find_library(CUNIT_LIBRARY cunit)
        if(CUNIT_INCLUDE AND CUNIT_LIBRARY AND NOT WIN32)
            file(WRITE ${CMAKE_CURRENT_BINARY_DIR}/compat/config.h "")
            add_executable(udunits2_suite tests/compat/testUnits.c)
            set_target_properties(udunits2_suite PROPERTIES LINKER_LANGUAGE CXX)
            target_compile_options(
                udunits2_suite PRIVATE -w)
            target_include_directories(
                udunits2_suite PRIVATE ${CMAKE_CURRENT_BINARY_DIR}/compat
                                       ${CUNIT_INCLUDE})
            target_link_libraries(
                udunits2_suite PRIVATE udunits2 ${CUNIT_LIBRARY}
                                       $<$<BOOL:${math}>:m>)
            add_test(NAME udunits2_suite COMMAND udunits2_suite)
            # It does not free all its units
            set_tests_properties(
                udunits2_suite PROPERTIES ENVIRONMENT ASAN_OPTIONS=detect_leaks=0)
        else()
            message(STATUS "The tests of UDUNITS-2 need CUnit and POSIX")
        endif()
    endif()

    # The examples of the documentation are a test too
    find_package(Python3 COMPONENTS Interpreter)
    if(Python3_FOUND)
        set(documents README.md docs/guide.md docs/database.md)
        add_custom_command(
            OUTPUT doc_examples.cpp
            COMMAND
                ${CMAKE_COMMAND} -E chdir ${CMAKE_CURRENT_SOURCE_DIR}
                ${Python3_EXECUTABLE} tests/doc_examples.py
                ${CMAKE_CURRENT_BINARY_DIR}/doc_examples.cpp ${documents}
            DEPENDS ${documents} tests/doc_examples.py)
        add_executable(doc_examples ${CMAKE_CURRENT_BINARY_DIR}/doc_examples.cpp)
        target_link_libraries(doc_examples PRIVATE udupp)
        add_test(NAME doc_examples COMMAND doc_examples)
    endif()
endif()

# cmake --build <directory> --target docs
if(main)
    find_package(Doxygen 1.18 QUIET)
endif()
if(DOXYGEN_FOUND AND main)
    configure_file(docs/Doxyfile.in Doxyfile @ONLY)
    add_custom_target(
        docs
        COMMAND ${DOXYGEN_EXECUTABLE} ${CMAKE_CURRENT_BINARY_DIR}/Doxyfile
        COMMENT "Documentation in ${CMAKE_CURRENT_BINARY_DIR}/docs/html"
        VERBATIM)
endif()

# cmake --build <directory> --target benchmark: updates docs/performance.md
if(UDUPP_BENCH)
    find_path(UDUNITS2_INCLUDE udunits2.h PATH_SUFFIXES udunits2 REQUIRED)
    find_library(UDUNITS2_LIBRARY udunits2 REQUIRED)
    set(UDUNITS2_VERSION "" CACHE STRING "Shown with the results")
    string(STRIP "udunits2 ${UDUNITS2_VERSION}" udunits2)
    add_executable(udupp_bench bench/bench.cpp)
    target_compile_definitions(
        udupp_bench PRIVATE BENCH_VERSION="${version_text}"
                            BENCH_UDUNITS2="${udunits2}")
    target_include_directories(udupp_bench SYSTEM PRIVATE ${UDUNITS2_INCLUDE})
    target_link_libraries(udupp_bench PRIVATE udupp ${UDUNITS2_LIBRARY})
    add_custom_target(
        benchmark
        COMMAND udupp_bench ${CMAKE_CURRENT_SOURCE_DIR}/docs/performance.md
        COMMENT "Measuring, which takes some seconds"
        VERBATIM USES_TERMINAL)
endif()

if(UDUPP_FUZZ)
    add_executable(fuzz_parse tests/fuzz_parse.cpp)
    target_link_libraries(fuzz_parse PRIVATE udupp)
    target_compile_options(fuzz_parse PRIVATE -fsanitize=fuzzer)
    target_link_options(fuzz_parse PRIVATE -fsanitize=fuzzer)
endif()
