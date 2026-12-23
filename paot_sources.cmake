# The sources, in one place: include() this from CMake; mrbgem.rake and the
# tools read it too (tools/sources.rb), so keep one path a line in each list
# of files, and the names of a list on its one line.
#
#   set(PAOT_CPU rv32)       # one of PAOT_CPUS
#   set(PAOT_PORT esp32)     # one of PAOT_PORTS; may be left out
#   include(.../paot_sources.cmake)
#
# gives PAOT_INCLUDE_DIRS and
#
#   PAOT_BIND_SRCS    putting methods into a running mruby
#   PAOT_MAKE_SRCS    the compiler with the backend of the CPU: best built with
#                     -Os. It needs Prism
#   PAOT_CONST_SRCS   constants of a running mruby for it
#   PAOT_BLOB_SRCS    instead of these, files of machine code made on a PC
#   PAOT_PORT_SRCS    memory that runs code, on this platform
# and, for a program with the mrbgem, PAOT_PRISM_INCLUDE_DIRS.

# A directory of backends/ and one of ports/ for each name
set(PAOT_CPUS rv32 xtensa)
set(PAOT_PORTS esp32)

# Putting methods in place of the marked ones of a running mruby
set(PAOT_BIND_SRCS
    src/paot_bind.c
    src/paot_load.c
    src/paot_verify.c
)
# Looks up constants in a running mruby, for the compiler
set(PAOT_CONST_SRCS
    src/paot_const.c
)
# Files of machine code made on a PC (tools/paotblob)
set(PAOT_BLOB_SRCS
    src/paot_blob.c
)
# The compiler: Ruby to its IR. It knows no CPU
set(PAOT_COMPILER_SRCS
    compiler/paot_expr.c
    compiler/paot_front.c
    compiler/paot_lower.c
    compiler/paot_make.c
    compiler/paot_opt.c
    compiler/paot_range.c
    compiler/paot_util.c
)
# The table of the backends that write machine code
set(PAOT_BACKEND_SRCS
    backends/paot_backend.c
)
# What the backends of 32-bit CPUs share
set(PAOT_MACHINE_SRCS
    backends/machine/paot_alloc.c
    backends/machine/paot_gen.c
    backends/machine/paot_image.c
    backends/machine/paot_share.c
)
# The ESP32-P4
set(PAOT_RV32_SRCS
    backends/rv32/paot_rv32.c
    backends/rv32/paot_rv32_float.c
    backends/rv32/paot_rv32_int.c
    backends/rv32/paot_rv32_reg.c
)
# The ESP32-S3
set(PAOT_XTENSA_SRCS
    backends/xtensa/paot_xtensa.c
    backends/xtensa/paot_xtensa_float.c
    backends/xtensa/paot_xtensa_int.c
    backends/xtensa/paot_xtensa_reg.c
)
# C for a C compiler, and the IR as text: on the PC
set(PAOT_C_SRCS
    backends/c/paot_emit.c
)
# Lends Prism the memory of paot_make; for the mrbgem (prism/)
set(PAOT_PRISM_SRCS
    prism/paot_prism.c
)
# Memory that runs code, under ESP-IDF; needs the component esp_mm
set(PAOT_ESP32_SRCS
    ports/esp32/paot_esp32.c
)

foreach(_paot BIND CONST BLOB COMPILER BACKEND MACHINE RV32 XTENSA C PRISM ESP32)
    list(TRANSFORM PAOT_${_paot}_SRCS PREPEND "${CMAKE_CURRENT_LIST_DIR}/")
endforeach()

if(NOT PAOT_CPU IN_LIST PAOT_CPUS)
    message(FATAL_ERROR "mruby-pico-aot: PAOT_CPU is \"${PAOT_CPU}\", not one of ${PAOT_CPUS}")
endif()
string(TOUPPER "${PAOT_CPU}" _paot)
set(PAOT_MAKE_SRCS ${PAOT_COMPILER_SRCS} ${PAOT_BACKEND_SRCS} ${PAOT_MACHINE_SRCS} ${PAOT_${_paot}_SRCS})
set(PAOT_INCLUDE_DIRS
    "${CMAKE_CURRENT_LIST_DIR}/include"
    "${CMAKE_CURRENT_LIST_DIR}/compiler"
    "${CMAKE_CURRENT_LIST_DIR}/backends"
    "${CMAKE_CURRENT_LIST_DIR}/backends/machine"
    "${CMAKE_CURRENT_LIST_DIR}/backends/${PAOT_CPU}"
)
# paot_prism.h, for a program with the mrbgem. Apart: beside it is a header that
# only Prism is to be compiled with
set(PAOT_PRISM_INCLUDE_DIRS "${CMAKE_CURRENT_LIST_DIR}/prism")
if(PAOT_PORT)
    if(NOT PAOT_PORT IN_LIST PAOT_PORTS)
        message(FATAL_ERROR "mruby-pico-aot: PAOT_PORT is \"${PAOT_PORT}\", not one of ${PAOT_PORTS}")
    endif()
    string(TOUPPER "${PAOT_PORT}" _paot)
    set(PAOT_PORT_SRCS ${PAOT_${_paot}_SRCS})
    list(APPEND PAOT_INCLUDE_DIRS "${CMAKE_CURRENT_LIST_DIR}/ports/${PAOT_PORT}")
endif()
