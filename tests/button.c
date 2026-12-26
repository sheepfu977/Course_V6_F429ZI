#include "meter.h"
#include <assert.h>
#include <stdio.h>

static uint32_t count;
static uint16_t adc;

static void run(unsigned ticks, int pressed)
{
    while (ticks--) meter_tick(++count, adc, pressed);
}

static void check_window(uint32_t ms)
{
    assert(!window_ms && !frequency_hz && !range_id && !pulse_count);
    run(1,0);
    unsigned n = test_hz * ms / 1000;
    assert(window_ms == ms);
    run(n-1,0);
    assert(!frequency_hz);
    run(1,0);
    assert(pulse_count == n && frequency_hz == test_hz);
    assert(range_id == (test_hz == 50 ? 1U : test_hz == 500 ? 2U : 3U));
}

int main(void)
{
    const unsigned codes[] = {0, 1600, 4095};
    const unsigned windows[] = {100, 500, 1000};
    for (unsigned w=0; w<3; ++w) {
        adc = codes[w];
        for (unsigned i=0; i<3; ++i) {
            unsigned hz = test_hz, delay = hz*40/1000;
            run(delay-1,1); run(delay,0); // too short
            assert(test_hz == hz);

            run(hz-1,1); assert(frequency_hz == hz);
            run(1,1); assert(!frequency_hz && !range_id && !window_ms);
            run(hz,1); run(delay,0);
            assert(test_hz == hz); // release after long hold
            check_window(windows[w]);

            run(hz/10,1); run(delay-1,0); run(1,1); // contact bounce
            run(delay-1,0); assert(test_hz == hz);
            run(1,0);
            assert(test_hz == (hz == 500 ? 2000U : hz == 2000 ? 50U : 500U));
            check_window(windows[w]);
        }
    }
    assert(test_hz == TEST_HZ);
    // Without a jumper the frequency must come from the input, not test_hz.
    for (unsigned i=0; i<test_hz; ++i) meter_tick(count,adc,0);
    assert(!range_id && !frequency_hz);
    puts("PASS: button debounce, long reset, 3 rates x 3 windows, missing signal");
}
