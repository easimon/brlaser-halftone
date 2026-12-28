cmake_minimum_required(VERSION 3.10)
project(Owl-Maintain/brlaser CXX)
set(BRLASER_VERSION "6.9.9")

if (NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  message(STATUS "No build type selected, default to RelWithDebInfo")
  set(CMAKE_BUILD_TYPE "RelWithDebInfo" CACHE STRING "Build type (default RelWithDebInfo)" FORCE)
endif()

include(CMakePushCheckState)
include(CheckCXXCompilerFlag)
include(CheckIncludeFileCXX)


## Enable assertions for all builds
## (cmake by default sets NDEBUG for release builds)

foreach(var
    CMAKE_CXX_FLAGS_RELEASE
    CMAKE_CXX_FLAGS_RELWITHDEBINFO
    CMAKE_CXX_FLAGS_MINSIZEREL)
  string(REGEX REPLACE "(^| )[/-]D *NDEBUG($| )" " " "${var}" "${${var}}")
endforeach()


## Configure the compiler

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

macro(extra_cxx_compiler_flag FLAG)
  string(REGEX REPLACE "[^A-Za-z_0-9]" "_" SFLAG ${FLAG})
  check_cxx_compiler_flag(${FLAG} COMPILER_SUPPORT_${SFLAG})
  if(COMPILER_SUPPORT_${SFLAG})
    set(EXTRA_CXX_FLAGS "${EXTRA_CXX_FLAGS} ${FLAG}")
  endif()
endmacro(extra_cxx_compiler_flag)

# Compiler warnings
extra_cxx_compiler_flag("-Wall")
extra_cxx_compiler_flag("-Wno-missing-braces")
extra_cxx_compiler_flag("-Wdate-time")
# Some hardening flags
extra_cxx_compiler_flag("-fstack-protector-strong")
extra_cxx_compiler_flag("-Wformat")
extra_cxx_compiler_flag("-Wformat -Werror=format-security")
extra_cxx_compiler_flag("-D_FORTIFY_SOURCE=2")
# Enable the supported flags, but give priority to CXXFLAGS env var
set(CMAKE_CXX_FLAGS "${EXTRA_CXX_FLAGS} ${CMAKE_CXX_FLAGS}")


## Configure CUPS

find_program(CUPS_CONFIG NAMES cups-config)
if(NOT CUPS_CONFIG)
  message(FATAL_ERROR "cups-config command not found. Are the CUPS development packages installed?")
endif()

if(NOT CUPS_DATA_DIR)
  execute_process(
    COMMAND "${CUPS_CONFIG}" --datadir
    OUTPUT_VARIABLE CUPS_DATA_DIR
    OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()
if(NOT CUPS_SERVER_BIN)
  execute_process(
    COMMAND "${CUPS_CONFIG}" --serverbin
    OUTPUT_VARIABLE CUPS_SERVER_BIN
    OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()
if(APPLE)
  set(_BRLASER_DEFAULT_LUT_DIR "/Library/Printers/Gutenprint/share/brlaser/lut")
else()
  set(_BRLASER_DEFAULT_LUT_DIR "${CUPS_DATA_DIR}/brlaser/lut")
endif()
set(BRLASER_LUT_DIR "${_BRLASER_DEFAULT_LUT_DIR}" CACHE PATH "Directory containing Brother halftone LUT files")
if(NOT CUPS_CFLAGS)
  execute_process(
    COMMAND "${CUPS_CONFIG}" --cflags
    OUTPUT_VARIABLE CUPS_CFLAGS
    OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()
if(NOT CUPS_LDFLAGS)
  execute_process(
    COMMAND "${CUPS_CONFIG}" --ldflags
    OUTPUT_VARIABLE CUPS_LDFLAGS
    OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()
if(NOT CUPS_LIBS)
  execute_process(
    COMMAND "${CUPS_CONFIG}" --image --libs
    OUTPUT_VARIABLE CUPS_LIBS
    OUTPUT_STRIP_TRAILING_WHITESPACE)
endif()

cmake_push_check_state()
set(CMAKE_REQUIRED_FLAGS "${CMAKE_REQUIRED_FLAGS} ${CUPS_CFLAGS}")
check_include_file_cxx(cups/raster.h HAVE_CUPS_RASTER_H)
cmake_pop_check_state()
if(NOT HAVE_CUPS_RASTER_H)
  message(SEND_ERROR "<cups/raster.h> header not found. Are the CUPS development packages installed?")
endif()


## Build instructions

configure_file(
  "${PROJECT_SOURCE_DIR}/brlaser.drv.in"
  "${PROJECT_BINARY_DIR}/brlaser.drv")

# The models live in include files, one per filter (family), which brlaser.drv includes (see
# brlaser-models/).
set(BRLASER_MODEL_FILTERS 2130 1110-1210 2290 2300 5000 5450 2140 2030 1030 5240 5340)
foreach(filter ${BRLASER_MODEL_FILTERS})
  configure_file(
    "${PROJECT_SOURCE_DIR}/brlaser-models/${filter}.drv.in"
    "${PROJECT_BINARY_DIR}/brlaser-models/${filter}.drv")
endforeach()

configure_file(
  "${PROJECT_SOURCE_DIR}/config.h.in"
  "${PROJECT_BINARY_DIR}/config.h")

include_directories("${PROJECT_BINARY_DIR}")

add_executable(rastertobrlaser src/main.cc src/job.cc src/line.cc src/debug.cc src/dither.cc src/smooth.cc src/lut.cc)
target_compile_options(rastertobrlaser PRIVATE ${CUPS_CFLAGS})
target_link_libraries(rastertobrlaser ${CUPS_LIBS})
target_link_libraries(rastertobrlaser ${CUPS_LDFLAGS})

add_executable(brdecode EXCLUDE_FROM_ALL src/brdecode.cc)
add_executable(brlaser-screen-generate src/generate_lut.cc src/lut.cc)
add_executable(test_lest test/test_lest.cc)
add_executable(test_line test/test_line.cc src/line.cc)
add_executable(test_block test/test_block.cc)
add_executable(test_job test/test_job.cc src/job.cc src/line.cc)
add_executable(test_dither test/test_dither.cc src/dither.cc src/lut.cc)
add_executable(test_smooth test/test_smooth.cc src/smooth.cc)

enable_testing()
add_test(test_lest test_lest)
add_test(test_line test_line)
add_test(test_block test_block)
add_test(test_job test_job)
add_test(test_dither test_dither)
add_test(test_smooth test_smooth)

add_test(NAME build_brdecode
  COMMAND "${CMAKE_COMMAND}" --build "${PROJECT_BINARY_DIR}" --target brdecode)
set_tests_properties(build_brdecode PROPERTIES FIXTURES_SETUP brdecode)
add_test(NAME test_brdecode
  COMMAND sh "${PROJECT_SOURCE_DIR}/test/test_brdecode.sh" "$<TARGET_FILE:brdecode>")
set_tests_properties(test_brdecode PROPERTIES FIXTURES_REQUIRED brdecode)

find_program(PYTHON3_EXECUTABLE NAMES python3)
if(PYTHON3_EXECUTABLE)
  add_test(NAME test_lut_to_png COMMAND "${PYTHON3_EXECUTABLE}"
    "${PROJECT_SOURCE_DIR}/test/test_lut_to_png.py")
endif()

if(APPLE AND EXISTS "/usr/libexec/cups/filter/cgpdftoraster")
  find_program(PPDC_EXECUTABLE ppdc)
  if(PPDC_EXECUTABLE)
    add_executable(rastertobrlaser_test src/main.cc src/job.cc src/line.cc src/debug.cc src/dither.cc src/smooth.cc src/lut.cc)
    target_compile_options(rastertobrlaser_test PRIVATE ${CUPS_CFLAGS})
    target_compile_definitions(rastertobrlaser_test PRIVATE "BRLASER_LUT_DIR=\"${PROJECT_BINARY_DIR}/test-luts\"")
    target_link_libraries(rastertobrlaser_test ${CUPS_LIBS} ${CUPS_LDFLAGS})
    add_executable(test_raster_fixture test/raster_fixture.cc)
    target_compile_options(test_raster_fixture PRIVATE ${CUPS_CFLAGS})
    target_link_libraries(test_raster_fixture ${CUPS_LIBS} ${CUPS_LDFLAGS})
    add_dependencies(rastertobrlaser_test brdecode test_raster_fixture brlaser-screen-generate)
    add_test(NAME test_dither_ppd COMMAND sh
      "${PROJECT_SOURCE_DIR}/test/test_dither_ppd.sh"
      "${PROJECT_BINARY_DIR}/brlaser.drv" "${PPDC_EXECUTABLE}"
      "$<TARGET_FILE:rastertobrlaser_test>" "${PROJECT_BINARY_DIR}/test-luts"
      "$<TARGET_FILE:test_raster_fixture>" "$<TARGET_FILE:brdecode>"
      "$<TARGET_FILE:brlaser-screen-generate>")
  endif()
endif()

# Autotools-style "make check" command
add_custom_target(check COMMAND ${CMAKE_CTEST_COMMAND})
add_dependencies(check test_lest test_line test_block test_job test_dither test_smooth rastertobrlaser)
if(TARGET rastertobrlaser_test)
  add_dependencies(check rastertobrlaser_test)
endif()


# Installation

install(
  TARGETS rastertobrlaser
  DESTINATION "${CUPS_SERVER_BIN}/filter")
install(
  FILES "${PROJECT_BINARY_DIR}/brlaser.drv"
  DESTINATION "${CUPS_DATA_DIR}/drv")
foreach(filter ${BRLASER_MODEL_FILTERS})
  install(
    FILES "${PROJECT_BINARY_DIR}/brlaser-models/${filter}.drv"
    DESTINATION "${CUPS_DATA_DIR}/drv/brlaser-models")
endforeach()
