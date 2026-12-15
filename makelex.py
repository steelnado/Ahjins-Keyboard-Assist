"""Build an embedded English vocabulary and part-of-speech index. No downloads at runtime."""
import collections, re, sys, zipfile, hashlib
from pathlib import Path
d=Path(sys.argv[1])
values=collections.defaultdict(int)
def include(w,flag):
    w=w.lower()
    if re.fullmatch("[a-z][a-z']{0,47}",w): values[w]|=flag
for word in (d/'words.txt').read_text().split():
    include(word,1)
old=(d/'webster.txt').read_text(encoding='utf-8-sig')
assert '*** END OF THE PROJECT GUTENBERG' in old
for heading in re.findall(r"^([A-Z][A-Z'; ]{1,54})\n",old,re.M):
    for word in heading.split(';'): include(word.strip(),2)
archive=zipfile.ZipFile(d/'wordnet.zip')
for name,flag in [('noun',4),('verb',8),('adj',16),('adv',32)]:
    for entry in archive.read('wordnet/index.'+name).decode().splitlines():
        if entry and not entry.startswith(' '):include(entry.split()[0],flag)
    for entry in archive.read('wordnet/'+name+'.exc').decode().splitlines():
        if entry:include(entry.split()[0],flag if name!='verb' else 64)
freq=set(re.findall(r"([a-z']+)\\0",Path('dictionary.h').read_text()))
assert len(freq)==100000
for word in freq:include(word,128)
for word in re.findall(r"[a-z']+",Path('slang.h').read_text().split('static const char protected_words[] =')[1].split(';')[0]):include(word,1)
for word in """doomscroll doomscrolled doomscrolling deepfake deepfakes livestream livestreamed livestreaming
vlog vlogger podcast livestreamers microblog chatbot chatbots fintech crowdfund crowdfunding crowdsourced
selfie selfies unmute muted repost subtweet screenshot screenshots screenshare coworking telehealth async
cryptocurrency cancelable cancellable minigames metaverse touchpad smartphone smartphones emoji emojis
vibing ghosting lore canon headcanon yapping skibidi simp rizz rizzler rizzed delulu demure slay
yonder forsooth hither thither whence whither hence betwixt prithee hast dost doth wouldst couldst
wherefore hath mayhap anon art thee thy thine thou ye alas alack harken huzzah ere aught naught
henceforth fain wherewithal perchance notwithstanding behold quoth betimes morrow verily
whereupon whilst erewhile shouldst wilt canst shalt wast wert fareth loveth speaketh cometh goeth
midst certes lo behold o'er ne'er e'er 'tis 'twas methinks""".split():include(word,1)
# Add only unambiguous, long restorations not already covered by the frequency table.
def skeleton(w):return w.translate(str.maketrans('','','edc'))
common={skeleton(w) for w in freq}
ext={}
for w in values:
    k=skeleton(w)
    if k==w or len(k)<6 or k in values or k in common or len(w)-len(k)>4 or "'" in w:continue
    ext[k]=w if k not in ext else ''
unique={k:v for k,v in ext.items() if v}
notices="""AKS word data

The 100,000 ranked entries come from the supplied EDC executable.
Supplemental sources used for spelling, historical headwords and grammar
- English Words, https://github.com/dwyl/english-words (words_alpha.txt)
- Webster's Unabridged Dictionary, https://www.gutenberg.org/ebooks/29765 (headwords only)
- WordNet 3.0, https://wordnet.princeton.edu/ (parts of speech, distributed via NLTK)

"""+(d/'license').read_text()+'\n\n'+archive.read('wordnet/LICENSE').decode()
Path('Word-data.txt').write_text(notices)
def cstr(s):return s.replace('\\','\\\\').replace('"','\\"').replace('\n','\\n')
def writeindex(f,name,table):
    offsets=[];pos=0
    f.write('static const char '+name+'Data[] =\n')
    for j,key in enumerate(sorted(table)):
        if j%24==0:
            offsets.append(pos)
            if j:f.write('"\n')
            f.write('"')
        v=table[key]
        flag=isinstance(v,int)
        f.write(key+r'\000'+(('\\%03o'%v) if flag else (v+r'\000')))
        pos+=len(key)+1+(1 if flag else len(v)+1)
    f.write('";\nstatic const unsigned '+name+'Blocks[] = {\n')
    for i in range(0,len(offsets),16):f.write(','.join(map(str,offsets[i:i+16]))+',\n')
    f.write('};\n')
with open('english.h','w') as f:
    f.write('#pragma once\n#define AKS_WORDS '+str(len(values))+'\n#define AKS_RARE '+str(len(unique))+'\n')
    f.write('__attribute__((used)) static const char dataCredits[] = "'+cstr(notices)+'";\n')
    writeindex(f,'english',values);writeindex(f,'restored',unique)
print(len(values),'indexed spellings;',sum(bool(v&2) for v in values.values()),'historic headwords;',len(unique),'additional EDC recoveries')
for n in ('wordnet.zip','webster.txt','words.txt'):print(n,hashlib.sha256((d/n).read_bytes()).hexdigest())
