# fiche complete (cat.bin) + reglage couches (lay.bin), xml en memoire
import subprocess,re,sys
R='/mnt/c/ps5-autoloader/krims-menu/';S='/mnt/c/Users/UTILISATEUR/AppData/Local/Temp/essais/s/627537292564/scratchpad/'
def xm(f):
    p=subprocess.run([R+'vimod/bin/openrage-cli','meta','to-xml',S+f,'--anyway'],capture_output=True);t=p.stdout.decode('utf8','replace');print(f,'xml',len(t),p.stderr[-200:]);return t
def it(t,c,tag=None):
    o=[]
    for m in re.finditer(f'>{c}<',t):
        l=t.rfind('\n',0,m.start())+1;ind=len(t[l:])-len(t[l:].lstrip(' '));q=' '*(ind-2);d=t.rfind('\n'+q+'<Item',0,l);e=t.find('\n'+q+'</Item>',l);o.append(t[d+1:e+9+len(q)])
    return o
if __name__=='__main__':
    f=sys.argv[1];t=xm(f);print(t[:int(sys.argv[2])])
    for c in sys.argv[3:]:
        o=it(t,c);print('#####',c,len(o))
        for x in o[:1]:x=re.sub(r'<PropertyTags.*?</PropertyTags>','<PropertyTags~/>',x,flags=re.S);print(len(x),re.sub(r'\n\s*','\n',x)[:3800])
