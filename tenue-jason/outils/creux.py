"""creux.py <chemin console> <sortie> a-b... : fichier creux taille reelle, morceaux lus seulement"""
import sys,os,subprocess
B='ftp://'+__import__('os').environ['PS5_HOST']+':2121/mnt/sandbox/PPSA38500_000/app0/'
def creux(src,out,size,parts):
    if not os.path.exists(out):
        open(out,'wb').close();subprocess.run(['fsutil','sparse','setflag',out],check=True,capture_output=True)
        subprocess.run(['fsutil','file','seteof',out,str(size)],check=True,capture_output=True)
    with open(out,'r+b') as f:
        for a,b in parts:
            while a<b:
                k=min(8<<20,b-a);d=subprocess.run(['curl.exe','-s','-m','25','-r',f'{a}-{a+k-1}',B+src],capture_output=True).stdout
                if len(d)!=k:sys.exit(f'arret {src} {a} {len(d)}/{k}')
                f.seek(a);f.write(d);a+=k
if __name__=='__main__':
    creux(sys.argv[1],sys.argv[2],int(sys.argv[3]),[tuple(map(int,p.split('-')))for p in sys.argv[4:]])
