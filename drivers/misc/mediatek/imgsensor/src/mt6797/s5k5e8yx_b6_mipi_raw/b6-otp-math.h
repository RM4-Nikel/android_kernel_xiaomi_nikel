/* GPL-2.0: Nikel B6 G-normalized OTP WB, stock integer arithmetic. */
#ifndef NIKEL_B6_OTP_MATH_H
#define NIKEL_B6_OTP_MATH_H
static inline int b6_otp_gains(unsigned ur, unsigned ug, unsigned ub,
 unsigned gr, unsigned gg, unsigned gb, unsigned *r, unsigned *g, unsigned *b)
{
 unsigned long long unit_r,unit_b,golden_r,golden_b,rr,br,base,rv,gv,bv;
 if(!ur || !ug || !ub || !gr || !gg || !gb) return -1;
 unit_r=((unsigned long long)ur<<10)/ug; unit_b=((unsigned long long)ub<<10)/ug;
 golden_r=((unsigned long long)gr<<10)/gg; golden_b=((unsigned long long)gb<<10)/gg;
 if(!unit_r || !unit_b || !golden_r || !golden_b)return -1;
 rr=golden_r*1000/unit_r; br=golden_b*1000/unit_b;
 base=rr<br?rr:br; if(base>1000)base=1000; if(!base)return -1;
 rv=rr*256/base; gv=256000/base; bv=br*256/base;
 if(rv<256 || gv<256 || bv<256 || rv>65535 || gv>65535 || bv>65535)return -1;
 *r=rv;*g=gv;*b=bv;return 0;
}
#endif
