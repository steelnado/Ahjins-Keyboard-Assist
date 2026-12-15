"""Create static C arrays from the user's original x64 EDC-Autocorrect.exe."""
import hashlib, re, struct, sys
from pathlib import Path
data = Path(sys.argv[1]).read_bytes()
if hashlib.sha256(data).hexdigest() != '1e4bf485a439211980be253c30a034924041ba04d439c1380f29124aba68deee':
    raise SystemExit('Expected the original EDC-Autocorrect.exe supplied with this request')
blob = data[0xf4a0:0xd80dd]
words = blob[:-1].split(b'\0')
freq = struct.unpack_from('<100000I',data,0xd80e0)
assert len(words) == len(set(words)) == len(freq)
assert all(re.fullmatch(b"[a-z']{1,63}", w) for w in words)
assert sorted(freq,reverse=True) == list(freq)
with open('dictionary.h','w',encoding='ascii') as f:
    f.write('static const char words[] =\n')
    for i in range(0,len(words),12):
        f.write('"' + ''.join(w.decode()+'\\0' for w in words[i:i+12]) + '"\n')
    f.write(';\nstatic const unsigned freq[] = {\n')
    for i in range(0,len(freq),18):
        f.write(','.join(map(str,freq[i:i+18]))+',\n')
    f.write('};\n')
