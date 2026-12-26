#include "button.h"
#include <assert.h>
#include <stdio.h>

static button_state_t button;
static uint32_t now;

/* Sample once per millisecond and reject duplicate events within a step. */
static void step(unsigned ms, int down, unsigned expected)
{
    unsigned seen = 0;
    while (ms--) {
        unsigned events = button_sample(&button, now++, down);
        assert(!(seen & events));
        seen |= events;
    }
    assert(seen == expected);
}

static void test(uint32_t start)
{
    button = (button_state_t){0};
    now = start;
    step(100, 0, 0);
    step(8, 1, 0);
    step(1000, 0, 0);

    /* Bounce on both edges of a single click. */
    step(6, 1, 0);
    step(5, 0, 0);
    step(70, 1, 0);
    step(5, 0, 0);
    step(6, 1, 0);
    step(300, 0, BUTTON_EVENT_RELEASE);
    step(100, 0, BUTTON_EVENT_CLICK);

    /* Second press begins inside the window but finishes debouncing after it. */
    step(50, 1, 0);
    step(295, 0, BUTTON_EVENT_RELEASE);
    step(80, 1, 0);
    step(600, 0, BUTTON_EVENT_DOUBLE_CLICK | BUTTON_EVENT_RELEASE);

    step(2999, 1, 0);
    step(400, 0, BUTTON_EVENT_CLICK | BUTTON_EVENT_RELEASE);
    step(3000, 1, 0);
    step(4000, 1, BUTTON_EVENT_LONG_PRESS);
    step(500, 0, BUTTON_EVENT_RELEASE);

    /* A hold following a click reports both, never a double click. */
    step(120, 1, 0);
    step(90, 0, BUTTON_EVENT_RELEASE);
    step(4100, 1, BUTTON_EVENT_CLICK | BUTTON_EVENT_LONG_PRESS);
    step(450, 0, BUTTON_EVENT_RELEASE);
}

int main(void)
{
    for (unsigned offset = 0; offset < 22000; offset += 83)
        test(0u - offset);  /* exercise millisecond counter rollover */
    puts("Button tests passed");
    return 0;
}
