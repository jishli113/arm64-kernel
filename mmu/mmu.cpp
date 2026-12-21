#include <stdint.h>

alignas(4096) uint64_t tt_0[512];
alignas(4096) uint64_t tt_1[512];
alignas(4096) uint64_t tt_2[512];
alignas(4096) uint64_t ttram_2[512];

alignas(4096) uint64_t ttb_0[512];
alignas(4096) uint64_t ttb_1[512];
alignas(4096) uint64_t ttb_2[512];

extern "C" void translation_table_init() {
    // Setting first memory location to translation table 1
    tt_0[0] = reinterpret_cast<uint64_t>(&tt_1[0]) + 0x3;
    //Setting to translation table 3
    tt_1[0] = reinterpret_cast<uint64_t>(&tt_2[0]) + 0x3;
    //Identity Address for RAM
    tt_1[1] = reinterpret_cast<uint64_t>(&ttram_2[0]) + 0x3;
    ttram_2[0] = 0x40000401;
    ttram_2[1] = 0x40200401;
    // 0x09 is 144 MB, and since each entry is 2 MB in table 3 it is at index 72
    tt_2[64] = 0x08000405;
    tt_2[72] = 0x09000405;
    // Setting 0x09200000 to 0x09400000 to test a non-identity translation mapping
    tt_2[73] = 0x09400405;
    // Setting 0x0 for EL0 accessible
    tt_2[0] = 0x40800441;

    ttb_0[0] = reinterpret_cast<uint64_t>(&ttb_1[0]) + 0x3;
    //Setting to translation table 3
    ttb_1[0] = reinterpret_cast<uint64_t>(&ttb_2[0]) + 0x3;
    //Identity Address for RAM
    ttb_1[1] = 0x40000401;
    // 0x09 is 144 MB, and since each entry is 2 MB in table 3 it is at index 72
    ttb_2[72] = 0x09000405;
    ttb_2[73] = 0x40800401;

}

extern "C" uint64_t get_tt0_address()
{
    return reinterpret_cast<uint64_t> (&tt_0);
}

extern "C" uint64_t get_ttb0_address()
{
    return reinterpret_cast<uint64_t> (&ttb_0);
}

