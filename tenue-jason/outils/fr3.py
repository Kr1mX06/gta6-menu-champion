# WSL RAM : 14 langues, 1 table commune -> langue ; puis export francais
import subprocess,json,os,re,shutil
exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/outils/fr2.py').read().split('def un(x)')[0])
def tab(x,h):
    f=D+x['hash']+'.rpf'
    with open(f,'wb') as k:k.write(g(x,0,1<<20));k.truncate(x['real'])
    J=json.loads(subprocess.run(C+['list',f,'--json']+X,capture_output=True,text=True).stdout);S=sorted(e['start'] for e in J)+[x['real']];nx=lambda s:min(q for q in S if q>s)-s
    y=[e for e in J if e['hash']==h][0]
    with open(f,'r+b') as k:k.seek(y['start']);k.write(g(x,y['start'],nx(y['start'])))
    subprocess.run(C+['extract',f,D+'x'+x['hash'],'--entry',h,'--decrypt']+X,capture_output=True)
    b=b''.join(open(d+'/'+q,'rb').read() for d,_,F in os.walk(D+'x'+x['hash']) for q in F)
    return x,[s.decode('utf8','replace') for s in re.findall(rb'[\x20-\x7e\xc2-\xf4\x80-\xbf]{12,}',b)][-3:]
if __name__=='__main__':
    with T(4) as e:
        for x,s in e.map(lambda x:tab(x,'0x01a3b20c5137700f'),L):print(x['hash'],[q[:110] for q in s],flush=True)
