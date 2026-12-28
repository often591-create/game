# Draws the characters of the shop signs in Chongqing into Preview/SignGlyphs.h.
# Font: Noto Sans CJK SC Bold, SIL Open Font License 1.1.
#   python3 sign_glyphs.py <NotoSansCJK-Bold.ttc> <out.h>
import sys,numpy as np
from PIL import Image,ImageDraw,ImageFont
WORDS='火锅 小面 茶馆 串串 酒楼 药房 旅馆 书店 烧烤 足浴 酸辣粉 豆花饭 冰粉 理发 超市 眼镜 抄手 江湖菜 夜宵 便利店'.split()
N,S=24,4;font=ImageFont.truetype(sys.argv[1],int(N*S*.96),index=2);out=[];start=[]
for w in WORDS:
    start.append((len(out),len(w)))
    for ch in w:
        im=Image.new('L',(N*S,N*S));d=ImageDraw.Draw(im);a,b,c,e=d.textbbox((0,0),ch,font=font);d.text((N*S/2-(a+c)/2,N*S/2-(b+e)/2),ch,255,font=font)
        g=np.array(im.resize((N,N),Image.BOX));q=np.clip(np.round(g/85.),0,3).astype(int).ravel()
        out.append([sum(int(v)<<(2*i) for i,v in enumerate(q[k:k+16])) for k in range(0,N*N,16)])
with open(sys.argv[2],'w',newline='\n') as f:
    f.write('#pragma once\n// Made by Tests/Tools/sign_glyphs.py from Noto Sans CJK SC Bold (SIL OFL 1.1).\n// 24 x 24 pixels of two bits for each character: '+' '.join(WORDS)+'\n#include <cstdint>\nnamespace ND { namespace Signs {\n')
    f.write(f'constexpr int Count={len(out)},Words={len(WORDS)};\nstruct Text {{int first,length;}};\nconstexpr Text Word[Words]={{'+','.join('{%d,%d}'%s for s in start)+'};\n')
    f.write('constexpr uint32_t Glyph[Count][36]={\n'+',\n'.join('{'+','.join('0x%xu'%v for v in g)+'}' for g in out)+'};\n}}\n')
print(len(out),'glyphs')
