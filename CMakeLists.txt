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

static inline void Port_Sleep(void)
{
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

# The core includes config.h, so copy the static test configuration under that name.
set(static_config_dir "${CMAKE_CURRENT_BINARY_DIR}/static_pool_config")
configure_file(test/staticpool_config.h "${static_config_dir}/config.h" COPYONLY)

add_executable(micro_events_test test/test_v0.3.0.c ${framework_sources})
set_target_properties(micro_events_test PROPERTIES OUTPUT_NAME "test_v0.3.0")
add_executable(test_static_pool test/test_static_pool.c ${framework_sources})
target_include_directories(test_static_pool PRIVATE "${static_config_dir}")

foreach(host_test IN ITEMS micro_events_test test_static_pool)
    # Exercise the test wakeup hook even when the project config disables it.
    target_compile_definitions(${host_test} PRIVATE SYS_1MS_WAKEUP=)
    target_include_directories(${host_test} PRIVATE
        "${host_port_dir}"
        "${CMAKE_CURRENT_SOURCE_DIR}"
        "${CMAKE_CURRENT_SOURCE_DIR}/core"
        "${CMAKE_CURRENT_SOURCE_DIR}/include"
    )
    set_target_properties(${host_test} PROPERTIES
        C_STANDARD 11
        C_STANDARD_REQUIRED YES
        C_EXTENSIONS NO
    )
    if(CMAKE_C_COMPILER_ID MATCHES "^(GNU|Clang|AppleClang)$")
        target_compile_options(${host_test} PRIVATE -Wall -Wextra)
    endif()
endforeach()

enable_testing()
foreach(test_case IN ITEMS
    queue_full
    queue_empty
    no_subscribers
    multiple_subscribers
    subscriber_pool_full
    subscriber_logout
    logout_during_dispatch
    republish
    idle_queue
    idle_delete
    framework_loop
    framework_sleep
    test_pushfront
)
    add_test(NAME ${test_case} COMMAND micro_events_test ${test_case})
    set_tests_properties(${test_case} PROPERTIES TIMEOUT 10 SKIP_RETURN_CODE 77)
endforeach()

add_test(NAME static_pools COMMAND test_static_pool)
set_tests_properties(static_pools PROPERTIES TIMEOUT 10)
