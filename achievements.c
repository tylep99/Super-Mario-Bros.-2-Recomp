#include "mod_function_hooks.h"
#include <rl_achievements.h>
#include "cyc_host_extras.h"

static int on_action_event(uint16_t addr) {
    (void)addr;

    // Broadcast your event here (e.g., UDP packet, callback, IPC, log)
    rl_ach_event("jump-test");

    // Return 0 so the original 6502 routine at $8038 still runs normally!
    // (Returning non-zero skips the original routine.)
    return 0;
}

NES_MOD_CONSTRUCTOR(register_event_hooks) {
    nes_mod_register_function_entry_plugin("smb2.action_event", 0x8038, on_action_event);
    nes_mod_set_function_hook_enabled("smb2.action_event", 1);
}

static void on_host_init(void) {
    rl_ach_set_info("smb2-usa-rev1", "1.0.0");
    rl_ach_init("", NULL, NULL);
}

static void on_host_frame(void) {
    rl_ach_frame();
}

void cyc_host_extras(cyc_host_extras_t *extras) {
    extras->init = on_host_init;
    extras->post_frame = on_host_frame;
}