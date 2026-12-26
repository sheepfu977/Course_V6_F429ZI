#include <assert.h>
#include <stdio.h>
#include "meter.h"

static void measure(uint32_t edges, uint16_t adc, uint32_t ms, uint32_t hz, int range)
{
    uint32_t start = UINT32_MAX-2U; // test across rollover
    for (unsigned i=0;i<TEST_HZ;i++) meter_tick(start,adc,1);
    for (unsigned i=0;i<TEST_HZ*40/1000;i++) meter_tick(start,adc,0);
    assert(!frequency_hz && !range_id && !pulse_count);
    meter_tick(start,adc,0);
    assert(window_ms == ms);
    for (unsigned i=1;i<=TEST_HZ*ms/1000;i++)
        meter_tick(start+edges,4095,0); // change knob during current window
    assert(frequency_hz==hz && range_id==(unsigned)range);
    assert(pulse_count==edges && window_ms==1000);
}
int main(void)
{
    measure(0,0,100,0,0);
    measure(5,1364,100,50,1);
    measure(250,1365,500,500,2);
    measure(500,2729,500,1000,3);
    measure(99,2730,1000,99,1);
    measure(100,4095,1000,100,2);
    measure(999,4095,1000,999,2);
    measure(2000,4095,1000,2000,3);
    measure(5000000,4095,1000,5000000,3);
    printf("PASS: 9 cases at %u Hz\n",TEST_HZ);
}

