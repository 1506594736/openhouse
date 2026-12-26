#pragma once
#include <stdint.h>

enum {
    BUTTON_EVENT_CLICK = 1,
    BUTTON_EVENT_DOUBLE_CLICK = 2,
    BUTTON_EVENT_LONG_PRESS = 4,
    BUTTON_EVENT_RELEASE = 8
};
enum { BUTTON_DEBOUNCE_MS = 20, BUTTON_DOUBLE_MS = 300, BUTTON_LONG_MS = 3000 };

typedef struct {
    uint32_t changed_at, pressed_at, released_at;
    uint8_t raw, down, pending, held;
} button_state_t;

/* Called once per sample. Times are unsigned milliseconds so rollover is safe.
   A second press within the gap reserves the first click until release or hold. */
static inline uint8_t button_sample(button_state_t *s, uint32_t now, uint8_t pressed)
{
    uint8_t events = 0;
    if (pressed != s->raw) {
        s->raw = pressed;
        s->changed_at = now;
    }
    if (s->pending && !s->down && now - s->released_at >= BUTTON_DOUBLE_MS &&
        (!pressed || s->changed_at - s->released_at >= BUTTON_DOUBLE_MS)) {
        s->pending = 0;
        events |= BUTTON_EVENT_CLICK;
    }
    /* A release still being debounced must not extend the measured hold. */
    const uint32_t end = pressed ? now : s->changed_at;
    if (s->down && !s->held && end - s->pressed_at >= BUTTON_LONG_MS) {
        s->held = 1;
        events |= BUTTON_EVENT_LONG_PRESS;
        if (s->pending) {
            s->pending = 0;
            events |= BUTTON_EVENT_CLICK;
        }
    }
    if (s->raw != s->down && now - s->changed_at >= BUTTON_DEBOUNCE_MS) {
        s->down = s->raw;
        if (s->down) {
            s->pressed_at = s->changed_at;
            s->held = 0;
        } else {
            events |= BUTTON_EVENT_RELEASE;
            if (!s->held) {
                if (s->pending) {
                    s->pending = 0;
                    events |= BUTTON_EVENT_DOUBLE_CLICK;
                } else {
                    s->pending = 1;
                    s->released_at = s->changed_at;
                }
            }
        }
    }
    return events;
}
