cmake_minimum_required(VERSION 3.16)
project(micro_events_host_test LANGUAGES C)

# The sensor test runs in one PC thread and needs no MCU interrupt support.
set(host_port_dir "${CMAKE_CURRENT_BINARY_DIR}/host_port")
file(GENERATE OUTPUT "${host_port_dir}/porting.h" CONTENT [=[
#ifndef FRAMEWORK_PORT_H
#define FRAMEWORK_PORT_H

#include <stdint.h>

static inline uint32_t Port_enter_critical(void)
{
    return 0U;
}

static inline void Port_exit_critical(uint32_t saved)
{
    (void)saved;
}

#endif
]=])

add_executable(micro_events_test
    test_v0.1/test.c
    core/framework.c
    core/queue.c
    core/subscriber.c
    core/dispatcher.c
    include/queue_ringbuf.c
)

target_include_directories(micro_events_test PRIVATE
    "${host_port_dir}"
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)

set_target_properties(micro_events_test PROPERTIES
    OUTPUT_NAME "test_v0.1"
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)

if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    target_compile_options(micro_events_test PRIVATE -Wall -Wextra)
endif()
