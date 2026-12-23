set(PAOT_CPU rv32)
if(IDF_TARGET STREQUAL "esp32s3")
    set(PAOT_CPU xtensa)
endif()
set(PAOT_PORT esp32)
include(${CMAKE_CURRENT_LIST_DIR}/../../../paot_sources.cmake)

# The gem in libmruby.a has everything but the part that needs ESP-IDF's headers
idf_component_register(SRCS "main.c" ${PAOT_PORT_SRCS}
    INCLUDE_DIRS ${PAOT_INCLUDE_DIRS} ${PAOT_PRISM_INCLUDE_DIRS}
    REQUIRES picoruby esp_mm esp_timer
    EMBED_TXTFILES "program.rb")
