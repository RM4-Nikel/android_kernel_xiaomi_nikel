from pathlib import Path
import re, subprocess, tempfile
root=Path(__file__).resolve().parents[2]/'drivers/misc/mediatek/imgsensor/src/mt6797/s5k5e8yx_b6_mipi_raw'
s=(root/'s5k5e8yxmipiraw_Sensor.c').read_text()
call=re.search(r'if\(b6_otp_gains\((.*?)\)\)return',s,re.S).group(1)
idx=list(map(int,re.findall(r'b6_word\(data\+(\d+)\)',call)))
assert len(idx)==6
# Stock disassembly field positions, seeded with saved module OTP readings.
d=bytearray(20)
for offset,value in [(7,0x106),(11,0x1c3),(9,0x11f),(14,0x11b),(18,0x1cf),(16,0x140)]:d[offset:offset+2]=value.to_bytes(2,'big')
a=[int.from_bytes(d[i:i+2],'big') for i in idx]
with tempfile.TemporaryDirectory() as t:
 p=Path(t);c='#include <assert.h>\n#include "b6-otp-math.h"\nint main(void){unsigned R,G,B;assert(!b6_otp_gains('+','.join(map(str,a))+',&R,&G,&B));assert(R==0x10d && G==0x100 && B==0x116);return 0;}\n'
 (p/'test.c').write_text(c);subprocess.run(['gcc','-Wall','-Werror','-I',str(root),str(p/'test.c'),'-o',str(p/'test')],check=True);subprocess.run([str(p/'test')],check=True)
print('Actual source OTP field mapping and saved-stock gains verified:',idx)
