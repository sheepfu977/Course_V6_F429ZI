#include "meter.h"
#include <stdio.h>
int main(void){
 puts("ms,adc,window,N,hz,range");
 for(unsigned i=0;i<=1050;i++){
  unsigned ms=2*i, adc=ms<350?0:ms<750?1600:3000;
  meter_tick(i,adc,0);
  printf("%u,%u,%u,%u,%u,%u\n",ms,adc,window_ms,pulse_count,frequency_hz,range_id);
 }
}

