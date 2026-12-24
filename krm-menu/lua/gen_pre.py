# embarque prelude.lua, les exemples et le mode d'emploi dans krm_lua_pre.h
import os,io
d=os.path.dirname(os.path.abspath(__file__))
def arr(n,b): return 'static const unsigned char %s[%d] = {%s};\n'%(n,len(b)+1,','.join(map(str,b+b'\0')))
o='/* genere par gen_pre.py : ne pas modifier a la main */\n'+arr('LP_PRELUDE',open(os.path.join(d,'prelude.lua'),'rb').read())
ex=sorted(os.listdir(os.path.join(d,'exemples'))); 
for i,f in enumerate(ex): o+=arr('LP_EX%d'%i,open(os.path.join(d,'exemples',f),'rb').read())
o+='static const struct { const char *n; const unsigned char *d; unsigned z; } LP_FILES[] = {%s};\n'%','.join('{"%s",LP_EX%d,sizeof LP_EX%d - 1}'%(f,i,i) for i,f in enumerate(ex))
open(os.path.join(d,'krm_lua_pre.h'),'w',newline='\n').write(o)
