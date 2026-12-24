#!/usr/bin/env python3
"""gen_wear.py - tables de la garde-robe (ch_wdata.h), extraites de l'ancien menu_krm.elf : categories, noms, variantes, forme du corps."""
import sys, os, struct
sys.path.insert(0, os.environ.get("KRM_TOOLS", os.path.expanduser("~/w/tools")))
from g0 import *
T = {"": 0}; blob = bytearray(b"\0")
def t(s):
    if s not in T: T[s] = len(blob); blob.extend(s.encode() + b"\0")
    return T[s]
C = {"Hair Colour":"Couleur des cheveux","Hair Styles":"Coiffures","Beard Colour":"Couleur de barbe","Beards":"Barbes","Brows":"Sourcils","Brows Colour":"Couleur des sourcils","Chin":"Bouc","Chin Colour":"Couleur du bouc","Chops":"Favoris (poils)","Chops Colour":"Couleur des favoris","Lashes":"Cils","Lashes Colour":"Couleur des cils",
"Makeup Blush":"Blush","Makeup Brows Colour":"Maquillage sourcils","Makeup Eyeliner":"Eye-liner","Makeup Eyeshadow":"Fard à paupières","Makeup Face Full":"Maquillage complet","Makeup Lipstick":"Rouge à lèvres","Mustache Colour":"Couleur de moustache","Mustaches":"Moustaches","Piercing Brow Left":"Piercing sourcil gauche","Piercing Brow Right":"Piercing sourcil droit",
"Piercing Earlobes":"Boucles d'oreilles","Piercing Lip":"Piercing lèvre","Piercing Nose":"Piercing nez","Stubble":"Barbe de 3 jours","Stubble Colour":"Couleur barbe de 3 jours","Bandanas":"Bandanas","Glasses":"Lunettes","Goggles":"Lunettes de protection","Hair Accessories":"Accessoires cheveux","Hats":"Chapeaux et casquettes","Headphones":"Casques audio","Helmets":"Casques",
"Masks":"Masques","Neckwear":"Cravates et foulards","Sunglasses":"Lunettes de soleil","Wraps":"Foulards de tête","Armor Arm":"Protection bras","Armor Torso":"Gilet pare-balles","Base Tops":"Hauts de base","Bodices":"Bustiers","Bodysuit":"Bodys","Bras":"Soutiens-gorge","Coats":"Manteaux","Costume":"Costumes","Dresses":"Robes","Full Body":"Corps entier","Gilets":"Gilets sans manches",
"Hoodies":"Sweats à capuche","Jackets":"Vestes","Lingerie":"Lingerie","Shirts":"Chemises","Sweatshirts":"Sweats","Swimsuits":"Maillots de bain","T-Shirts":"T-shirts","Tank Tops":"Débardeurs","Towel":"Serviette","Vests":"Gilets","Armor Leg":"Protection jambes","Base Bottoms":"Bas de base","Pants":"Pantalons","Shorts":"Shorts","Skirts":"Jupes","Underwear":"Sous-vêtements",
"Boots":"Bottes","Shoes":"Chaussures","Socks":"Chaussettes","Anklets":"Bracelets de cheville","Aprons":"Tabliers","Back Packs":"Sacs à dos","Badges":"Badges","Bag Straps":"Bandoulières","Bracelet Left":"Bracelet gauche","Bracelets":"Bracelets","Camera":"Appareil photo","Cape":"Cape","Dog Tags":"Plaques militaires","Fingernails":"Ongles","Gloves":"Gants","Holsters Leg":"Holsters de jambe",
"Lights":"Lampes","Medical":"Médical","Necklaces":"Colliers","Piercings":"Piercings","Rings":"Bagues","Slings":"Écharpes de bras","Suspenders":"Bretelles","Tapes":"Bandages","Teeth Accessories":"Grillz et dents","Toenails":"Ongles de pied","Watches":"Montres","Wigs":"Perruques","Armpit Hair":"Poils d'aisselles","Armpit Hair Colour":"Couleur poils d'aisselles",
"Body Hair":"Poils du corps","Body Hair Colour":"Couleur poils du corps","Chest Hair":"Poils du torse","Chest Hair Colour":"Couleur poils du torse","Leg Hair":"Poils de jambes","Leg Hair Colour":"Couleur poils de jambes","Gore":"Blessures","Gore Head":"Blessure tête","Gore Left Arm":"Blessure bras gauche","Gore Left Calf":"Blessure mollet gauche","Gore Left Foot":"Blessure pied gauche",
"Gore Left Forearm":"Blessure avant-bras gauche","Gore Left Hand":"Blessure main gauche","Gore Leftleg":"Blessure jambe gauche","Gore Right Arm":"Blessure bras droit","Gore Right Calf":"Blessure mollet droit","Gore Right Foot":"Blessure pied droit","Gore Right Forearm":"Blessure avant-bras droit","Gore Right Hand":"Blessure main droite","Gore Rightleg":"Blessure jambe droite",
"Build":"Morphologie","Full Body Muscle Look":"Muscles : aspect général","Muscle":"Muscles : tout le corps","Weight":"Poids : tout le corps","Upper Thigh Width":"Largeur du haut des cuisses","Breast Cosmetic Volume":"Poitrine : volume chirurgie","Belly ? (3CB669D0)":"Ventre (non identifié)","Muscle ? (1A1D2A69)":"Muscles (non identifié)","Belly Round Volume":"Ventre rond",
"Breast Lift":"Poitrine : maintien","Butt Additive Volume":"Fesses : volume en plus","Breast / Chest Volume":"Poitrine : volume","Breast Spacing":"Poitrine : écart","Breast / Chest Height":"Poitrine : hauteur","Hip Height":"Hauteur des hanches"}
PZ = {"Forearm":"avant-bras","Neck":"cou","Butt":"fesses","Hip Width":"largeur des hanches","Calf":"mollets","Shoulder":"épaules","Back":"dos","Thigh":"cuisses","Upper Arm":"bras","Belly":"ventre","Breast / Chest":"poitrine","Obliques":"obliques"}
TZ = {"Ankle":"Cheville","Arm Elbow":"Coude","Arm Lower":"Avant-bras","Arm Shoulder":"Épaule","Arm Sleeve":"Bras complet","Arm Upper":"Bras","Back":"Dos","Back Lower":"Bas du dos","Back Middle":"Milieu du dos","Back Upper":"Haut du dos","Body":"Corps","Body Lower":"Bas du corps","Body Upper":"Haut du corps","Butt":"Fesse","Chest":"Poitrine","Collar":"Clavicule","Face Brow":"Sourcil","Face Cheekbone":"Pommette",
"Face Ear":"Oreille","Face Forehead":"Front","Face Temple":"Tempe","Feet":"Pied","Hand Fingers":"Doigts","Hand Knuckles":"Phalanges","Hand":"Main","Head":"Tête","Hip":"Hanche","Leg Knee":"Genou","Leg Lower":"Mollet","Leg Sleeve":"Jambe complète","Leg Upper":"Cuisse","Neck":"Cou","Ribs":"Côtes","Stomach":"Ventre","Torso":"Torse","Wrist":"Poignet"}
SD = {"Left":"gauche","Right":"droite","Centre":"centre","Full":"entier","Front":"devant","Lower":"bas"}
def cat(s, g):
    if s in C: return C[s]
    if s.startswith("Category "): return "Catégorie " + s[9:]
    for a, b in (("Muscle: ", "Muscles : "), ("Weight: ", "Poids : ")):
        if s.startswith(a): return b + PZ[s[len(a):]]
    if g == 7:
        w = s.split(); k = len(w)
        while k and " ".join(w[:k]) not in TZ: k -= 1
        if k: return ", ".join([TZ[" ".join(w[:k])]] + [("derrière" if x == "Back" else "intérieur" if x == "Left" and i and w[k + i - 1] == "Right" else SD[x]) for i, x in enumerate(w[k:])])
    return s
W = {"Open":"Ouvert","Closed":"Fermé","Hood Up":"Capuche mise","Hood Down":"Capuche baissée","Tucked":"Rentré","Untucked":"Sorti","Rolled Middle":"Retroussé","Half Open Hood Up":"Mi-ouvert, capuche mise","Half Open Hood Down":"Mi-ouvert, capuche baissée","Open Hood Up":"Ouvert, capuche mise","Open Hood Down":"Ouvert, capuche baissée","Opencollar Tucked":"Col ouvert, rentré","Opencollar Untucked":"Col ouvert, sorti",
"Hightucked":"Rentré haut","No Belt":"Sans ceinture","Hat Cap Backwards":"À l'envers","Default":"Normal","Half Open Tucked":"Mi-ouvert, rentré","Half Open Untucked":"Mi-ouvert, sorti","Half Open Tied":"Mi-ouvert, noué","Left Back Strap":"Bretelle gauche, dos","Right Back Strap":"Bretelle droite, dos","Left Strap":"Bretelle gauche","Right Strap":"Bretelle droite","Back Strap":"Bretelles dos","No Strap":"Sans bretelle",
"Head":"Tête","Under Pants":"Sous le pantalon","Over":"Par-dessus","Inner":"Dessous","Open Gilet":"Gilet ouvert","Closed Gilet":"Gilet fermé","Open Vest":"Gilet ouvert","Up Helmet":"Visière levée","Down Helmet":"Visière baissée","Off Helmet":"Casque retiré","Light On":"Lampe allumée","Light Off":"Lampe éteinte","Opencollar":"Col ouvert","Opencollar Cropped":"Col ouvert, court","Left":"Gauche","Right":"Droite","Left Hand":"Main gauche","Right Hand":"Main droite",
"Left Arm":"Bras gauche","Right Arm":"Bras droit","Neck":"Cou","Middle Waist":"Taille moyenne","Boot Tuck High":"Dans les bottes, haut","Boot Tuck Middle":"Dans les bottes","Ankle Sock":"Chaussettes courtes","No Sock":"Sans chaussettes","Under Sock":"Sous la chaussette","Tieup":"Noué","Tieup Low":"Noué bas","Tieup Middle":"Noué au milieu","No Knot":"Sans nœud","Hips":"Hanches","Waist":"Taille","Headphones On Neck":"Casque autour du cou","Ear Tuck":"Derrière l'oreille","Raised":"Relevé","Cropped":"Court","Down":"Baissé","Loose Tie Alt":"Cravate desserrée","Loose Alt Tie":"Cravate desserrée"}
G = ["Cheveux","Visage et maquillage","Tête et yeux","Hauts","Bas","Pieds","Accessoires","Tatouages","Poils","Blessures"]
L = ["/* genere par gen_wear.py : ne pas modifier a la main */\ntypedef struct { u32 h, t; u16 a, b, c; u8 g, f; } ch_wcat;"]
def arr(typ, name, rows): L.append("static const %s %s[%d] = {\n%s\n};" % (typ, name, len(rows), ",\n".join(rows)))
r = raw("kWdCats"); rows = []; first = [None] * 11; cnt = [0] * 11
for i in range(len(r) // 20):
    h, alt, o, na, nb, nc, g, f = struct.unpack_from("<IIIHHHBB", r, i * 20)
    if first[g] is None: first[g] = i
    assert first[g] + cnt[g] == i; cnt[g] += 1
    rows.append("{0x%xu,%du,%d,%d,%d,%d,%d}" % (h, t(cat(txt("kWdText", o), g)), na, nb, nc, g, f))
arr("ch_wcat", "D_WCAT", rows)
L.append("static const u16 D_WGRP[10][3] = {%s};" % ",".join("{%d,%d,%d}" % (t(G[i]), first[i], cnt[i]) for i in range(10)))
r = raw("kWdWords"); hs = [struct.unpack_from("<III", r, i * 12) for i in range(len(r) // 12)]
assert [x[0] for x in hs] == sorted(x[0] for x in hs)
arr("ch_ht", "D_WWORD", ["{0x%xu,%du}" % (h, t(W.get(txt("kWdText", o), txt("kWdText", o)))) for h, _, o in hs])
r = raw("kWdNames"); hs = [struct.unpack_from("<III", r, i * 12) for i in range(len(r) // 12)]
assert [x[0] for x in hs] == sorted(x[0] for x in hs)
arr("ch_ht", "D_WNAME", ["{0x%xu,%du}" % (h, t(txt("kWdNameText", o).replace("&amp;", "&"))) for h, _, o in hs])
v = struct.unpack("<39I", raw("kBsCat")); arr("u32", "D_BSCAT", ["0x%xu" % x for x in v])
b_ = bytes(blob)
L.insert(1, "static const char D_W[%d] = {\n%s\n};" % (len(b_), ",\n".join(",".join(str(x if x < 128 else x - 256) for x in b_[i:i + 64]) for i in range(0, len(b_), 64))))
open(sys.argv[1], "w", newline="\n").write("\n".join(L) + "\n"); print("garde-robe : texte", len(b_), "categories", len(rows), "noms", len(hs))
