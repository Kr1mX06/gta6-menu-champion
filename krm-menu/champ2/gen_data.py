#!/usr/bin/env python3
"""gen_data.py - tables du menu Champions C (ch_data.h), extraites de l'ancien menu_krm.elf (memes cles, memes lieux)."""
import sys, os, struct
sys.path.insert(0, os.environ.get("KRM_TOOLS", os.path.expanduser("~/w/tools")))
from g0 import *

T = {"": 0}; blob = bytearray(b"\0")
def t(s):
    s = s.replace("&amp;", "&").replace("\u2019", "'")
    if s not in T:
        T[s] = len(blob); blob.extend(s.encode() + b"\0")
    return T[s]
L = ["/* genere par gen_data.py : ne pas modifier a la main */"]
def arr(typ, name, rows): L.append("static const %s %s[%d] = {\n%s\n};" % (typ, name, len(rows), ",\n".join(rows)))
def words(n): r = raw(n); return struct.unpack("<%dI" % (len(r) // 4), r)

FR = {"Super":"Super","Sports":"Sport","Sports Classics":"Sport classiques","Muscle":"Muscle","Coupes":"Coupés","Sedans":"Berlines","Compacts":"Compactes","SUVs":"SUV",
"Pickups":"Pick-up","Off-Road":"Tout-terrain","Vans":"Camionnettes","Motorcycles":"Motos","Cycles":"Vélos","Boats":"Bateaux","Helicopters":"Hélicoptères","Planes":"Avions",
"Emergency":"Urgences","Military":"Militaire","Trucks":"Camions","Service":"Service","Industrial":"Industriel","Utility":"Utilitaires","Trailers":"Remorques","Trains":"Trains",
"Pistols":"Pistolets","Revolvers":"Revolvers","SMG":"Mitraillettes","Shotguns":"Fusils à pompe","Assault":"Fusils d'assaut","Tactical":"Fusils tactiques","Sniper":"Snipers",
"MG":"Mitrailleuses","Launchers":"Lanceurs","Explosives":"Explosifs","Special":"Spéciales","Melee":"Mêlée","Equipment":"Équipement",
"Abandoned":"Abandonnés","Activities":"Activités","Airports":"Aéroports","Banks":"Banques","Barbers":"Coiffeurs","Bars & Clubs":"Bars et clubs","Car Dealers":"Concessionnaires",
"Car Washes":"Lavages auto","Clothing Stores":"Vêtements","Convenience Stores":"Supérettes","EV Chargers":"Bornes électriques","Electronics":"Électronique","Fire Stations":"Pompiers",
"Food & Drink":"Restaurants","Gang Territory":"Territoire de gang","Garages":"Garages","Gas Stations":"Stations-service","Gun Stores":"Armureries","Gyms":"Salles de sport",
"Hospitals":"Hôpitaux","Hotels & Motels":"Hôtels et motels","Houses":"Maisons","Hunting Spots":"Coins de chasse","Impound Lots":"Fourrières","Jewelry Stores":"Bijouteries",
"Landmarks":"Monuments","Liquor Stores":"Vins et alcools","Loan Offices":"Prêteurs","Marinas":"Ports de plaisance","Mod Shops":"Ateliers de tuning","Offices":"Bureaux","Other":"Autres",
"Pawn Shops":"Prêteurs sur gages","Pay 'n' Sprays":"Pay 'n' Spray","Pharmacies":"Pharmacies","Police Stations":"Commissariats","Prisons":"Prisons","Residential":"Résidences",
"Restricted Areas":"Zones interdites","Safehouses":"Planques","Services":"Services","Ships":"Navires","Shooting Ranges":"Stands de tir","Tattoo Parlors":"Tatoueurs",
"Transit Stations":"Gares","Transport":"Transports","Utilities":"Installations","Cemeteries":"Cimetières","Discoverables":"À découvrir","Oddities":"Bizarreries","Shipwrecks":"Épaves",
"Statues":"Statues","Vehicle Finds":"Véhicules cachés","Viewpoints":"Points de vue","Main Characters":"Héros","Story Characters":"Personnages de l'histoire","Animals: Dogs":"Chiens",
"Animals: Cats":"Chats","Animals: Birds":"Oiseaux","Animals: Fish & Sea Life":"Poissons et mer","Animals: Reptiles & Amphibians":"Reptiles","Animals: Farm":"Animaux de ferme",
"Animals: Wild":"Animaux sauvages","Police & Uniformed Services":"Police et uniformes","Emergency Services":"Secours","Gangs":"Gangs","Workers: Shops & Venues":"Employés",
"Workers: Other Jobs":"Autres métiers","Beach & Tourists":"Plage et touristes","Pedestrians: Men":"Passants : hommes","Pedestrians: Women":"Passants : femmes"}
def fr(s):
    s = s.replace("&amp;", "&")
    return "Cartes : " + s[7:] if s.startswith("Cards: ") else FR.get(s, s)

VC = {0x85be39be:"Pneus",0x5fbd8e4d:"Jantes",0xcd3c05e8:"Jantes arrière",0xcdad26d9:"Pneus arrière",0x814a6407:"Disques de frein",0xee557cc2:"Disques arrière",0xe2f7859b:"Étriers",
0xc98dbea6:"Étriers arrière",0xbb36e0ee:"Jantes avant",0x98b9b49a:"Étriers avant",0x975ac445:"Roues",0xf55a8915:"Roue de secours",0xd418625e:"Châssis",0x9bbfb64c:"Kit carrosserie",
0x80116e55:"Échappement",0xe7a4b1f5:"Pare-chocs avant",0xff4fb4a6:"Fixations de toit",0x8d48fd33:"Pare-chocs arrière",0x659da09b:"Capot",0x8d608ff1:"Attelage",0x8cb81681:"Aileron",
0x473ddc0c:"Lame avant",0xe646752c:"Diffuseur",0x5a4394ab:"Lame de bas de caisse",0xb32aea33:"Ailettes avant",0xa44b452a:"Prises d'air de toit",0xbc96a7e5:"Toit",0x15c4ca9b:"Aile gauche",
0x32418394:"Aile droite",0xba5dedee:"Entrées d'air",0x7057084c:"Pare-buffle",0xda2aa669:"Admission",0xf7df3bd4:"Calandre",0x47f5fa25:"Marchepieds",0x93f5716c:"Crochet de remorquage",
0x86795afc:"Accessoires de benne",0x1c9dd6fe:"Benne",0xb55e9119:"Coffre",0x11e06ead:"Parachute de freinage",0x170c3d78:"Rétroviseurs",0x731d1927:"Sabot",0x278dd8a3:"Réservoir",
0x626a2997:"Extras de benne",0xf8b27977:"Garde-boue avant",0x707a6c65:"Accessoires de toit",0x5b2d3e8a:"Protège-mains",0xf9cd9857:"Pignon",0x0b6be600:"Fourche",0xa0e3ab7f:"Bas de caisse",
0x487b1907:"Garde-boue arrière",0x06def7cd:"Bulle",0xf28477ce:"Guidon",0x9233ba5e:"Supports d'antenne",0x11480fe5:"Protège-carter",0xf77d2a3e:"Tourelle",0xee6777a4:"Antennes",
0x983ba8fd:"Extras arrière moto",0x18729f39:"Accessoires de coffre",0x5405652c:"Accessoires arrière",0xd318b641:"Portes arrière",0x0796d948:"Attaches de capot",0x7bd41e6f:"Sissy bar",
0x6e5e9918:"Extras de toit",0x7570e9f7:"Coque",0x87c4912b:"Portes",0x635872aa:"Extras pare-buffle",0x075ae741:"Garnitures",0xef9f3dc2:"Ailes",0x7029e21b:"Accessoires avant",
0x3f347673:"Coffre à outils gauche",0xa8c0c98e:"Coffre à outils arrière",0x139a5752:"Marchepied gauche",0xf3a7176c:"Marchepied arrière",0x54376a3c:"Carénage arrière",0x00137dc6:"Portes avant",
0xc62a212a:"Passages de roue",0x8d0cf489:"Accessoires de capot",0x0ab3d718:"Coque hélico",0xbe7ef588:"Aileron de toit",0x253270ab:"Feux de toit",0xbf7dcc43:"Vitres",0x1e614435:"Phares",
0xa3f3538a:"Projecteur",0x3b15e7e2:"Gyrophares",0x805d8f10:"Livrée",0x2b768e01:"Écusson",0x574ac2cd:"Sticker lunette",0xe9e16d84:"Sticker pare-chocs",0xb341236f:"Sticker vitres",
0x3f7f3587:"Badges",0x22c10b34:"Sticker",0xae6293fd:"Sticker pare-brise",0x166ca9ca:"Sticker hayon",0x8deec911:"Livrée de benne",0x1324c9da:"Moteur",0xe6de018f:"Suspension",
0xd2ba6a19:"Suspension arrière",0x5dabd1fe:"Suspension avant",0x3a25339a:"Freins",0x03bc4fb4:"Transmission",0xcf237743:"Boost",0xbe7e6e4d:"Moteur bateau",0x74d5e091:"Volant",
0x6e24e5b7:"Radio",0x75705483:"Arceau",0x216993ea:"Intérieur",0xd628c6ad:"Accessoires intérieurs",0xf977af0d:"Sièges",0x41842dc9:"Extras intérieurs",0xf225a922:"Chargement",0x3e34681f:"Klaxon"}

CLS = []
def cls(name, cn, tn, base=0, st=12, voff=True):
    r = raw(cn); rows = []
    for i in range(len(r) // st):
        a = struct.unpack_from("<IHHI", r, i * st) if voff else None
        if not voff: s, c, o, h = struct.unpack_from("<HHII", r, i * st)
        else: o, s, c, h = a
        rows.append("{%du,%d,%d}" % (t(fr(txt(tn, o))), s + base, c))
    arr("ch_cls", name, rows); return len(rows)

# vehicules
r = raw("kVeh"); rows = []
for i in range(len(r) // 16):
    k, h, c, f, o = struct.unpack_from("<QIBBH", r, i * 16)
    rows.append("{0x%xull,0x%xu,%du,%d,0x%x}" % (k, h, t(txt("kVehText", o)) if o else 0, c, f))
arr("ch_vehd", "D_VEH", rows); cls("D_VEHC", "kVehClass", "kVehText", voff=False)
# armes
r = raw("kWeap"); p = words("kWeapPreset"); rows = []
for i in range(len(r) // 28):
    h, lh = struct.unpack_from("<II", r, i * 28); o, = struct.unpack_from("<H", r, i * 28 + 0x16)
    rows.append("{0x%xu,0x%xu,0x%xu,%du,0x%x}" % (h, lh, p[i], t(txt("kWeapText", o)) if o else 0, r[i * 28 + 0x19]))
arr("ch_weapd", "D_WEAP", rows); cls("D_WEAPC", "kWeapClass", "kWeapText", voff=False)
# lieux + secrets
rows = []; np = len(raw("kPlaces")) // 32
for n, tn in (("kPlaces", "kPlaceText"), ("kSecrets", "kSecretText")):
    r = raw(n)
    for i in range(len(r) // 32):
        x, y, z, h, o, _ = struct.unpack_from("<4f2I", r, i * 32)
        rows.append("{%.3ff,%.3ff,%.3ff,%.4ff,%du}" % (x, y, z, h if abs(h) < 1000 else 99.0, t(txt(tn, o))))
arr("ch_place", "D_PLACE", rows)
cls("D_PLACEC", "kPlaceCats", "kPlaceText"); cls("D_SECC", "kSecretCats", "kSecretText", np)
# modeles
r = raw("kModels")
arr("ch_model", "D_MODEL", ["{0x%xull,%du}" % (struct.unpack_from("<Q", r, i * 24 + 16)[0], t(txt("kModelText", struct.unpack_from("<I", r, i * 24)[0]))) for i in range(len(r) // 24)])
cls("D_MODELC", "kModelCats", "kModelText")
# effets image
rows = []; rg = []
for c in "ABC":
    r = raw("kPostFx" + c); rg.append((len(rows), len(r) // 8))
    for i in range(len(r) // 8):
        o, h = struct.unpack_from("<II", r, i * 8); rows.append("{0x%xu,%du}" % (h, t(txt("kPostFxText", o))))
arr("ch_ht", "D_FX", rows); L.append("static const uint16_t D_FXR[3][2] = {%s};" % ",".join("{%d,%d}" % x for x in rg))
# tenues
r = raw("kOutfitNames"); of = sorted((struct.unpack_from("<I", r, i)[0], struct.unpack_from("<I", r, i + 8)[0]) for i in range(0, len(r), 12))
arr("ch_ht", "D_OUTF", ["{0x%xu,%du}" % (h, t(txt("kOutfitNameText", o))) for h, o in of])
# personnalisation
r = raw("kVehCat"); arr("ch_ht", "D_VCAT", ["{0x%xu,%du}" % (h, t(VC.get(h, txt("kVehCatNames", o)))) for h, o, g, x in struct.iter_unpack("<IHBB", r)])
def w32(n, s): v = words(s); arr("uint32_t", n, ["0x%xu" % x for x in v])
for n, s in (("D_WIND", "kWxWindHash"), ("D_SND", "kMenuSound"), ("D_PCAT", "kPaintCat"), ("D_PLAY", "kPaintLayers"), ("D_PTYPE", "kPaintTypeCat"), ("D_FIN", "kFinishItem")): w32(n, s)
r = raw("kWeather"); arr("uint32_t", "D_WX", ["0x%xu" % struct.unpack_from("<I", r, i + 8)[0] for i in range(0, len(r), 16)])
v = struct.unpack("<66f", raw("kWaterLookV")); arr("float", "D_WATER", ["{%s}" % ",".join("%rf" % x for x in v[i:i + 6]) for i in range(0, 66, 6)]); L[-1] = L[-1].replace("D_WATER[11]", "D_WATER[11][6]")
v = struct.unpack("<29H", raw("kExploType")); 
r = raw("kExploType"); arr("uint8_t", "D_EXT", ["%d" % r[i * 2] for i in range(29)]); arr("uint8_t", "D_EXR", ["%d" % r[i * 2 + 1] for i in range(29)])
r = raw("kHField"); arr("ch_hf", "D_HF", ["{0x%xu,%s}" % (struct.unpack_from("<I", r, i * 40 + 16)[0], ",".join(str(x) for x in struct.unpack_from("<4H", r, i * 40 + 20))) for i in range(8)])
ctl = []
SK = {0x877f1027, 0x8cffe0a1, 0x8bd758c, 0x37cdd50f, 0x4989fc43, 0x78114ab3}
for n in ("DPAD_UP", "DPAD_DOWN", "DPAD_LEFT", "DPAD_RIGHT", "SQUARE", "CIRCLE", "CROSS"):
    for x in words("GTA6_CTL_" + n):
        if x and x not in SK and x not in ctl: ctl.append(x)
arr("uint32_t", "D_CTL", ["0x%xu" % x for x in ctl])
r = raw("stats_attr_set.kItem"); print("stats", r.hex(" ", 4))
# textes
b_ = bytes(blob)
L.insert(1, "static const char D_T[%d] = {\n%s\n};" % (len(b_), ",\n".join(",".join(str(x if x < 128 else x - 256) for x in b_[i:i + 64]) for i in range(0, len(b_), 64))))
open(sys.argv[1], "w", newline="\n").write("\n".join(L) + "\n")
print("texte %d o, %d lieux, %d controles" % (len(b_), np, len(ctl)))
