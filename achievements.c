#include <stdbool.h>
#include <stdint.h>
#include <rl_achievements.h>
#include "cyc_core.h"
#include "cyc_host_extras.h"

static struct {
    bool initialized;
    uint8_t world;      /* $0635 */
    uint8_t stage;      /* $04E7 */
    uint8_t boss_hp;    /* $0469 */
    uint8_t boss_state; /* $0055 */
} prev;

static void on_power_on(void *ctx) {
    (void)ctx;
    prev.initialized = false;

    rl_ach_set_info("smb2-usa-rev1", "1.0.0");
    rl_ach_init("", NULL, NULL);
    rl_ach_presence("Title Screen");
}

static void on_frame_end(void *ctx) {
    (void)ctx;

    const uint8_t *ram = cyc_cpu_ram();
    if (ram) {
        uint8_t world      = ram[0x0635];
        uint8_t stage      = ram[0x04E7];
        uint8_t lives      = ram[0x04ED];
        uint8_t boss_hp    = ram[0x0469];
        uint8_t boss_state = ram[0x0055];

        if (prev.initialized) {
            /* ID 1: Complete World 1 (1-3 [0x02] -> 2-1 [0x03]) */
            if (world == 0x01 && prev.world == 0x00 && stage == 0x03 && prev.stage == 0x02) {
                rl_ach_event("beat-world-1");
            }
            /* ID 2: Complete World 2 (2-3 [0x05] -> 3-1 [0x06]) */
            else if (world == 0x02 && prev.world == 0x01 && stage == 0x06 && prev.stage == 0x05) {
                rl_ach_event("beat-world-2");
            }
            /* ID 3: Complete World 3 (3-3 [0x08] -> 4-1 [0x09]) */
            else if (world == 0x03 && prev.world == 0x02 && stage == 0x09 && prev.stage == 0x08) {
                rl_ach_event("beat-world-3");
            }
            /* ID 4: Complete World 4 (4-3 [0x0B] -> 5-1 [0x0C]) */
            else if (world == 0x04 && prev.world == 0x03 && stage == 0x0C && prev.stage == 0x0B) {
                rl_ach_event("beat-world-4");
            }
            /* ID 5: Complete World 5 (5-3 [0x0E] -> 6-1 [0x0F]) */
            else if (world == 0x05 && prev.world == 0x04 && stage == 0x0F && prev.stage == 0x0E) {
                rl_ach_event("beat-world-5");
            }
            /* ID 6: Complete World 6 (6-3 [0x11] -> 7-1 [0x12]) */
            else if (world == 0x06 && prev.world == 0x05 && stage == 0x12 && prev.stage == 0x11) {
                rl_ach_event("beat-world-6");
            }
            /* ID: 8: Beat 1-1 (1-1 [0x0] -> 1-2 [0x1])*/
            else if (stage == 0x01 && prev.stage == 0x00) {
                rl_ach_event("beat-1-1");
            }

            /* ID 7: Defeat Wart in 7-2 (0x13) and complete the game */
            if (world == 0x06 && stage == 0x13 &&
                boss_hp == 0x00 && prev.boss_hp == 0x01 && boss_state == 0x02) {
                rl_ach_event("beat-world-7");
            }
        }
        
        /* Update Rich Presence whenever world, stage, lives, or game state changes */
        if (world <= 6 && stage >= (world * 3)) {
            int world_num = (int)world + 1;
            int level_num = (int)(stage - (world * 3)) + 1;
            int lives_left = (int)lives;

            char presence[128];
            snprintf(presence, sizeof(presence), "World %d-%d, %d %s left",
                     world_num, level_num, lives_left,
                     lives_left == 1 ? "life" : "lives");
            rl_ach_presence(presence);
        } else {
            rl_ach_presence("Title Screen");
        }

        prev.world       = world;
        prev.stage       = stage;
        prev.boss_hp     = boss_hp;
        prev.boss_state  = boss_state;
        prev.initialized = true;
    }

    rl_ach_frame();
}

static const CycHostExtras g_extras = {
    .power_on  = on_power_on,
    .frame_end = on_frame_end,
};

const CycHostExtras *cyc_host_extras(void) {
    return &g_extras;
}
