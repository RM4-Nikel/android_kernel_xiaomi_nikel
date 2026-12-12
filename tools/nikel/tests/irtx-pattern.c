#include <stdint.h>
#include <stddef.h>
#include <errno.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef uint32_t u32;
#include "../../../drivers/misc/mediatek/irtx/mt6797/irtx_pattern.h"
int main(void)
{
 u32 p[] = {31, 2, 2}, total, wave[2] = {0};
 u32 zero[] = {0}, overflow[] = {2000000,1}, huge[] = {UINT32_MAX};
 assert(!irtx_pattern_duration(p, 3, &total) && total == 35);
 irtx_pattern_encode(p, 3, wave);
 assert(wave[0] == 0x7fffffff && wave[1] == 6);
 assert(irtx_pattern_duration(zero, 1, &total) == -EINVAL);
 assert(irtx_pattern_duration(p, 0, &total) == -EINVAL);
 assert(irtx_pattern_duration(p, 65537, &total) == -EINVAL);
 assert(irtx_pattern_duration(overflow, 2, &total) == -EINVAL);
 assert(irtx_pattern_duration(huge, 1, &total) == -EINVAL);
 /* Compare every bit against an independent alternating-duration walk. */
 { u32 pattern[] = {9000,4500,560,1690,560,560,560};
   u32 output[600] = {0}, bit = 0; size_t i; unsigned j;
   assert(!irtx_pattern_duration(pattern,7,&total));
   irtx_pattern_encode(pattern,7,output);
   for(i=0;i<7;i++) for(j=0;j<pattern[i];j++,bit++)
     assert(((output[bit/32]>>(bit%32))&1) == !(i&1));
   for(;bit%32;bit++) assert(!((output[bit/32]>>(bit%32))&1));
 }
 puts("IR duration validation, word boundaries and waveform passed");
 return 0;
}
