#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <rl_achievements.h>
#include "cyc_core.h"
#include "cyc_host_extras.h"

/* Bit flags for all 11 base achievements (IDs 1..11) */
enum {
    ACH_WORLD_1       = 1u << 0,
    ACH_WORLD_2       = 1u << 1,
    ACH_WORLD_3       = 1u << 2,
    ACH_WORLD_4       = 1u << 3,
    ACH_WORLD_5       = 1u << 4,
    ACH_WORLD_6       = 1u << 5,
    ACH_WORLD_7       = 1u << 6,
    ACH_1_1           = 1u << 7,
    ACH_CLEAR_MARIO   = 1u << 8,
    ACH_CLEAR_PEACH   = 1u << 9,
    ACH_CLEAR_TOAD    = 1u << 10,
    ACH_CLEAR_LUIGI   = 1u << 11,
    ACH_ALL_REQUIRED  = (1u << 12) - 1u, /* All 12 bits set (0x07FF) */
    ACH_PLATINUM_SENT = 1u << 31
};

static uint32_t g_unlocked_mask = 0;

static void load_ach_mask(void) {
    FILE *f = fopen("smb2_ach_state.bin", "rb");
    if (f) {
        fread(&g_unlocked_mask, sizeof(g_unlocked_mask), 1, f);
        fclose(f);
    }
}

static void save_ach_mask(void) {
    FILE *f = fopen("smb2_ach_state.bin", "wb");
    if (f) {
        fwrite(&g_unlocked_mask, sizeof(g_unlocked_mask), 1, f);
        fclose(f);
    }
}

static void trigger_event(uint32_t flag, const char *event_name) {
    rl_ach_event(event_name);

    uint32_t before = g_unlocked_mask;
    g_unlocked_mask |= flag;

    /* Check if all 11 required achievements are now unlocked */
    if ((g_unlocked_mask & ACH_ALL_REQUIRED) == ACH_ALL_REQUIRED &&
        !(g_unlocked_mask & ACH_PLATINUM_SENT)) {
        g_unlocked_mask |= ACH_PLATINUM_SENT;
        rl_ach_event("all-achievements");
    }

    if (g_unlocked_mask != before) {
        save_ach_mask();
    }
}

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

    load_ach_mask();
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
        uint8_t character  = ram[0x008F];
        uint8_t boss_hp    = ram[0x0469];
        uint8_t boss_state = ram[0x0055];

        if (prev.initialized) {
            /* Worlds 1-6 clears */
            if (world == 0x01 && prev.world == 0x00 && stage == 0x03 && prev.stage == 0x02) {
                trigger_event(ACH_WORLD_1, "beat-world-1");
            } else if (world == 0x02 && prev.world == 0x01 && stage == 0x06 && prev.stage == 0x05) {
                trigger_event(ACH_WORLD_2, "beat-world-2");
            } else if (world == 0x03 && prev.world == 0x02 && stage == 0x09 && prev.stage == 0x08) {
                trigger_event(ACH_WORLD_3, "beat-world-3");
            } else if (world == 0x04 && prev.world == 0x03 && stage == 0x0C && prev.stage == 0x0B) {
                trigger_event(ACH_WORLD_4, "beat-world-4");
            } else if (world == 0x05 && prev.world == 0x04 && stage == 0x0F && prev.stage == 0x0E) {
                trigger_event(ACH_WORLD_5, "beat-world-5");
            } else if (world == 0x06 && prev.world == 0x05 && stage == 0x12 && prev.stage == 0x11) {
                trigger_event(ACH_WORLD_6, "beat-world-6");
            }

            if (stage == 0x01 && prev.stage == 0x00) {
                trigger_event(ACH_1_1, "beat-1-1");
            }

            /* World 7 / Wart defeat */
            bool defeated_wart = (world == 0x06 && stage == 0x13 && boss_hp == 0x00 && prev.boss_hp == 0x01 && boss_state == 0x02);
            if (defeated_wart) {
                trigger_event(ACH_WORLD_7, "beat-world-7");
            }

            /* Any level cleared as a specific character */
            bool cleared_regular_stage = (stage == prev.stage + 1 && prev.stage < 0x13);
            if (cleared_regular_stage || defeated_wart) {
                switch (character) {
                    case 0x00: trigger_event(ACH_CLEAR_MARIO, "clear-level-mario");    break;
                    case 0x01: trigger_event(ACH_CLEAR_PEACH, "clear-level-princess"); break;
                    case 0x02: trigger_event(ACH_CLEAR_TOAD,  "clear-level-toad");     break;
                    case 0x03: trigger_event(ACH_CLEAR_LUIGI, "clear-level-luigi");    break;
                }
            }
        }

        /* Rich Presence */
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
