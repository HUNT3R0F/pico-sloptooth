#pragma once
#include <stdint.h>
#include <stdbool.h>
typedef uint64_t absolute_time_t;
extern uint64_t sim_now_ms;
static inline absolute_time_t get_absolute_time(void){ return sim_now_ms; }
static inline uint32_t to_ms_since_boot(absolute_time_t t){ return (uint32_t)t; }
static inline absolute_time_t make_timeout_time_ms(uint32_t ms){ return sim_now_ms + ms; }
static inline bool time_reached(absolute_time_t t){ return sim_now_ms >= t; }
