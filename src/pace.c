/* pace.c - an even pace for matches, without the console's slowdown.
 *
 * A match's loop (0F:E485) waits for two frames, but the NES needs two to five for a tick: the men
 * on the screen decide how fast the game runs, three frames on average. `--pace steady` (the default)
 * takes the reason away and keeps the average:
 *   0E:DCB1      drawing everybody and 0E:C15E the pitch that scrolls in, half of a
 *                tick's time, are done at once: the game's own code, hooks included,
 *                while no console time passes
 *   0F:E4F3      CMP #$02, the frames waited for: PACE
 * `--pace console` is the NES. Inputs recorded at one pace do not replay at the other.
 */
#include "nsr.h"
#include "cyc_core.h"
#include "mod_function_hooks.h"

#include <stdio.h>
#include <string.h>

enum { PACE = 3, WANTED = 2 };

static bool s_steady;

/* The game's own routine, without console time. cyc_mod_call_commit does this too, but
 * refuses routines that switch banks; these put back the banks they found. */
static int at_once(uint16_t addr)
{
    static uint8_t ram[0x800];
    if (cyc_mod_isolated()) return 0;
    CycModRegs r;
    cyc_mod_regs(&r);
    size_t low = cyc_mod_prg_offset(0x8000), high = cyc_mod_prg_offset(0xA000);
    if (!cyc_mod_isolate_begin()) return 0;
    cyc_mod_allow_isolated_hooks(true);
    bool ok = cyc_mod_call(addr, &r) && cyc_mod_prg_offset(0x8000) == low && cyc_mod_prg_offset(0xA000) == high;
    memcpy(ram, cyc_cpu_ram(), sizeof ram);
    cyc_mod_isolate_end();
    if (!ok) return 0;
    for (unsigned a = 0; a < sizeof ram; a++)
        if (cyc_cpu_ram()[a] != ram[a]) cyc_mod_poke((uint16_t)a, ram[a]);
    cyc_mod_set_regs(&r);
    return 1;
}

static int on_wait(uint16_t addr)
{
    (void)addr;
    CycModRegs r;
    cyc_mod_regs(&r);
    if (s_steady) {
        r.a = r.a < PACE ? 0 : WANTED;
        cyc_mod_set_regs(&r);
    }
    return 0;
}

static const struct { const char *id; uint16_t addr; int (*fn)(uint16_t); } H[] = {
    { "pace.draw", 0xDCB1, at_once }, { "pace.screen", 0xC15E, at_once },
    { "pace.wait", 0xE4F3, on_wait },
};

bool nsr_pace_steady(void) { return s_steady; }

bool nsr_pace(const char *how)
{
    s_steady = !strcmp(how, "steady");
    if (!s_steady && strcmp(how, "console")) return false;
    for (unsigned i = 0; i < sizeof(H) / sizeof(H[0]); i++)
        if (!nes_mod_set_function_hook_enabled(H[i].id, s_steady)) return false;
    return true;
}

#if defined(_MSC_VER)
#pragma section(".CRT$XCU", read)
static void __cdecl register_pace(void);
__declspec(allocate(".CRT$XCU")) void (__cdecl *register_pace_constructor)(void) = register_pace;
#pragma comment(linker, "/include:register_pace_constructor")
static void __cdecl register_pace(void)
#else
static void register_pace(void) __attribute__((constructor));
static void register_pace(void)
#endif
{
    for (unsigned i = 0; i < sizeof(H) / sizeof(H[0]); i++)
        if (!nes_mod_register_function_entry_plugin(H[i].id, H[i].addr, H[i].fn))
            fprintf(stderr, "pace registration failed (%s)\n", H[i].id);
}
