cmake_minimum_required(VERSION 3.16)
project(micro_events_host_test LANGUAGES C)

# The host tests run on one thread and need no MCU interrupt support.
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

#ifdef SYS_1MS_WAKEUP
void Port_1ms_wakeup_config(void);
#endif

#endif
]=])

set(framework_sources
    core/framework.c
    core/queue.c
    core/subscriber.c
    core/dispatcher.c
    include/queue_ringbuf.c
)

add_executable(micro_events_test test/test_v0.2.2.c ${framework_sources})
set_target_properties(micro_events_test PROPERTIES OUTPUT_NAME "test_v0.2.2")
# Exercise the test wakeup hook even when the project config disables it.
target_compile_definitions(micro_events_test PRIVATE SYS_1MS_WAKEUP=)

target_include_directories(micro_events_test PRIVATE
    "${host_port_dir}"
    "${CMAKE_CURRENT_SOURCE_DIR}"
    "${CMAKE_CURRENT_SOURCE_DIR}/core"
    "${CMAKE_CURRENT_SOURCE_DIR}/include"
)
set_target_properties(micro_events_test PROPERTIES
    C_STANDARD 11
    C_STANDARD_REQUIRED YES
    C_EXTENSIONS NO
)
if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
    target_compile_options(micro_events_test PRIVATE -Wall -Wextra)
endif()

enable_testing()
foreach(test_case IN ITEMS
    queue_full
    queue_empty
    no_subscribers
    multiple_subscribers
    subscriber_pool_full
    subscriber_logout
    republish
    idle_queue
    idle_delete
    framework_loop
    test_pushfront
)
    add_test(NAME ${test_case} COMMAND micro_events_test ${test_case})
    set_tests_properties(${test_case} PROPERTIES TIMEOUT 10 SKIP_RETURN_CODE 77)
endforeach()
