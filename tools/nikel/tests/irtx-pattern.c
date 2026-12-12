#include <stdint.h>
#include <stddef.h>
#include <errno.h>
#include <assert.h>
#include <string.h>
#include <stdio.h>
typedef uint32_t u32;
typedef uint64_t u64;
#include "../../../drivers/misc/mediatek/irtx/mt6797/irtx_pattern.h"
typedef uint64_t u64_unused;
int main(void)
{
 u32 p[] = {400,50,50}, total, wave[2] = {0};
 u32 zero[] = {0}, overflow[] = {2000000,1}, huge[] = {UINT32_MAX};
 assert(!irtx_pattern_duration(p,3,&total) && total==500);
 /* 40 kHz: 650 ticks/cycle; 16 mark, 2 space, 2 mark cycles. */
 assert(irtx_pattern_bits(p,3,650)==40);
 irtx_pattern_encode(p,3,650,wave);
 assert(wave[0]==0x55555555 && wave[1]==0x50);
 assert(irtx_pattern_duration(zero,1,&total)==-EINVAL);
 assert(irtx_pattern_duration(p,0,&total)==-EINVAL);
 assert(irtx_pattern_duration(p,65537,&total)==-EINVAL);
 assert(irtx_pattern_duration(overflow,2,&total)==-EINVAL);
 assert(irtx_pattern_duration(huge,1,&total)==-EINVAL);
 assert(irtx_pattern_cycles(9000,684)==342);
 assert(irtx_pattern_cycles(4500,684)==171);
 puts("IR duration validation, carrier cycles, word boundaries and zero padding passed");
 return 0;
}
