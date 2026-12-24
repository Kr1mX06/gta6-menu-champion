#!/usr/bin/env python3
"""gen_tdata.py - listes de la page d'essais (ch_tdata.h) : sons, icones, textures et polices du jeu, tirees de l'ancien menu_krm.elf."""
import sys, os, json
D = json.load(open(sys.argv[1])); S = json.load(open(sys.argv[2])); out = sys.argv[3]
FR = dict(objective_completed="Objectif réussi", activity_completed="Activité terminée", toggle_character="Changer de héros", activity_win="Activité gagnée", cheat_deactivate="Code éteint",
 toll_booth_pass="Péage", resume="Reprendre", cheat_vehicle="Code véhicule", notification_positive="Bonne nouvelle", sell_vehicle="Véhicule vendu", back="Retour", cheat_powerup="Code force",
 cheat_clock="Code heure", select="Valider", help_text="Texte d'aide", cash_counter="Compteur d'argent", weapon_discovery_toast="Arme découverte", left_right="Gauche, droite", bag_stow="Ranger dans le sac",
 health_increment="Vie qui remonte", animal_discovery_toast="Animal découvert", vehicle_discovery_toast="Véhicule découvert", mission_choice="Choix de mission", cash_till_open="Tiroir-caisse",
 change_value="Changer une valeur", notification_boat_undock="Bateau : départ du quai", notification_neutral="Nouvelle neutre", achievement_special="Succès spécial", cheat_heal="Code vie", armor_remove="Gilet enlevé",
 achievement="Succès", activity_lose="Activité perdue", pause="Pause", up_down="Haut, bas", notification_negative="Mauvaise nouvelle", area_stinger="Nouveau quartier", enter="Entrer",
 health_full_notification="Vie pleine", cheat_cash="Code argent", error="Erreur", restock_notification="Stock refait", bag_remove="Sortir du sac", notification_boat_dock="Bateau : à quai", cheat_law="Code police",
 scroll_zoom="Zoom", cheat_inventory="Code inventaire", cheat_world="Code monde", threat_indicator="Danger", cheat_generic="Code triche", trick_shot="Beau tir")
q = lambda s: '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '"'
L = ["/* genere par gen_tdata.py : ne pas modifier a la main */"]
miss = [n for _, n in S if n and n not in FR]; assert not miss, miss
L.append("static const struct { u32 h; const char *n; } D_TSND[%d] = {\n%s\n};" % (len(S), ",\n".join("{0x%xu,%s}" % (h, q(FR[n]) if n else "0") for h, n in S)))
B = D["B"]; L.append("/* icones de la carte : image, puis fond (0 = aucun) */\nstatic const u32 D_TICO[%d][2] = {\n%s\n};" % (len(B), ",\n".join("{0x%xu,0x%xu}" % (b[1], b[2]) for b in B if b[1] or b[2]) if all(b[1] or b[2] for b in B) else ""))
if not all(b[1] or b[2] for b in B):
    B = [b for b in B if b[1] or b[2]]; L[-1] = "/* icones de la carte : image, puis fond (0 = aucun) */\nstatic const u32 D_TICO[%d][2] = {\n%s\n};" % (len(B), ",\n".join("{0x%xu,0x%xu}" % (b[1], b[2]) for b in B))
G = [d for d in D["D"] if d[0]]; T = D["T"]
L.append("static const u64 D_TDIR[%d] = { %s };" % (len(G), ", ".join("0x%xull" % d[0] for d in G)))
L.append("static const u16 D_TRNG[%d][2] = { %s };" % (len(G), ", ".join("{%d,%d}" % (d[2], d[3]) for d in G)))
L.append("static const char *const O_TDIR[%d] = { %s };" % (len(G), ", ".join(q(d[1].replace("_", " ")) for d in G)))
L.append("static const struct { u32 h; u16 w, t; } D_TTEX[%d] = {\n%s\n};" % (len(T), ",\n".join("{0x%xu,%d,%d}" % (t[0], t[1], t[2]) for t in T)))
F = {7:"Art déco gamer",12:"Art déco",13:"Art déco gras",14:"Robin gras",15:"Robin",16:"Art déco serré, épais",17:"Art déco, largeur fixe",18:"Art déco serré, fixe",19:"Pricedown",21:"Futura",22:"Machine",23:"GTA subtract",24:"Art déco, argent",25:"Pricedown italique",26:"Rage italique",27:"Art déco 27",28:"Art déco 28",29:"Art déco gras 29",30:"Art déco serré, gras"}
L.append("static const char *const D_TFNT[31] = { %s };" % ", ".join(q(F[i]) if i in F else "0" for i in range(31)))
open(out, "w", encoding="utf-8", newline="\n").write("\n".join(L) + "\n"); print(len(B), len(G), len(T), len(S))
