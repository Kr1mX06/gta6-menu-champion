import sys;exec(open('/mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/mod.py').read().split('# 1.')[0])
import glob
W={0x52fd0016f3298ab7:'bask062_n',0x2bf86c57c1279d55:'bask062_m',0x440011ebeb3b8cb5:'casq008_m',0x54a7dd72e9a5ee3b:'sweat_c3',0xe3d8ccd08261e7be:'casq008_n(temoin)'}
B_={'textures.rpf':lit('textures.rpf',0,1490352),'textures_concat':lit('textures_concat.rpf',0,4<<20)}
for f in glob.glob(D+'p/*')+glob.glob(D+'d/*')+glob.glob(T+'*.head')+glob.glob(D+'m/bask062/*')+glob.glob(D+'m/casq008/*'):
    if os.path.isfile(f):B_[f[-34:]]=open(f,'rb').read()
for n,b in B_.items():
    h=[(W[k],b.count(struct.pack('<Q',k))) for k in W if struct.pack('<Q',k) in b]
    if h:print(n,len(b),h)
print(B_['textures.rpf'][:32],B_['textures_concat'][:32])
