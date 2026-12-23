# libmruby.a, made by PicoRuby's own rake with ../../build_config.rb.
#
# Once while CMake configures, because main.c has to be compiled with the
# options that libmruby was (they change the size of mruby's structs), and
# rake writes them beside it; then again in every build, for what has changed.
set(PICORUBY_DIR "$ENV{PICORUBY_DIR}")
if(NOT PICORUBY_DIR)
    set(PICORUBY_DIR "${CMAKE_CURRENT_LIST_DIR}/../../picoruby")
endif()
get_filename_component(PICORUBY_DIR "${PICORUBY_DIR}" ABSOLUTE)

if(CMAKE_BUILD_EARLY_EXPANSION)
    idf_component_register()
    return()
endif()

if(NOT EXISTS "${PICORUBY_DIR}/Rakefile")
    message(FATAL_ERROR "no PicoRuby at ${PICORUBY_DIR}: README.md says how to get it, or set PICORUBY_DIR")
endif()
set(MRUBY_BUILD_DIR "${CMAKE_BINARY_DIR}/mruby")
set(LIB_DIR "${MRUBY_BUILD_DIR}/${IDF_TARGET}/lib")
# CMake leaves the board's compiler in CC, and rake would build mrbc, a program
# for the PC, with it
set(RAKE ${CMAKE_COMMAND} -E env --unset=CC --unset=CXX --unset=LD --unset=AR
    "MRUBY_CONFIG=${CMAKE_CURRENT_LIST_DIR}/../../build_config.rb"
    "MRUBY_BUILD_DIR=${MRUBY_BUILD_DIR}" "IDF_TARGET=${IDF_TARGET}"
    rake "${LIB_DIR}/libmruby.a" "${LIB_DIR}/libmruby.flags.mak")

message(STATUS "Building libmruby.a in ${MRUBY_BUILD_DIR}")
execute_process(COMMAND ${RAKE} WORKING_DIRECTORY "${PICORUBY_DIR}" RESULT_VARIABLE failed)
if(failed)
    message(FATAL_ERROR "rake failed in ${PICORUBY_DIR}")
endif()

file(STRINGS "${LIB_DIR}/libmruby.flags.mak" cflags REGEX "^MRUBY_CFLAGS = ")
string(REGEX MATCHALL " -D[A-Za-z0-9_]+(=[A-Za-z0-9_]+)?" defines "${cflags}")
string(REPLACE " -D" "" defines "${defines}")
list(REMOVE_DUPLICATES defines)

idf_component_register(INCLUDE_DIRS
    "${MRUBY_BUILD_DIR}/${IDF_TARGET}/include"
    "${PICORUBY_DIR}/mrbgems/picoruby-mruby/lib/mruby/include"
    "${PICORUBY_DIR}/mrbgems/mruby-compiler/include")
target_compile_definitions(${COMPONENT_LIB} INTERFACE ${defines})

add_custom_target(libmruby_rake COMMAND ${RAKE} WORKING_DIRECTORY "${PICORUBY_DIR}"
    BYPRODUCTS "${LIB_DIR}/libmruby.a" USES_TERMINAL)
# It needs the C library and, for exceptions, the longjmp of esp_rom
add_prebuilt_library(libmruby "${LIB_DIR}/libmruby.a" REQUIRES esp_rom newlib)
add_dependencies(libmruby libmruby_rake)
target_link_libraries(${COMPONENT_LIB} INTERFACE libmruby)
