import sys;sys.path.insert(0,'/mnt/c/ps5-autoloader/krims-menu/krm-tenue/outils');from fx import *;import collections
t=xm('cat.bin')
for f in('hash_B70A22C1','hash_1D52BC91','hash_83698D93','hash_35FF19D7','hash_3B7601DE','hash_7E43B9A9'):
    n=t.count(f'<{f}/>');q=re.findall(f'<{f}>(.*?)</{f}>',t,re.S);print(f,'vides',n,'remplis',len(q),collections.Counter(x if len(x)<40 else 'bloc' for x in q).most_common(6));
    b=[x for x in q if len(x)>=40][:1]
    if b:print('   ',re.sub(r'\s+',' ',b[0])[:1500])
print(collections.Counter(re.findall(r'<hash_46D26D93 value="(\d+)"',t)).most_common(8))
print(collections.Counter(re.findall(r'<hash_A41D353B>([^<]*)<',t)).most_common(8))
for m in re.finditer(r'^  <([^/>][^>]*)>$',t,re.M):e=t.find('\n  </'+m[1]+'>',m.end());print('TOP',m[1],e-m.end())
