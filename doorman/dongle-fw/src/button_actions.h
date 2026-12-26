#pragma once
#include "button.h"
#include "dongle.h"
#include "link.h"

/* Use the same command handlers as the host, between radio cycles. A zero
   slot selects normal pairing, without a forced replacement or 'any' mode. */
static inline int button_command(uint8_t command, uint8_t value)
{
    const uint8_t in[64] = {command, 0, value};
    uint8_t reply[61], status = ST_OK;
    return link_cmd(in, reply, &status) && status == ST_OK;
}

/* Return true to restart the existing status LED timer. A long press can
   coincide with a delayed click: the hold takes precedence. */
static inline int button_apply(uint8_t events)
{
    enum { PAIR = 0x24, PAIR_SECONDS = 30 };
    if (events & BUTTON_EVENT_LONG_PRESS) {
        if (link_pairing()) button_command(PAIR, 0);
        button_command(CMD_LINK, 0);
        return 0;
    }
    if (events & BUTTON_EVENT_DOUBLE_CLICK) {
        if (!link_enabled()) return 0;
        /* Preserve a pairing window (and target slot) opened from the PC. */
        return link_pairing() || button_command(PAIR, PAIR_SECONDS);
    }
    if (events & BUTTON_EVENT_CLICK)
        return link_enabled() || button_command(CMD_LINK, 1);
    return 0;
}
