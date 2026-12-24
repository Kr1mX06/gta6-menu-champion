#!/usr/bin/env python3
# -*- coding: utf-8 -*-
"""fr_rent.py - ch_frtab.h : noms francais des commerces (Rent Mod) et des maisons (Homestead). Les tables d'origine ne bougent pas : seul l'affichage change.
usage : fr_rent.py rt/krm_rent_data.h champ2/ch_frtab.h"""
import re, sys
import fr_mots as f
MAIS = {"10th Ave Apartment": "Appartement de la 10e avenue", "9th Ave House": "Maison de la 9e avenue", "Capri Mansion": "Manoir de Capri", "Star Island Mansion": "Manoir de Star Island", "Leaf Links Mansion": "Manoir de Leaf Links", "Belville House": "Maison de Belville", "Lake Bonner House": "Maison du lac Bonner",
 "Salton House": "Maison de Salton", "Hamlet Cottage": "Cottage de Hamlet", "Lake Tallaloko Cabin": "Cabane du lac Tallaloko", "Watson Lake House": "Maison du lac Watson", "Kelly County House": "Maison du comté de Kelly", "Southside House": "Maison de Southside"}
PH = {"A vendre pres de toi": "À vendre près de toi", "Acheter (a 25 m, 2 appuis)": "Acheter (à 25 m, 2 appuis)", "Vendre a 50 % (2 appuis)": "Vendre à 50 % (2 appuis)", "(rien a vendre)": "(rien à vendre)", "(a toi)": "(à toi)", "Loans": "Prêteur", "Jewelry Store": "Bijouterie"}
f.PLACE.update({"Loans": "Prêteur", "Jewelry Store": "Bijouterie"})
def h(b):
    x = 0x811c9dc5
    for c in b: x = (x ^ c) * 0x01000193 & 0xffffffff
    return x
D = dict(MAIS); D.update(PH)
for x in set(re.findall(r'"((?:[^"\\]|\\.)*)"', open(sys.argv[1], encoding="utf-8").read())):
    y = f.place(x)
    if y != x: D[x] = y
R = sorted((h(k.encode()), v) for k, v in D.items()); assert len({a for a, _ in R}) == len(R)
B = bytearray(b"\0"); O = {}; L = []
for a, v in R:
    if v not in O: O[v] = len(B); B += v.encode() + b"\0"
    L.append("{0x%xu,%du}" % (a, O[v]))
m = max(len(k.encode()) for k in D)
open(sys.argv[2], "w", newline="\n").write("/* genere par outils/fr_rent.py */\n#define FRX_MAX %d\nstatic const char D_FRX[%d] = {%s};\nstatic const ch_ht D_FRH[%d] = {%s};\n" % (m, len(B), ",".join(str(x if x < 128 else x - 256) for x in B), len(L), ",".join(L)))
print("rent + maisons : %d noms, %d octets" % (len(L), len(B) + 8 * len(L)))
