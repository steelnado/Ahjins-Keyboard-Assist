"""Build binary Win32 resources, equivalent to EDC.rc, without a resource compiler."""
from pathlib import Path
from struct import pack, unpack_from
def align(data):
    return data+b'\0'*(-len(data)%4)
def record(kind,number,data):
    return pack('<IIHHHHIHHII',len(data),32,65535,kind,65535,number,0,0x1030 if kind else 0,0x409 if kind else 0,0,0)+align(data)
def wide(text):
    return (text+'\0').encode('utf-16le')
def block(name,value=b'',children=(),text=False):
    b=align(b'\0'*6+wide(name))+value
    for child in children:
        b=align(b)+child
    return pack('<HHH',len(b),len(value)//(2 if text else 1),int(text))+b[6:]
icon=Path('EDC.ico').read_bytes()
result=record(0,0,b'')
group=icon[:6]
for i in range(unpack_from('<H',icon,4)[0]):
    base=6+i*16
    n,offset=unpack_from('<II',icon,base+8)
    result+=record(3,i+1,icon[offset:offset+n])
    group+=icon[base:base+12]+pack('<H',i+1)
result+=record(14,1,group)
values=dict(FileDescription="EDC Autocorrect",ProductName="EDC Autocorrect",FileVersion="2.0.0",ProductVersion="2.0.0",OriginalFilename="EDC-Autocorrect.exe")
table=block('040904B0',children=[block(k,wide(v),text=True) for k,v in values.items()],text=True)
strings=block('StringFileInfo',children=[table],text=True)
lang=block('VarFileInfo',children=[block('Translation',pack('<HH',0x409,1200))],text=True)
fixed=pack('<13I',0xFEEF04BD,65536,131072,0,131072,0,63,0,0x40004,1,0,0,0)
result+=record(16,1,block('VS_VERSION_INFO',fixed,[strings,lang]))
Path('EDC.res').write_bytes(result)
