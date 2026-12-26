import sys;sys.path.insert(0,'/mnt/c/ps5-autoloader/krims-menu/krm-tenue/outils');from fx import *;import collections
t=xm('lay.bin')
# niveau 1
for m in re.finditer(r'^  <([^/>][^>]*)>$',t,re.M):
    e=t.find('\n  </'+m[1]+'>',m.end());b=t[m.end():e];print('TOP',m[1],len(b),'cles',b.count('\n    <Key>'),'items',len(re.findall(r'^    <Item>',b,re.M)))
def val(c,n=0):
    o=[]
    for m in re.finditer(f'^( *)<Key>{c}</Key>\n',t,re.M):
        q=m[1];e=t.find('\n'+q+'</Value>',m.end());o.append((len(q),t[m.end():e]))
    return o
c=lambda x:re.sub(r'<(hash_\w+|\w+) value="([^"]*)"/>',r'\1=\2',re.sub(r'\n\s*',' ',x))
for k in sys.argv[1:]:
    o=val(k);print('#####',k,[(a,len(b)) for a,b in o]);[print(c(b)[:5000]) for a,b in o[:1]]
