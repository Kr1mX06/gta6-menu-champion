# ent_teleportation.cpp (donnees coordonnees ENT) -> tp_data.h (noms FR, categories)
import re
s=open('ent_teleportation.cpp',encoding='utf-8',errors='replace').read()
def block(name):
    i=s.index('std::vector<tele_location> '+name); j=s.index('};',i)
    return re.findall(r'\{ "([^"]+)",\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?,\s*(-?[\d.]+)f?',s[i:j])
FR={'Spaceship Part':'Pièce vaisseau','Letter Scrap':'Lettre','Submarine Piece':'Pièce sous-marin','Nuclear Waste':'Déchet nucléaire',
    'Peyote':'Peyotl','For Sale Sign':'Panneau à vendre','Hidden Package':'Paquet caché','Epsilon Tract':'Tract Epsilon'}
TT={'Spaceship Part':'Pièces vaisseau','Letter Scrap':'Lettres','Submarine Piece':'Pièces sous-marin','Nuclear Waste':'Déchets nucléaires','Peyote':'Peyotls','For Sale Sign':'Panneaux à vendre','Hidden Package':'Paquets cachés','Epsilon Tract':'Tracts Epsilon'}
cats=[]  # (titre, [(nom,x,y,z)])
col=block('LOCATIONS_COLLECTIBLES')
for en,fr in FR.items():
    L=[(fr+' '+re.sub(r'^.*?(\d+)$',r'\1',n),x,y,z) for n,x,y,z in col if re.sub(r'\s*\d+$','',n)==en]
    cats.append((TT[en], L))
cats.append(('Véhicules Epsilon',[(n.replace('Epsilon Vehicle ','Epsilon '),x,y,z) for n,x,y,z in col if n.startswith('Epsilon Vehicle')]))
cats.append(('Cascades',[('Cascade '+re.sub(r'^.*?(\d+)$',r'\1',n) if re.search(r'\d+$',n) else n,x,y,z) for n,x,y,z in block('LOCATIONS_STUNTS')]))
SEC=[('OVNI Fort Zancudo',-2052.0,3237.0,1460.0,'ufo|ufo_lod|ufo_eye',''),('OVNI désert (Sandy)',2490.0,3774.73,2453.0,'ufo|ufo_lod|ufo_eye',''),
 ('OVNI coulé',762.426,7380.371,-111.377,'',''),('Fantôme Jolene (23h-0h)',3059.62,5564.246,197.091,'',''),
 ('Trappe sous-marine',4273.95,2975.714,-170.746,'',''),('Sommet Mont Chiliad',450.718,5566.614,806.183,'',''),
 ('Intérieur vaisseau',41.64376,-779.9391,832.4024,'spaceinterior',''),('Accident train',-532.1309,4526.187,88.7955,'canyonriver01_traincrash|railing_end','railing_start|canyonriver01'),
 ('Crash avion Caida Libre',2814.7,4758.5,48.0,'Plane_crash_trench',''),('Yacht',-2023.661,-1038.038,5.577,'smboat|smboat_lod',''),
 ('Cargo SS Bulker',-163.749,-2377.94,9.3192,'cargoship','sunkcargoship'),('Tapis rouge',293.314,180.388,104.297,'redCarpet','')]
SEC+=[('Infinity Killer corps '+n.split()[-1],x,y,z,'','') for n,x,y,z in block('LOCATIONS_UNDERWATER') if 'Infinity Killer' in n]
cats.insert(0,('Secrets',SEC))
for t,b in (('Lieux connus','LOCATIONS_LANDMARKS'),('En hauteur','LOCATIONS_HIGH'),('Sous l\'eau','LOCATIONS_UNDERWATER'),('Sûrs','LOCATIONS_SAFE')):
    cats.append((t,block(b)))
esc=lambda t:t.replace('\\','\\\\').replace('"','\\"')
o=['/* genere par gen_tp.py depuis donnees ENT (coordonnees jeu) */','typedef struct { const char *n; float x, y, z; const char *ipl, *rm; } tpl;','static const tpl TPD[] = {']
idx=[]; k=0
for t,L in cats:
    idx.append((t,k,len(L)))
    for e in L:
        n,x,y,z=e[:4]; ipl,rm=(e[4],e[5]) if len(e)>4 else ('','')
        o.append('  { "%s", %sf, %sf, %sf, %s, %s },'%(esc(n),x,y,z,'"%s"'%ipl if ipl else '0','"%s"'%rm if rm else '0')); k+=1
o.append('};'); o.append('typedef struct { const char *t; int a, n; } tpcat;'); o.append('static const tpcat TPC[] = {')
for t,a,n in idx: o.append('  { "%s", %d, %d },'%(esc(t),a,n))
o.append('};'); o.append('#define NTPC %d'%len(idx))
open('tp_data.h','w',encoding='utf-8',newline='\n').write('\n'.join(o)+'\n')
for t,a,n in idx: print(t,n)
