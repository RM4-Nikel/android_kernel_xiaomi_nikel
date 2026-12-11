#include <assert.h>
#include "b6-otp-math.h"
int main(void){unsigned r,g,b;
 assert(!b6_otp_gains(0x106,0x1c3,0x11f,0x11b,0x1cf,0x140,&r,&g,&b));
 assert(r==0x10d && g==0x100 && b==0x116);
 assert(!b6_otp_gains(300,400,350,300,400,350,&r,&g,&b));assert(r==256&&g==256&&b==256);
 assert(b6_otp_gains(0,400,350,300,400,350,&r,&g,&b));
 assert(b6_otp_gains(300,0,350,300,400,350,&r,&g,&b));
 assert(b6_otp_gains(300,400,350,300,0,350,&r,&g,&b));
 assert(!b6_otp_gains(500,500,500,250,500,500,&r,&g,&b));assert(r==256&&g==512&&b==512);
 assert(!b6_otp_gains(500,500,500,500,500,250,&r,&g,&b));assert(r==512&&g==512&&b==256);
 assert(b6_otp_gains(1,65535,1,65535,1,65535,&r,&g,&b));
}
