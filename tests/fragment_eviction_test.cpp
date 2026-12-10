#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "librecomp/overlays.hpp"
#include "librecomp/sections.h"
#include "recomp.h"

extern "C" {
extern int32_t* section_addresses;
recomp_func_t* recomp_lookup_function_or_null(int32_t addr);
void recomp_register_runtime_fragment(uint8_t* rdram, uint32_t id, int32_t fragment_ptr);
void recomp_unregister_runtime_fragment(uint32_t id);
int recomp_debug_runtime_fragment(uint32_t id, uint32_t* out_section_index,
                                  int32_t* out_section_addr, int32_t* out_link_addr);
int32_t recomp_resolve_via_data_context(uint32_t link_vaddr, uint32_t data_ctx_addr);
void librecomp_fragment_input_push(uint32_t input);
uint32_t librecomp_fragment_resolve_exit(uint32_t game_result, uint32_t data_ctx_addr);

// Minimal host link stubs for overlays.cpp paths not exercised here.
void cop0_status_write(recomp_context*, gpr) {}
gpr cop0_status_read(recomp_context*) { return 0; }
void switch_error(const char*, uint32_t, uint32_t) {}
void do_break(uint32_t) {}
bool recomp_interpret_function(uint8_t*, recomp_context*, uint32_t) { return false; }
uint64_t pkmnstadium_trace_capacity(void) { return 0; }
uint64_t pkmnstadium_trace_write_idx(void) { return 0; }
const char* pkmnstadium_trace_at(uint64_t) { return nullptr; }
void psr_post_mortem_dump(const char*, const char*) {}
unsigned char* recomp_runtime_get_rdram(void) { return nullptr; }
uint64_t total_vis = 0;
}  // extern "C"

namespace ultramodern {
namespace error_handling {
void message_box(const char*) {}
}  // namespace error_handling
}  // namespace ultramodern

namespace N64Recomp {
bool discover_function_bounds(const uint8_t*, size_t, uint32_t, uint32_t,
                              size_t&, std::string&) {
    return false;
}
}  // namespace N64Recomp

namespace {

static uint64_t fnv1a_64(const uint8_t* data, size_t len) {
    uint64_t h = 0xCBF29CE484222325ull;
    for (size_t i = 0; i < len; i++) {
        h ^= uint64_t(data[i]);
        h *= 0x100000001B3ull;
    }
    return h;
}

static void write_be32_rdram(std::vector<uint8_t>& rdram, uint32_t vaddr, uint32_t val) {
    const uint32_t paddr = vaddr & 0x1FFFFFFFu;
    rdram[(paddr + 0) ^ 3] = uint8_t((val >> 24) & 0xFFu);
    rdram[(paddr + 1) ^ 3] = uint8_t((val >> 16) & 0xFFu);
    rdram[(paddr + 2) ^ 3] = uint8_t((val >> 8) & 0xFFu);
    rdram[(paddr + 3) ^ 3] = uint8_t(val & 0xFFu);
}

static uint64_t write_fragment_image(std::vector<uint8_t>& rdram, uint32_t base_vaddr,
                                     uint32_t size_in_ram, uint32_t tag_word) {
    // Write a valid FRAGMENT header (+0x08="FRAGMENT", +0x1C=sizeInRam) and unique
    // content words across the 0x100-byte hash window.
    for (uint32_t off = 0; off < 0x100; off += 4) {
        write_be32_rdram(rdram, base_vaddr + off, 0x00000000u);
    }
    write_be32_rdram(rdram, base_vaddr + 0x08, 0x46524147u);  // "FRAG"
    write_be32_rdram(rdram, base_vaddr + 0x0C, 0x4D454E54u);  // "MENT"
    write_be32_rdram(rdram, base_vaddr + 0x10, 0x000000B8u);  // entryOffset
    write_be32_rdram(rdram, base_vaddr + 0x14, size_in_ram);  // relocOffset
    write_be32_rdram(rdram, base_vaddr + 0x1C, size_in_ram);  // sizeInRam
    write_be32_rdram(rdram, base_vaddr + 0x40, tag_word);

    uint8_t window[0x100];
    const uint32_t paddr = base_vaddr & 0x1FFFFFFFu;
    for (size_t i = 0; i < sizeof(window); i++) {
        window[i] = rdram[(paddr + i) ^ 3];
    }
    return fnv1a_64(window, sizeof(window));
}

static void stub_fragA_entry(uint8_t*, recomp_context*) {}
static void stub_fragA_helper(uint8_t*, recomp_context*) {}
static void stub_fragB_entry(uint8_t*, recomp_context*) {}
static void stub_fragB_helper(uint8_t*, recomp_context*) {}
static void stub_fragC_entry(uint8_t*, recomp_context*) {}
static void stub_single_entry(uint8_t*, recomp_context*) {}

}  // namespace

int main() {
    std::vector<uint8_t> rdram(8u * 1024u * 1024u, 0);

    // Mirror Stadium's double-buffered rental model loader slots (func_80019760(5)):
    // two disjoint 0x3C000 buffers sharing pattern fragment id=0xEF (0x8FF00000).
    constexpr uint32_t kPatternId = 0xEFu;
    constexpr uint32_t kSlot0 = 0x801E4000u;
    constexpr uint32_t kSlot1 = 0x80220000u;
    constexpr uint32_t kSingleId = 0x30u;  // link vram 0x84000000
    constexpr uint32_t kSingleSlotA = 0x80300000u;
    constexpr uint32_t kSingleSlotB = 0x80320000u;

    const uint64_t hashA = write_fragment_image(rdram, kSlot0, 0x10000u, 0xAAAA0001u);
    const uint64_t hashB = write_fragment_image(rdram, kSlot1, 0x10000u, 0xBBBB0002u);
    const uint64_t hashC = write_fragment_image(rdram, kSlot0, 0x10000u, 0xCCCC0003u);

    static FuncEntry funcsA[] = {
        { stub_fragA_entry,  0x00B8u, 0x40u },
        { stub_fragA_helper, 0x0414u, 0x40u },
    };
    static FuncEntry funcsB[] = {
        { stub_fragB_entry,  0x00B8u, 0x40u },
        { stub_fragB_helper, 0x0500u, 0x40u },
    };
    static FuncEntry funcsC[] = {
        { stub_fragC_entry,  0x0100u, 0x40u },
    };
    static FuncEntry funcsSingle[] = {
        { stub_single_entry, 0x0080u, 0x40u },
    };

    static SectionTableEntry sections[] = {
        // Section 0: synthetic variant A (0xC5000000, pattern id=0xEF)
        {
            .rom_addr = 0x00920000u,
            .ram_addr = 0xC5000000u,
            .size = 0x8000u,
            .funcs = funcsA,
            .num_funcs = 2,
            .relocs = nullptr,
            .num_relocs = 0,
            .index = 0,
            .content_hash = hashA,
            .original_pattern_id = kPatternId,
        },
        // Section 1: synthetic variant B (0xC5100000, pattern id=0xEF)
        {
            .rom_addr = 0x00930000u,
            .ram_addr = 0xC5100000u,
            .size = 0x8000u,
            .funcs = funcsB,
            .num_funcs = 2,
            .relocs = nullptr,
            .num_relocs = 0,
            .index = 1,
            .content_hash = hashB,
            .original_pattern_id = kPatternId,
        },
        // Section 2: synthetic variant C (0xC5200000, pattern id=0xEF)
        {
            .rom_addr = 0x00940000u,
            .ram_addr = 0xC5200000u,
            .size = 0x8000u,
            .funcs = funcsC,
            .num_funcs = 1,
            .relocs = nullptr,
            .num_relocs = 0,
            .index = 2,
            .content_hash = hashC,
            .original_pattern_id = kPatternId,
        },
        // Section 3: non-pattern single-instance fragment (id=0x30, link 0x84000000)
        {
            .rom_addr = 0x00500000u,
            .ram_addr = 0x84000000u,
            .size = 0x4000u,
            .funcs = funcsSingle,
            .num_funcs = 1,
            .relocs = nullptr,
            .num_relocs = 0,
            .index = 3,
            .content_hash = 0,
            .original_pattern_id = 0xFFFFFFFFu,
        },
    };

    static int dummy_overlay_table[1] = { 0 };
    recomp::overlays::overlay_section_table_data_t sec_data{
        .code_sections = sections,
        .num_code_sections = 4,
        .total_num_sections = 4,
    };
    recomp::overlays::overlays_by_index_t ovl_data{
        .table = dummy_overlay_table,
        .len = 1,
    };
    recomp::overlays::register_overlays(sec_data, ovl_data);
    recomp::overlays::init_overlays();

    // 1. Load variant A into Slot 0 (0x801E4000) with id=0xEF.
    write_fragment_image(rdram, kSlot0, 0x10000u, 0xAAAA0001u);
    recomp_register_runtime_fragment(rdram.data(), kPatternId, (int32_t)kSlot0);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x00B8u)) == stub_fragA_entry);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x0414u)) == stub_fragA_helper);
    assert(section_addresses[0] == (int32_t)kSlot0);

    // 2. Load variant B into disjoint Slot 1 (0x80220000) with the SAME id=0xEF
    // (the rental detail view double-buffer path). Variant A at Slot 0 MUST
    // remain registered and callable!
    write_fragment_image(rdram, kSlot1, 0x10000u, 0xBBBB0002u);
    recomp_register_runtime_fragment(rdram.data(), kPatternId, (int32_t)kSlot1);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x00B8u)) == stub_fragA_entry);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x0414u)) == stub_fragA_helper);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot1 + 0x00B8u)) == stub_fragB_entry);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot1 + 0x0500u)) == stub_fragB_helper);
    assert(section_addresses[0] == (int32_t)kSlot0);
    assert(section_addresses[1] == (int32_t)kSlot1);

    // 2b. Data-context resolution for a 0x8FF0XXXX literal while walking Slot 0
    // (after gFragments[0xEF] moved to Slot 1) must resolve to Slot 0, not Slot 1.
    assert(recomp_resolve_via_data_context(0x8FF00414u, kSlot0 + 0x0100u) ==
           (int32_t)(kSlot0 + 0x0414u));
    librecomp_fragment_input_push(0x8FF00414u);
    assert(librecomp_fragment_resolve_exit(kSlot1 + 0x0414u, kSlot0 + 0x0100u) ==
           (kSlot0 + 0x0414u));

    // 3. Load variant C into Slot 0 (0x801E4000) overwriting variant A.
    // Variant A's stale entries at Slot 0 MUST be evicted, while variant B at
    // Slot 1 MUST remain live AND its 0x8FF000B8 alias must not be erased.
    write_fragment_image(rdram, kSlot0, 0x10000u, 0xCCCC0003u);
    recomp_register_runtime_fragment(rdram.data(), kPatternId, (int32_t)kSlot0);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x00B8u)) == nullptr);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x0414u)) == nullptr);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x0100u)) == stub_fragC_entry);
    assert(section_addresses[0] == (int32_t)0xC5000000u);
    assert(section_addresses[2] == (int32_t)kSlot0);
    // Variant B at Slot 1 is untouched:
    assert(recomp_lookup_function_or_null((int32_t)(kSlot1 + 0x00B8u)) == stub_fragB_entry);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot1 + 0x0500u)) == stub_fragB_helper);
    assert(recomp_lookup_function_or_null((int32_t)0x8FF000B8u) == stub_fragB_entry);
    assert(section_addresses[1] == (int32_t)kSlot1);

    // 4. Load an UNRECOMPILED (unknown hash) fragment into Slot 0 (overlapping C).
    // Variant C at Slot 0 must be evicted, Variant B at Slot 1 must stay live,
    // and a subsequent Memmap_ClearFragmentMemmap(0xEF) must NOT unload Variant B!
    write_fragment_image(rdram, kSlot0, 0x10000u, 0xDDDD9999u);
    recomp_register_runtime_fragment(rdram.data(), kPatternId, (int32_t)kSlot0);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x0100u)) == nullptr);
    assert(section_addresses[2] == (int32_t)0xC5200000u);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot1 + 0x00B8u)) == stub_fragB_entry);
    recomp_unregister_runtime_fragment(kPatternId);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot1 + 0x00B8u)) == stub_fragB_entry);
    assert(section_addresses[1] == (int32_t)kSlot1);

    // 5. Same-section relocation: load Variant B into Slot 0 (relocating B from
    // Slot 1 to Slot 0). Slot 1's old entries MUST be evicted when B relocates.
    write_fragment_image(rdram, kSlot0, 0x10000u, 0xBBBB0002u);
    recomp_register_runtime_fragment(rdram.data(), kPatternId, (int32_t)kSlot0);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot1 + 0x00B8u)) == nullptr);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot1 + 0x0500u)) == nullptr);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x00B8u)) == stub_fragB_entry);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x0500u)) == stub_fragB_helper);
    assert(section_addresses[1] == (int32_t)kSlot0);

    // 5b. Partial RDRAM overlap: load Variant A at kSlot0 + 0x4000 (overlapping
    // Variant B's [kSlot0, kSlot0 + 0x8000) range). Variant B MUST be evicted
    // cleanly without touching unrelated ranges.
    constexpr uint32_t kPartialSlot = kSlot0 + 0x4000u;
    write_fragment_image(rdram, kPartialSlot, 0x10000u, 0xAAAA0001u);
    recomp_register_runtime_fragment(rdram.data(), kPatternId, (int32_t)kPartialSlot);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x00B8u)) == nullptr);
    assert(recomp_lookup_function_or_null((int32_t)(kSlot0 + 0x0500u)) == nullptr);
    assert(section_addresses[1] == (int32_t)0xC5100000u);
    assert(recomp_lookup_function_or_null((int32_t)(kPartialSlot + 0x00B8u)) == stub_fragA_entry);
    assert(section_addresses[0] == (int32_t)kPartialSlot);

    // 6. Single-instance fragment relocate + unregister (cursor-corruption contract):
    write_fragment_image(rdram, kSingleSlotA, 0x4000u, 0x11111111u);
    recomp_register_runtime_fragment(rdram.data(), kSingleId, (int32_t)kSingleSlotA);
    assert(recomp_lookup_function_or_null((int32_t)(kSingleSlotA + 0x0080u)) == stub_single_entry);
    assert(section_addresses[3] == (int32_t)kSingleSlotA);

    write_fragment_image(rdram, kSingleSlotB, 0x4000u, 0x11111111u);
    recomp_register_runtime_fragment(rdram.data(), kSingleId, (int32_t)kSingleSlotB);
    assert(recomp_lookup_function_or_null((int32_t)(kSingleSlotA + 0x0080u)) == nullptr);
    assert(recomp_lookup_function_or_null((int32_t)(kSingleSlotB + 0x0080u)) == stub_single_entry);
    assert(section_addresses[3] == (int32_t)kSingleSlotB);

    recomp_unregister_runtime_fragment(kSingleId);
    assert(recomp_lookup_function_or_null((int32_t)(kSingleSlotB + 0x0080u)) == nullptr);
    assert(section_addresses[3] == (int32_t)0x84000000u);
    uint32_t dbg_idx = 99;
    int32_t dbg_addr = 0;
    int32_t dbg_link = 0;
    assert(recomp_debug_runtime_fragment(kSingleId, &dbg_idx, &dbg_addr, &dbg_link) == 1);
    assert(dbg_idx == 3u && dbg_addr == (int32_t)0x84000000u && dbg_link == (int32_t)0x84000000u);

    std::printf("Multi-instance fragment eviction regression passed.\n");
    return 0;
}
