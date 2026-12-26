# prepare bob 007 003 -> casquette 008 a l'envers. lit packs.rpf sur console, sort correctif seulement (essai_casquette/)
import subprocess,json,struct,os
B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/packs.rpf'
E=[x for x in json.load(open('tetes/packs.json')) if x['hash']=='0xf06b207fe115dd02'][0]
def lire(a,n):
    d=subprocess.run(['curl.exe','-s','-m','50','-r',f'{a}-{a+n-1}',B],capture_output=True).stdout;assert len(d)==n;return d
def joaat(b,h=0x3FAC7125):
    M=0xffffffff
    for c in b:
        c=c-256 if c>127 else c;h=(h+c)&M;h=(h+(h<<10))&M;h^=h>>6
    h=(h+(h<<3))&M;h^=h>>11;return (h+(h<<15))&M
if __name__=='__main__':
    x=lire(E['start'],E['real'])
    print('CHKS',x[0xae0174:].hex(' ',4),'taille',hex(len(x)))
    y=bytearray(x);y[0xae0174+8:0xae0174+16]=bytes(8);print('joaat signe',hex(joaat(y)))
    def u(o):return struct.unpack_from('<Q',x,o)[0]
    for n,o in(('bob base etat0',0x305d88),('bob003 etat0',0x34d0c0),('bob003 etat1',0x34d178),('cap008 envers',0x3ac258)):
        s=o-(0x305d88-0x305d88);print(n,'\n   avant',x[o-24:o].hex(' ',4),'\n   champs',[f'{u(o+8*i):016x}' for i in range(4)],'\n   apres',x[o+32:o+0xa8].hex(' ',4))
