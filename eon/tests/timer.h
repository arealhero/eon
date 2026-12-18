#pragma once

#ifndef ENABLE_TIMER
#    define ENABLE_TIMER 0
#endif

#if ENABLE_TIMER
#    define START_TIMER(name)                                           \
    const Timestamp name##_start = platform_get_current_monotonic_timestamp()

#    define END_TIMER(name, message)                                    \
    do                                                                  \
    {                                                                   \
        const Timestamp name##_end = platform_get_current_monotonic_timestamp(); \
        println("{} in {} mcs", message, name##_end - name##_start);    \
    }                                                                   \
    while (0)
#else
#    define START_TIMER(name)
#    define END_TIMER(name, message)
#endif
