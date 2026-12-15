import struct
from pathlib import Path
icons = [(n, Path(f'AKA.iconset/icon_{n}x{n}.png').read_bytes()) for n in [16,32,128,256]]
offset=6+16*len(icons)
with open("AKA.ico","wb") as f:
    f.write(struct.pack('<HHH',0,1,len(icons)))
    for n,png in icons:
        f.write(struct.pack('<BBBBHHII',n%256,n%256,0,0,1,32,len(png),offset))
        offset+=len(png)
    for _,png in icons:
        f.write(png)
