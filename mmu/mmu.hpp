#include <stdint.h>

extern "C" void translation_table_init();
extern "C" uint64_t get_tt0_address();
extern "C" uint64_t get_ttb0_address();

extern uint64_t tt_0[512];
extern uint64_t tt_1[512];
extern uint64_t tt_2[512];

extern uint64_t ttb_0[512];
extern uint64_t ttb_1[512];
extern uint64_t ttb_2[512];