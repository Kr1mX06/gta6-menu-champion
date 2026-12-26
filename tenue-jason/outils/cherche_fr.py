import json,sys,unicodedata
Z=json.load(open('C:/Users/UTILISATEUR/AppData/Local/Temp/essais/s/627537292564/scratchpad/fr.json',encoding='utf8'));n=lambda s:''.join(c for c in unicodedata.normalize('NFD',s.lower()) if not unicodedata.combining(c))
for w in sys.argv[1:]:
    r=[(k,t) for k,t in Z.items() if all(z in n(t) for z in w.split('+'))];print('##',w,len(r));[print('  ',k,t) for k,t in r[:30]]
