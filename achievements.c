/* achievements.c - Recomp Achievements integration for Super Mario Bros. 2 (USA, Rev 1)
 *
 * This file provides the HOST_EXTRAS integration for Recomp Achievements.
 * It initializes the SDK at startup and calls rl_ach_frame() once per frame.
 *
 * Two achievement modes are supported:
 * 1. Memory-based: The hosted JSON list defines rules against NES memory addresses.
 *    The port only needs to provide a memory reader and call rl_ach_frame() each frame.
 * 2. Event-based: The port calls rl_ach_event("event_name") when milestones occur.
 *    This requires knowing game routine addresses (via disassembly or hooks).
 *
 * Currently this integration provides memory-based support. Event triggers can be
 * added once game routine addresses are identified.
 */
#include "cyc_host_extras.h"
#include "cyc_core.h"

#include <rl_achievements.h>
#include <stdbool.h>
#include <stdint.h>

/* Memory reader for Recomp Achievements.
 * The callback signature is:
 *   uint32_t read_memory(uint32_t address, uint8_t* buf, uint32_t n, void* userdata)
 * Returns the number of bytes copied, or 0 for invalid address.
 * Addresses use the NES CPU address space (0x0000-0xFFFF).
 */
static uint32_t nes_read_memory(uint32_t address, uint8_t* buffer, uint32_t num_bytes, void* userdata)
{
    (void)userdata;
    if (!buffer || num_bytes == 0) return 0;

    /* NES CPU RAM is mirrored at 0x0000-0x07FF (2KB) */
    if (address < 0x2000) {
        const uint8_t* ram = cyc_cpu_ram();
        if (!ram) return 0;
        uint16_t ram_addr = (uint16_t)(address & 0x7FF);
        if (ram_addr + num_bytes > 0x800) {
            num_bytes = 0x800 - ram_addr;
        }
        for (uint32_t i = 0; i < num_bytes; ++i) {
            buffer[i] = ram[ram_addr + i];
        }
        return num_bytes;
    }

    /* PRG ROM/RAM at 0x8000-0xFFFF - use cyc_debug_peek for safe reads */
    if (address >= 0x8000) {
        uint32_t copied = 0;
        for (uint32_t i = 0; i < num_bytes; ++i) {
            uint8_t value;
            if (cyc_debug_peek((uint16_t)(address + i), &value)) {
                buffer[i] = value;
                ++copied;
            } else {
                break;
            }
        }
        return copied;
    }

    /* Cartridge work RAM at 0x6000-0x7FFF (if present) */
    if (address >= 0x6000) {
        uint32_t copied = 0;
        for (uint32_t i = 0; i < num_bytes; ++i) {
            uint8_t value;
            if (cyc_debug_peek((uint16_t)(address + i), &value)) {
                buffer[i] = value;
                ++copied;
            } else {
                break;
            }
        }
        return copied;
    }

    /* PPU registers and I/O at 0x2000-0x5FFF - not typically readable for achievements */
    return 0;
}

/* Static state */
static bool s_initialized = false;
static uint32_t s_frames = 0;
static bool s_ten_seconds_fired = false;
static const char* s_game_id = "super-mario-bros-2-recomp";
static const char* s_version = "1.0.0";

/* Local stand-ins until a hosted list exists. They only fire when the SDK is in
 * Test Mode (RL_ACH_TEST pointing at achievements-test.json); with no launcher
 * and no test list, the SDK discards them. */
static void fire_test_event(const char* name)
{
    if (s_initialized) rl_ach_event(name);
}

/* Called once at power-on, before first frame */
static void power_on(void* ctx)
{
    (void)ctx;
    if (s_initialized) return;

    /* Initialize Recomp Achievements.
     * Console name "nes" per SDK convention.
     * Memory reader is provided for memory-based lists; frame checking works either way. */
    rl_ach_set_info(s_game_id, s_version);
    int result = rl_ach_init("nes", nes_read_memory, NULL);
    if (result == 0) {
        /* No launcher channel available - SDK still initializes for test mode.
         * Events will be discarded but calls are safe. */
    }
    s_initialized = true;
    fire_test_event("test_power_on");
}

/* Called once per emulated frame, after cyc_run_frame() */
static void frame_end(void* ctx)
{
    (void)ctx;
    if (!s_initialized) return;
    rl_ach_frame();
    /* ~10 seconds at the NES frame rate. */
    if (!s_ten_seconds_fired && ++s_frames >= 600) {
        s_ten_seconds_fired = true;
        fire_test_event("test_ten_seconds");
    }
}

/* A loaded state brings the game in partway, so the SDK marks unlocks right
 * after it as Casual. The test event confirms the hook is reached. */
static void state_loaded(void* ctx)
{
    (void)ctx;
    if (!s_initialized) return;
    rl_ach_save_loaded();
    fire_test_event("test_state_loaded");
}

/* Optional: Event trigger for mods/hooks to fire event-based achievements.
 * Call with: rl_ach_event("event_name");
 * Event names must match those in the hosted JSON list.
 * This function is exported for use by mod function hooks if needed. */
void achievements_trigger_event(const char* event_name)
{
    if (s_initialized && event_name) {
        rl_ach_event(event_name);
    }
}

/* Optional: Mark an achievement as already earned (e.g., from loaded save).
 * Call with: rl_ach_event_earlier("event_name"); */
void achievements_trigger_event_earlier(const char* event_name)
{
    if (s_initialized && event_name) {
        rl_ach_event_earlier(event_name);
    }
}

/* Optional: Report that a save was loaded.
 * Should be called when the game loads a save file/state. */
void achievements_save_loaded(void)
{
    if (s_initialized) {
        rl_ach_save_loaded();
    }
}

/* Optional: Mark subsequent unlocks as Casual (e.g., cheats/debug used). */
void achievements_set_casual(const char* reason)
{
    if (s_initialized && reason) {
        rl_ach_casual(reason);
    }
}

/* HOST_EXTRAS structure - only providing power_on and frame_end hooks */
static const CycHostExtras EXTRAS = {
    .power_on = power_on,
    .frame_end = frame_end,
    .state_loaded = state_loaded,
};

const CycHostExtras* cyc_host_extras(void)
{
    return &EXTRAS;
}