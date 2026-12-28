/* champ2.c - menu CHAMPION (Krimo / rimka06510), GTA VI PS5 01.002.001, mode histoire.
 * Blob C autonome : remplace l'image tierce. +0 ch_script (chaque tour de script), +8 ch_pad (manette), +0x10 ch_view (dessin), +0x40 S. */
#include "ch_nat.h"
#include "ch_menu.h"
#include "ch_world.h"
#include "ch_toile.h"
#include "ch_self.h"
static int veh_kind(u64 k);
#include "ch_veh.h"
#include "ch_weap.h"
#include "ch_flood.h"
#include "ch_env.h"
#include "ch_look.h"
static const char *gtext(u32 h) { static u64 t[32] __attribute__((aligned(32))); memset(t, 0, sizeof t); t[0] = 0xffffffff00000000ull; if (!h) return 0; const char *s = FC(const char *, 0x3d1dc90ull, void *, u32)(t, h); return s && s[0] ? s : 0; }
#include "ch_wear.h"
#include "ch_fun.h"
#include "ch_new.h"
#include "ch_esp.h"
#include "ch_echo.h"
#include "ch_poss.h"
#include "../../krm-ui/krm_font2.h"

enum { PG_FAVS = PG_FAV, PG_SELF, PG_WANT, PG_VEH, PG_WEAP, PG_TP, PG_WORLD, PG_LOOK, PG_LEO, PG_SHOP, PG_SET,
       PG_MOVE, PG_BODY, PG_STAT, PG_FF, PG_VSPAWN, PG_VDRIVE, PG_VLOOK, PG_VPAINT, PG_VHAND, PG_VBREAK, PG_WBUL, PG_WX, PG_TIME, PG_WATER, PG_FXP, PG_STREET, PG_CHAOS, PG_SCENE, PG_GUARD, PG_POW, PG_MONEY, PG_HELP, PG_ZOMB, PG_HUNG, PG_CRED, PG_ECHO, PG_ESP, PG_TEST, PG_TICO, PG_TTEX, PG_VREAL, PG_BANC,
       PG_DYN, PG_VCLS = PG_DYN, PG_VLIST, PG_WCLS, PG_WLIST, PG_PCLS, PG_PLIST, PG_SCLS, PG_MCLS, PG_MLIST, PG_OUTF, PG_CUST, PG_FXL, PG_WDG, PG_WDC, PG_WDS, PG_WDL, PG_WDV, PG_BS, PG_PV, PG_SAPE, PG_EMO, PG_HOMES, PG_HOME, PG_LUA, PG_TSND, PG_TFNT, PG_N };
static void a_sea(int v) { c_flood = v; good(v ? "La mer se vide" : "Mer normale"); }
#ifdef KRM_LUA                      /* plugins Lua : version suivante (chargeur avec lua/krm_lua.c) */
#define LUA_TICK lua_tick();
#define LUA_ROW PG("Plugins Lua", PG_LUA, "Tes propres scripts, ou ceux des autres."),
#else
#define LUA_TICK
#define LUA_ROW
#endif
static int f_nc, c_ncs = 3, f_fps; static const char *const O_MAXED[] = { "D'origine", "Performances", "Style au hasard", "Les deux" };
static const char *const O_THEME[] = { "Paris domicile", "Paris rouge", "Nuit au Parc", "Paris étoile", "Paris extérieur", "Paris third" }, *const O_HEAD[] = { "Alterner", "Parc, vue large", "Parc, vue serrée", "Parc, en mouvement" }, *const O_RAIN[] = { "Non", "Pluie", "Orage" };

static int bk_mode, c_bkh[2], c_bkr[2]; static void a_banc(int m); static const char HBK[] = "L1 + Bas", HBL[] = "Rond ou stick";
static const mi I_SELF[] = {
    PG("Émotes", PG_EMO, "118 danses avec leur musique. Rond pour arrêter, menu fermé."), PG("S'asseoir", PG_BANC, "Sur un banc, son dossier ou un muret. L1 + Bas, menu fermé."),
    SEC("VIE"), TG("Invincible", f_god, "Rien ne te blesse."), TG("Vie infinie", f_life, "Tu prends les coups, mais ta vie remonte toujours."), TG("Pas de chute", f_norag, "Ton perso reste debout."),
    AC("Soin complet", a_heal, 0, "Vie au maximum tout de suite."), AC("Recharger l'armure", a_armor, 0, "Il faut déjà porter un gilet."),
    SEC("ENDURANCE"), TG("Endurance infinie", f_stam, "Sprinte sans t'arrêter."), TG("Focus infini", f_focus, "La jauge de focus reste pleine."), TG("Souffle infini", f_breath, "Reste sous l'eau autant que tu veux."),
    SEC("DÉPLACEMENT"), TG("Noclip", f_nc, "L2 vitesse, R2 pour quitter. Ton noclip, inchangé."), SL("Vitesse noclip", c_ncs, 1, 10, 1, "De 1 (lent) à 10 (très rapide)."), PG("Sauts et vitesse", PG_MOVE, "Super saut, sauts multiples, dash, planer."),
    TG("Rembobinage (L3)", f_rew, "Tiens L3 pour remonter ta route des 10 dernières secondes. Le noclip s'allume alors par le menu."), LI("Ralenti", c_slow, O_SLOW, "Vitesse de tout le jeu."),
    SEC("PRÉSENCE"), TG("Invisible", f_inv, "On ne te voit plus."), TG("Tout le monde t'ignore", f_ignore, "Passants et police ne réagissent plus."), PG("Champ de force", PG_FF, "Repousse ou détruit ce qui s'approche."),
    SEC("PERSO"), PG("Faim et soif", PG_HUNG, "Mange et bois, sinon tu perds de la vie."), PG("Corps", PG_BODY, "Sueur, propreté."), PG("Argent", PG_MONEY, "Liquide et banque."), PG("Jason et Lucia", PG_STAT, "Relation, profil, capacités."), PG("Mon double", PG_ECHO, "Éteint au départ. Un double refait tes 10 dernières secondes."),
    SEC("POSSESSION"), AC("Prendre son corps", a_poss, 0, "Regarde un passant ou un policier à pied. GTA ne sauvegarde plus tant que tu es dans son corps."), AC("Revenir dans mon corps", a_unposs, 0, "Automatique au-delà de 250 m, ou si tu ouvres la pause ou la carte.") };
static const mi I_BANC[] = { SEC("PRÈS D'UN BANC OU D'UN MURET"), AC("S'asseoir", a_banc, 0, "Approche-toi d'un banc ou d'un muret, puis croix."), AC("Sur le dossier", a_banc, 1, "Assis en haut, les pieds sur le banc."), AC("Se lever", a_banc, 2, ""),
    SEC("MANETTE, MENU FERMÉ"), IN("S'asseoir, puis dossier", HBK), IN("Se lever", HBL),
    SEC("RÉGLAGE ASSIS"), SL("Hauteur (cm)", c_bkh[0], -30, 30, 1, "Si tu flottes ou si tu rentres dans le banc."), SL("Recul (cm)", c_bkr[0], -30, 30, 1, ""),
    SEC("RÉGLAGE DOSSIER"), SL("Hauteur (cm)", c_bkh[1], -30, 30, 1, "Si tu flottes ou si tu rentres dans le banc."), SL("Recul (cm)", c_bkr[1], -30, 30, 1, "") };
static const mi I_ECHO[] = { SEC("MON DOUBLE"), TG("Mon double", f_ec, "Allumé, le menu note ta route des 10 dernières secondes."), AC("Faire venir un double", a_ec, 0, "Bouge, saute, tire, puis croix."), AC("Les faire partir", a_ecoff, 0, ""),
    SEC("RÉGLAGES"), SL("Combien au maximum", c_ecn, 1, 3, 1, "Au-delà, le plus ancien s'en va."), SL("Durée refaite (s)", c_ecs, 3, 10, 1, ""), LI("Il recommence", c_ecloop, O_ECL, ""), LI("Aspect", c_eclook, O_ECA, ""), TG("Il tire aussi", f_ecsh, "Aux mêmes endroits que toi, jamais sur toi."), TG("Lumière sous ses pieds", f_eclt, "Rouge, bleu, puis blanc.") };
static const mi I_MOVE[] = {
    SEC("SAUTS"), TG("Super saut", f_jump, "Saute très haut, sans te faire mal en retombant."), SL("Hauteur", c_jump, 1, 10, 1, "De 2 m à 40 m."), TG("Sauts multiples (carré)", f_multi, "En l'air, carré pour ressauter, 6 fois."), TG("Dash en l'air (rond)", f_dash, "Rond en l'air : file là où tu regardes."), TG("Planer (carré tenu)", f_wing, "Tiens carré en tombant. Regarde vers le bas pour accélérer."), TG("Atterrissage doux", f_heroland, "Freine la chute quand un saut spécial est actif."), TG("Ralenti pendant les sauts", f_slowjump, "Le temps ralentit quand tu es en l'air."),
    SEC("VITESSE"), TG("Super sprint", f_run, "Cours plus vite que les voitures."), LI("Vitesse", c_run, O_RUN, "Multiplie ta course."), TG("Nage rapide", f_swim, "Sprinte dans l'eau pour filer."),
    SEC("CIEL"), AC("Sauter de 700 m", a_skydive, 0, "Téléporte dans le ciel, puis chute libre."), AC("Bond vers le ciel", a_up, 30, "À pied ou en voiture."), AC("Tomber par terre", a_ragdoll, 0, "Pour rire.") };
static void a_toile(int v) { if (S.tl_req) *S.tl_req = v; }
static const mi I_BODY[] = { SEC("CORPS"), AC("Nettoyer le perso", a_clean, 0, "Sang, saleté, eau."), TG("Rester propre", f_propre, "Sang, saleté et eau partent tout seuls."), TG("Bloquer la sueur", f_sweat, "Garde la sueur au niveau choisi."), SL("Sueur (%)", c_sweat, 0, 100, 10, "0 = sec."), TG("Ivre", f_drunk, "Démarche et caméra qui tanguent."), SEC("LUMIÈRE"), TG("Aura lumineuse", f_aura, "Une lumière te suit."), LI("Couleur de l'aura", c_auracol, O_AURA, ""),
    SEC("TOILE"), SLF("Pose toile", c_toile, 0, 19, 1, a_toile, "Poses du plugin Toile. 0 = aucune. Tu peux les essayer ici.") };
static const mi I_FF[] = { SEC("CHAMP DE FORCE"), LI("Effet", c_ff, O_FF, "Pousser, exploser les voitures, ou les deux."), SL("Taille (m)", c_ffr, 4, 30, 1, "Distance autour de toi.") };
static const mi I_MONEY[] = { SEC("LIQUIDE"), LA("Ajouter du liquide", c_cash, O_CASH, a_cash, 0, "Gauche/droite pour le montant, croix pour valider."), LA("Retirer du liquide", c_cash, O_CASH, a_cash, 2, "Pas plus que ce que tu as."), SEC("BANQUE"), LA("Ajouter en banque", c_cash, O_CASH, a_cash, 1, "Gauche/droite pour le montant, croix pour valider."), LA("Retirer de la banque", c_cash, O_CASH, a_cash, 3, "Pas plus que le solde."), SEC("BLOQUER"), TG("Liquide bloqué", f_lockc, "Ce que tu dépenses en liquide revient. Ce que tu gagnes reste.") };
static const mi I_STAT[] = {
    SEC("RELATION"), LIF("Relation", c_rel, O_REL, a_rel, "Entre Jason et Lucia."), SLF("Points", c_relv, 0, 100, 5, a_relv, "De 0 à 100."),
    SEC("LUCIA"), LIF("Profil criminel", c_temp[0], O_TEMP, a_temp0, "Change le profil de Lucia."), AC("Réinitialiser le profil", a_treset, 0, "Remet le profil criminel de Lucia à son point de départ."), SLF("Vie max", c_st[0], 0, 100, 10, a_st0, ""), SLF("Endurance max", c_st[1], 0, 100, 10, a_st1, ""), SLF("Corps à corps max", c_st[2], 0, 100, 10, a_st2, ""), SLF("Focus max", c_st[3], 0, 100, 10, a_st3, ""), AC("Lucia : tout au maximum", a_stmax, 0, ""),
    SEC("JASON"), LIF("Profil criminel", c_temp[1], O_TEMP, a_temp1, "Change le profil de Jason."), AC("Réinitialiser le profil", a_treset, 1, "Remet le profil criminel de Jason à son point de départ."), SLF("Vie max", c_st[4], 0, 100, 10, a_st4, ""), SLF("Endurance max", c_st[5], 0, 100, 10, a_st5, ""), SLF("Corps à corps max", c_st[6], 0, 100, 10, a_st6, ""), SLF("Focus max", c_st[7], 0, 100, 10, a_st7, ""), AC("Jason : tout au maximum", a_stmax, 1, "") };
static const mi I_WANT[] = {
    SEC("EN DIRECT"), IN("Étoiles", w_l1), IN("Points", w_l2), IN("Police", w_l3),
    SEC("ÉTOILES"), LA("Mettre des étoiles", c_stars, O_STARS, a_wset, -1, "Gauche/droite puis croix."), AC("Effacer la recherche", a_wclear, 0, "Pour toi et ton partenaire."), AC("Oublier tenue et visage", a_wforget, 0, "La police ne sait plus à quoi tu ressembles."), TG("Bloquer les étoiles", f_wlock, "Garde le niveau actuel."), TG("Jamais recherché", f_wnever, "Zéro étoile, quoi que tu fasses."),
    SEC("POLICE"), TG("La police t'ignore", f_wpol, "Elle ne réagit plus à toi."), TG("Crimes sans étoiles", f_wcrime, "Tes crimes ne comptent plus."), LI("Difficulté", c_wdiff, O_DIFF, "Force de la police.") };
#include "ch_vraies.h"
static const mi I_VEH[] = {
    PG("Vraies voitures", PG_VREAL, "11 vrais modèles : BMW, Porsche, Ferrari..."), PG("Faire apparaître", PG_VSPAWN, "Les 327 véhicules du jeu."), PG("Conduite", PG_VDRIVE, "Nitro, saut, voiture volante, drift."), PG("Peinture", PG_VPAINT, "Couleurs, finitions, arc-en-ciel."), PG("Personnaliser", PG_CUST, "Toutes les pièces de ton véhicule."), PG("Maniabilité", PG_VHAND, "Moteur, freins, adhérence, hauteur."), PG("Look et sons", PG_VLOOK, "Phares, portes, sirène, saleté."),
    SEC("RÉPARER"), AC("Comme neuf", a_vfix, 1, "Moteur, carrosserie, pneus."), AC("Réparer le moteur", a_vfix, 0, ""), AC("Plein d'essence et batterie", a_vfuel, 0, ""), AC("Remettre droit", a_vup, 0, ""), AC("Laver", a_vwash, 0, ""),
    SEC("PROTECTION"), TG("Véhicule invincible", f_vgod, ""), TG("Pneus increvables", f_vtyre, ""), TG("Sans traceur (police)", f_vtrk, "Enlève le traceur des véhicules volés."), TG("Portes verrouillées", f_vlock, "Personne ne monte."), TG("Redresser tout seul", f_vflip, "Si tu finis sur le toit."), TG("Ouvrir les voitures fermées", f_vsteal, "Déverrouille celles qui t'entourent."),
    SEC("REMORQUES"), AC("Accrocher la remorque", a_tow, 1, "La plus proche, à 30 m au maximum. Gare-toi devant."), AC("Décrocher", a_tow, 0, ""), PGA("Faire apparaître une remorque", PG_VLIST, 22, "28 remorques. Coupe d'abord « Remplacer le précédent »."),
    PG("Destruction", PG_VBREAK, "Couper, crever, exploser.") };
static const mi I_VSPAWN[] = { SEC("CHOISIR"), PG("Liste par classe", PG_VCLS, "24 classes."), AC("Au hasard", a_vrand, 0, "Une voiture surprise."), SEC("RÉGLAGES"), TG("Apparaître dedans", c_inside, ""), TG("Remplacer le précédent", c_replace, "Évite d'encombrer la rue."), LI("Réglage à l'arrivée", c_max, O_MAXED, "Performances : pièces moteur au maximum. Style : pièces au hasard."), AC("Retirer le dernier", a_vdel, 0, "") };
static const mi I_VDRIVE[] = {
    SEC("PUISSANCE"), TG("Nitro (L3)", f_vnit, "Installe la nitro du jeu."), TG("Nitro infinie", f_vninf, ""), AC("Turbo", a_vboost, 0, "Coup d'accélérateur."), SL("Force du turbo", c_vboost, 10, 80, 5, "En m/s."), SLF("Vitesse max (+%)", c_vtop, 0, 300, 10, 0, "0 = d'origine."), SL("Limiteur (km/h)", c_vmax, 0, 300, 10, "0 = coupé."),
    SEC("FOLIES"), TG("Voiture volante", f_vfly, "R2 avance, L2 freine, la caméra donne la direction."), TG("Saut (L3)", f_vjump, ""), TG("Rouler sur l'eau", f_vwater, ""), TG("Collé à la route", f_vstick, "Ne décolle plus sur les bosses."), TG("Drift (R1 tenu)", f_vdrift, "Moins d'adhérence tant que tu tiens R1."), TG("Aimant à voitures", f_vmag, "Les voitures proches te suivent."), TG("Peinture arc-en-ciel", f_rainbow, ""),
    SEC("FIGURES"), AC("Vrille avant", a_vtrick, 0, ""), AC("Tonneau", a_vtrick, 1, ""), AC("360", a_vtrick, 2, ""), AC("Décoller", a_up, 18, ""),
    SEC("ROUTE"), AC("Pilote auto au marqueur", a_vdrive, 0, "Pose un marqueur sur la carte. Gâchette pour reprendre.") };
static const mi I_VLOOK[] = { SEC("LUMIÈRES"), LI("Phares", c_vlight, O_LIGHT, ""), LI("Clignotants", c_vblink, O_BLINK, ""), LI("Sirène", c_vsiren, O_SIREN, "Pour les véhicules qui en ont une."), TG("Alarme", f_valarm, ""), SEC("CARROSSERIE"), TG("Portes ouvertes", f_vdoor, ""), SLF("Saleté (%)", c_vdirt, 0, 100, 10, a_vdirt, ""), SEC("PIÈCES"), AC("Style au hasard", a_vcrand, 0, "Pièces et kits tirés au sort."), AC("Performances au maximum", a_vcmax, 0, "Moteur, freins, transmission, boost.") };
static mi I_VPAINT[] = { SEC("COULEUR"), LI("Zone", c_pzone, O_ZONE, "La partie à peindre."), SLF("Couleur", c_pcol, 0, 0, 1, a_pcol, "Rangées du noir au blanc, puis par teinte. Maintiens pour aller vite."), LIF("Finition", c_pfin, O_FIN, a_pfin, ""), SEC("ARC-EN-CIEL"), TG("Peinture arc-en-ciel", f_rainbow, "La couleur change toute seule."), SL("Vitesse", c_rspd, 1, 10, 1, "") };
static const mi I_VHAND[] = { SEC("RÉGLAGES TOUT PRÊTS"), AC("Course", a_hrace, 0, "Moteur, freins et adhérence."), AC("Drift", a_hdrift, 0, "Glisse et braquage."), AC("Remettre d'origine", a_hreset, 0, ""), SEC("À LA MAIN (%)"),
    SLF("Moteur", h_v[0], 10, 500, 10, a_hand, "100 = d'origine."), SLF("Freins", h_v[1], 10, 500, 10, a_hand, ""), SLF("Frein à main", h_v[2], 10, 500, 10, a_hand, ""), SLF("Adhérence", h_v[3], 30, 300, 10, a_hand, ""), SLF("Adhérence en glisse", h_v[4], 30, 300, 10, a_hand, ""), SLF("Masse", h_v[5], 25, 500, 25, a_hand, ""), SLF("Hauteur (cm)", h_v[6], -10, 40, 1, a_hand, "Négatif = plus bas."), SLF("Braquage", h_v[7], 20, 150, 10, a_hand, "") };
static const mi I_VBREAK[] = { SEC("TON VÉHICULE"), AC("Couper le moteur", a_vbreak, 0, ""), AC("Vider l'essence", a_vbreak, 1, ""), AC("Crever les pneus", a_vbreak, 2, ""), AC("Détruire la carrosserie", a_vbreak, 3, ""), AC("Exploser", a_vbreak, 4, "Descends avant !") };
static const mi I_WEAP[] = {
    PG("Donner une arme", PG_WCLS, "106 armes. Le jeu limite celles que tu portes : la nouvelle remplace une ancienne du même genre."), AC("Remplir mes places d'armes", a_wall, 0, "Donne des armes jusqu'à la limite du jeu. Sauvegarde avant : en début d'histoire, ça peut bloquer une mission."), PG("Balles spéciales", PG_WBUL, "Explosives, foudre, frappe aérienne."),
    SEC("MUNITIONS"), AC("Munitions au maximum", a_wammo, 0, "Pour toutes tes armes."), AC("Remplir le chargeur", a_wammo, 1, ""), AC("Poser l'arme au sol", a_wput, 0, "Celle que tu tiens."), TG("Munitions infinies", f_winf, ""), TG("Sans recharger", f_wnr, ""),
    SEC("TIR"), TG("Tue en une balle", f_w1, "Passants et véhicules."), TG("Tir rapide (R2)", f_wrap, ""), TG("Balles multipliées", f_wx10, "Dix balles par tir."), TG("Ralenti en visant (L2)", f_slowaim, "Arme en main, tout le jeu ralentit tant que tu tiens L2."), TG("Arme invisible", f_winvis, "") };
static const mi I_WBUL[] = { SEC("BALLES"), LI("Balles explosives", c_wexp, O_EXP, "29 types."), TG("Balles de foudre", f_wbolt, ""), TG("Frappe aérienne", f_wstrike, "Chaque tir appelle 6 obus."), SEC("ARMES FOLLES"), TG("Pistolet téléporteur", f_wtp, "Tu apparais là où tu tires."), TG("Tirer des véhicules", f_wcar, ""), LI("Véhicules tirés", c_wcar, O_WCAR, ""), TG("Pistolet anti-gravité", f_wgrav, "La cible s'envole."), TG("Pistolet qui repousse", f_wpush, "La cible part au loin."), TG("Pistolet qui fige", f_wfreeze, "La cible ne bouge plus.") };
static const mi I_TP[] = {
    AC("Au marqueur", a_tp_wp, 0, "Le point posé sur ta carte."), AC("À l'objectif", a_tp_obj, 0, "La mission en cours."), PG("Lieux", PG_PCLS, "1 550 lieux, 48 catégories."), PG("Secrets", PG_SCLS, "566 cartes, épaves, statues, points de vue."),
    SEC("VÉHICULES"), LA("Véhicule proche", c_seat, O_SEAT, a_near, 0, "Croix pour monter dedans."), LI("Type cherché", c_near, O_NEAR, ""), SL("Pas avant (m)", c_nmin, 0, 500, 10, "Ignore ceux qui sont trop près."), LA("Dernier véhicule", c_seat, O_SEAT, a_lastv, 0, ""), AC("Faire venir mon véhicule", a_bring, 0, ""), PG("Véhicules perso", PG_PV, "Ceux que tu possèdes, affichés sur la carte."),
    SEC("SE DÉPLACER"), AC("Avancer", a_fwd, 0, "Tout droit, à la distance choisie."), SL("Distance (m)", c_fwd, 5, 500, 5, ""), AC("Monter dans le ciel", a_sky, 0, ""), SEC("POSITION"), AC("Garder cette position", a_save, 0, ""), AC("Y retourner", a_back, 0, "") };
static const mi I_WORLD[] = { PG("Scènes", PG_SCENE, "Change toute l'ambiance en un bouton."), PG("Météo", PG_WX, "Ciel, vent, nuages."), PG("Heure", PG_TIME, "Régler, figer, accélérer."), PG("Eau", PG_WATER, "Couleur, vagues, montée des eaux."), PG("Image", PG_FXP, "377 effets d'écran."), PG("Rues", PG_STREET, "Circulation et passants."), PG("Traits et cadres", PG_ESP, "Repère les passants autour de toi."), PG("Chaos", PG_CHAOS, "Émeutes, météores, trou noir.") };
static const mi I_SCENE[] = { SEC("AMBIANCES"), AC("Nuit de Paris", a_scene, 1, "Nuit, lumières qui dansent autour de toi, eau turquoise."), AC("Fin du monde", a_scene, 2, "Ouragan, météores, foudre, mer rouge, émeute."), AC("Hors du temps", a_scene, 3, "Tout ralentit, encore plus quand tu sautes ou vises."), AC("Fantôme", a_scene, 4, "Invisible, rapide, ignoré de tous."), AC("Intouchable", a_scene, 5, "Invincible, vol plané, champ de force."), AC("Apesanteur", a_scene, 6, "Voitures et passants flottent."), AC("Dernier humain", a_scene, 7, "Rues vides, brume du matin."), AC("La purge", a_scene, 8, "Minuit, tout le monde armé."), SEC("FIN"), AC("Tout arrêter", a_scene, 0, "Retour au jeu normal.") };
static const mi I_WX[] = { SEC("CIEL"), AC("Météo du jeu", a_wxnat, 0, ""), TG("Garder la météo choisie", f_wxhold, ""), LI("Vent et vagues", c_wind, O_WIND, ""), LI("Nuages", c_cloud, O_CLD, ""), SEC("CHOISIR"), AC("Ensoleillé", a_wx, 0, ""), AC("Dégagé", a_wx, 1, ""), AC("Nuages", a_wx, 2, ""), AC("Couvert", a_wx, 3, ""), AC("Très couvert", a_wx, 4, ""), AC("Brumeux", a_wx, 5, ""), AC("Brouillard", a_wx, 6, ""), AC("Bruine", a_wx, 7, ""), AC("Averse", a_wx, 8, ""), AC("Pluie", a_wx, 9, ""), AC("Tonnerre", a_wx, 10, ""), AC("Orage", a_wx, 11, ""), AC("Ouragan", a_wx, 12, ""), AC("Tempête de sable", a_wx, 13, "") };
static const mi I_TIME[] = { SEC("RÉGLER"), SLF("Heure", c_th, 0, 23, 1, a_tmset, ""), SLF("Minute", c_tm, 0, 59, 1, a_tmset, ""), AC("+1 heure", a_hour, 1, ""), AC("-1 heure", a_hour, -1, ""), TG("Figer l'heure", f_tfreeze, ""), LIF("Vitesse du temps", c_clk, O_CLK, a_clk, ""), TG("Heure de la console", f_tsync, "Le jeu suit l'heure réelle."), SL("Fuseau (h)", c_tz, -11, 14, 1, "France : 1 en hiver, 2 en été."),
    SEC("MOMENTS"), AC("Minuit", a_time, 0, ""), AC("Aube (5 h)", a_time, 500, ""), AC("Matin (8 h)", a_time, 800, ""), AC("Midi", a_time, 1200, ""), AC("Après-midi (16 h)", a_time, 1600, ""), AC("Coucher (19 h)", a_time, 1900, ""), AC("Nuit (22 h)", a_time, 2200, "") };
static const mi I_WATER[] = { SEC("EAU"), LI("Couleur", c_water, O_WATER, ""), SL("Hauteur des vagues", c_wave, 0, 2000, 5, "0 = comme le jeu."), SL("Niveau de la mer (m)", c_flood, -1000, 300, 1, "Plus haut : la ville est inondée. Plus bas : la mer se vide. 0 = normal."), AC("Vider la mer", a_sea, -1000, "Tout le fond apparaît."), AC("Mer normale", a_sea, 0, "") };
static const mi I_FXP[] = { AC("Image normale", a_fxoff, 0, "Retire l'effet."), TG("Vision nocturne", f_nv, ""), PG("Effets d'écran", PG_FXL, "196 effets."), PGA("Caméra et couleurs", PG_FXL, 1, "173 effets."), PGA("Brouillard et brume", PG_FXL, 2, "8 effets.") };
static const mi I_STREET[] = { SEC("FOULE"), SL("Circulation (%)", c_dens, 0, 100, 10, "100 = normal."), SL("Passants (%)", c_pdens, 0, 100, 10, "100 = normal."), AC("Remplir les rues", a_fill, 0, ""), TG("Ville fantôme", f_ghost, "Plus personne."), TG("Circulation figée", f_tfreezeveh, ""), TG("Panne générale", f_emp, "Coupe les moteurs autour de toi."), AC("Nettoyer la zone", a_clear, 0, "60 m autour de toi."), TG("Arrêt du temps", f_tstop, "Tout se fige, sauf toi.") };
static const mi I_CHAOS[] = { SEC("PASSANTS"), LI("Chaos", c_chaos, O_CHAOS, "Émeute : entre eux. Agressif : contre toi. Purge : les deux."), AC("Armer tout le monde", a_armn, 0, "60 m autour de toi."), SEC("CIEL"), AC("Foudre où tu vises", a_bolt, 0, ""), TG("Orage électrique", f_storm, ""), TG("Pluie de météores", f_meteor, ""), AC("Frappe aérienne", a_strike, 0, "Là où tu vises."), AC("Méga explosion", a_nuke, 0, "Vise loin, très loin."),
    SEC("GRAVITÉ"), TG("Trou noir", f_hole, "Aspire voitures et passants devant toi."), TG("Sans gravité", f_nograv, "Tout flotte autour de toi."), TG("Voitures qui rebondissent", f_bounce, ""), TG("Tremblement de terre", f_quake, ""), AC("Tout envoyer en l'air", a_launch, 0, ""), AC("Exploser les voitures", a_blowall, 0, "14 au maximum, 90 m autour."), SEC("FÊTE"), TG("Lumières de boîte", f_disco, "Des lampes tournent autour de toi.") };
static const mi I_LOOK[] = { SEC("VRAIES SAPES"), PG("Vraies sapes", PG_SAPE, "Survêts fermés complets, prêts à mettre."), SEC("PERSONNAGE"), PG("Changer de personnage", PG_MCLS, "1 664 modèles, animaux compris."), AC("Redevenir mon perso", a_hero, 0, "Jason ou Lucia, comme avant."), SEC("TENUE"), PG("Tenues", PG_OUTF, "Toutes les tenues de ce modèle."), AC("Tenue au hasard", a_ofrand, 0, ""), SEC("PIÈCE PAR PIÈCE"), PG("Garde-robe", PG_WDG, "Vêtements, coiffure, maquillage, bijoux, tatouages : tout le jeu."), PG("Façons de porter", PG_WDV, "Capuche mise ou baissée, chemise rentrée ou sortie..."), PG("Forme du corps", PG_BS, "Morphologie, muscles, poids.") };
static const mi I_LEO[] = { SEC("À ESSAYER"), PG("Zombies", PG_ZOMB, "Ils arrivent de partout."), PG("Faim et soif", PG_HUNG, "Avec tes jauges à l'écran."), LUA_ROW AC("Accrocher la remorque", a_tow, 1, "La plus proche, à 30 m au maximum."), AC("Décrocher", a_tow, 0, ""), AC("Poser l'arme au sol", a_wput, 0, "Celle que tu tiens."), SEC("TOUT LE RESTE"), PG("Gardes, ennemis, animaux", PG_GUARD, "Fais venir qui tu veux."), PG("Sauts, dash, vol plané", PG_MOVE, ""), PG("Conduite folle", PG_VDRIVE, "Drift, figures, pilote auto."), PG("Balles spéciales", PG_WBUL, ""), PG("Rues", PG_STREET, "Densité, arrêt du temps."), PG("Chaos", PG_CHAOS, "Météores, trou noir, séisme."), SEC("VÉHICULE") };
#ifdef KRM_HSUI          /* page a photos, coupee depuis la version 11 (plantages) */
static void a_hsui(int a) { if (!S.ui_open) { bad("Pas disponible"); return; } S.open = 0; S.ui_open(a); }
#define HSUI_ROWS AC("Interface comme sur PC", a_hsui, 0, "Avec les photos. Menu fermé : les deux sticks enfoncés une seconde."), AC("App du téléphone", a_hsui, 1, "Téléphone en main : pavé tactile."),
#else
#define HSUI_ROWS
#endif
static const mi I_SHOP[] = { SEC("MAISONS (HOMESTEAD)"), HSUI_ROWS PG("Maisons à acheter", PG_HOMES, "13 maisons. Achète, vas-y, revends.") };
static const mi I_GUARD[] = { SEC("GARDES DU CORPS"), AC("Appeler des gardes", a_guard, PM_GUARD, "Ils te suivent et te défendent."), SL("Combien", c_gn, 1, 12, 1, "Six au maximum suivent bien à pied, les autres défendent sur place."), PGA("Leur apparence", PG_MCLS, 1, "Choisis un modèle."), TG("Apparence au hasard", f_grand, "Un visage différent pour chacun."), LI("Leur arme", c_gwp, O_GWP, ""), TG("Gardes invincibles", f_ggod, ""), AC("Les faire venir ici", a_gcall, 0, ""), AC("Monter dans ma voiture", a_gcar, 0, ""), SEC("AUTRES"), PGA("Faire venir un animal", PG_MCLS, 2, "Chiens, chats, oiseaux, reptiles..."), AC("Ennemis armés", a_guard, PM_FOE, "Un gang vient pour toi."), SL("Combien d'ennemis", c_foes, 1, 8, 1, ""), AC("Renvoyer le dernier arrivé", a_gdel1, 0, ""), AC("Tous les renvoyer", a_gdel, 0, "Gardes, ennemis et animaux.") };
static const mi I_ZOMB[] = { SEC("ZOMBIES"), TG("Invasion de zombies", f_zomb, "Ils apparaissent autour de toi et t'attaquent."), SL("Combien", c_zn, 2, 40, 2, "En même temps autour de toi."), LI("Arrivée", c_zspd, O_ZSPD, ""), LI("Difficulté", c_zdif, O_ZDIF, "Facile : ils marchent. Difficile : ils courent et encaissent."), AC("Les faire disparaître", a_zkill, 0, "Arrête l'invasion."), SEC("AMBIANCE"), AC("Rues vides, brume", a_scene, 7, "La scène « Dernier humain »."), AC("Retour au jeu normal", a_scene, 0, "") };
static const mi I_HUNG[] = { SEC("FAIM ET SOIF"), TG("Faim et soif", f_hung, "Mange et bois dans le jeu pour remplir tes jauges."), TG("Jauges à l'écran", f_hbars, ""), LI("Place des jauges", c_hpos, O_HPOS, ""), AC("Tout remplir", a_hfill, 0, ""), SEC("RÉGLAGES"), SL("Faim complète en (min)", c_hmin, 5, 240, 5, "Temps pour vider la jauge."), SL("Soif complète en (min)", c_tmin, 5, 240, 5, ""), SL("Un repas remplit (%)", c_hfood, 10, 100, 10, ""), SL("Une boisson remplit (%)", c_hdrink, 10, 100, 10, ""), SL("Alerte sous (%)", c_hwarn, 5, 50, 5, ""), SL("Vie perdue par seconde (%)", c_hdmg, 0, 10, 1, "Quand une jauge est vide. Double si les deux le sont. 0 = aucune.") };
_Static_assert(NEL(O_THEME) == N_THEME && NEL(O_HEAD) == 4, "reglages gardes");
static const mi I_SET[] = { PG("Favoris", PG_FAV, "Carré sur une ligne pour l'ajouter."), SEC("APPARENCE"), LI("Couleurs", c_theme, O_THEME, ""), LI("En-tête", c_head, O_HEAD, "La vidéo du Parc en haut du menu. Alterner : une autre à chaque ouverture."), LI("Pluie dans le bandeau", c_rain, O_RAIN, ""), TG("En-tête animé", c_film, "La vidéo en haut du menu. À couper si le jeu perd des images."), TG("Sons du menu", c_sound, ""), SEC("IMAGE"), TG("Images LPZ avec le menu", c_fgkeep, "Plus fluide menu ouvert. À couper si le menu clignote."), TG("Mode 60 images/s", f_fps, "Sans LPZ Framegen seulement : LPZ double déjà les images."), LUA_ROW PG("Aide manette", PG_HELP, ""), PG("Page d'essais", PG_TEST, "Notifications, sons, polices, icônes, textures."), PG("Crédits", PG_CRED, "Ceux qui ont rendu ce menu possible.") };
static const mi I_ESP[] = { SEC("TRAITS ET CADRES"), TG("Repérer les passants", f_esp, "Trait et cadre sur chaque passant, même derrière un mur."),
    SEC("AFFICHER"), TG("Traits", f_espl, "De ton écran jusqu'au passant."), TG("Cadres", f_espb, "Autour du corps."), TG("Barre de vie", f_esph, "À gauche du cadre, rouge quand il est presque mort."),
    SEC("RÉGLAGES"), LI("Couleur", c_espc, O_ESPC, "Près : moins de 25 m."), LI("Départ des traits", c_espo, O_ESPO, ""), SL("Distance (m)", c_espr, 20, 300, 10, "Au-delà, rien."), SL("Combien au maximum", c_espn, 5, 40, 5, "Les plus proches d'abord."), SL("Épaisseur", c_espw, 1, 6, 1, "En points d'écran."),
    TG("Animaux aussi", f_espa, ""), TG("Morts aussi", f_espd, "") };
static const mi I_TEST[] = { SEC("NOTIFICATIONS"), AC("Aide, en haut à gauche", nf_do, 0, "Avec des couleurs et des touches."), AC("Aide, 10 secondes", nf_do, 1, ""), AC("Fil du jeu", nf_do, 2, "Une ligne de texte."), AC("Grande notification", nf_do, 3, "Titre et deuxième ligne."), AC("Notification fine", nf_do, 4, ""), AC("Notification spéciale", nf_do, 5, ""),
    AC("Message au milieu", nf_do, 6, "6 secondes."), AC("Bannière de mise à jour", nf_do, 7, "6 secondes."), AC("Objectif, en bas", nf_do, 8, ""), AC("Effacer aide et objectif", nf_do, 9, ""),
    SEC("LISTES DU JEU"), PG("Sons", PG_TSND, "68 sons."), PG("Polices", PG_TFNT, "30 polices, dans le texte d'aide."), PG("Icônes", PG_TICO, "1 555 icônes de la carte."), PG("Textures", PG_TTEX, "887 images, 49 dossiers.") };
static const mi I_TICO[] = { SEC("ICÔNES DE LA CARTE"), SL("Planche", c_ico, 1, (NEL(D_TICO) + ICO_PP - 1) / ICO_PP, 1, "40 icônes par planche, à gauche de l'écran.") };
static void a_tdir(int v);
static mi I_TTEX[] = { SEC("TEXTURES DU JEU"), LIF("Dossier", c_tdir, O_TDIR, a_tdir, "Le jeu le charge, puis il s'affiche à gauche."), SL("Planche", c_tsh, 1, 1, 1, "20 images par planche.") };
static void a_tdir(int v) { (void)v; c_tsh = 1; I_TTEX[2].mx = tex_pages(c_tdir); }
static const char H1[] = "L1 + Droite", H2[] = "L1 / R1", H3[] = "Carré", H4[] = "Rond", H5[] = "L3", H6[] = "L3 tenu 1,5 s";
static const mi I_HELP[] = { SEC("MANETTE"), IN("Ouvrir, fermer", H1), IN("Catégories", H2), IN("Ajouter aux favoris", H3), IN("Arrêter la danse, menu fermé", H4), IN("S'asseoir sur un banc", HBK), IN("Noclip", H6), IN("Nitro, saut, rembobinage", H5) };
/* credits (Krimo 2026-12-22) : nom, role, detail. Sources des noms : CREDITS_champion.md */
#define CR(nom, role, h) { T_INFO, 0, 0, nom, .o = (const char *const *)(role), .help = h }
static const char C1[] = "Menu CHAMPION", C2[] = "Leonida", C3[] = "Équipe Leonida", C4[] = "Rent Mod", C5[] = "Homestead", C6[] = "Émotes", C7[] = "VISE", C8[] = "Natives", C9[] = "LPZ Framegen", C10[] = "SDK PS5", C11[] = "Lua 5.4", C12[] = "Police Inter", C14[] = "SDK Leonida", C15[] = "Police Anton", C16[] = "Police Selawik";
/* dates : notes et fichiers de Krimo (gta6-ps5-mods.md, reverse-tables-natives.md, homestead-port-ps5.md) */
static const char D1[] = "29 nov. 2026", D2[] = "30 nov. 2026", D3[] = "5 déc. 2026", D4[] = "7 déc. 2026", D5[] = "17 déc. 2026", D6[] = "18 déc. 2026", D7[] = "22 déc. 2026";
static const mi I_CRED[] = { SEC("LE MENU"), CR("Krimo", C1, "rimka_06510. L'idée, les choix, les tests et les portages sur PS5."),
    SEC("TRAVAIL DE KRIMO"), CR("Noclip caméra", D1, "Voler là où tu regardes. Écrit et réglé par Krimo."), CR("Joueur invincible", D1, "Fonction du jeu trouvée par Krimo sur PS5."), CR("Rembobinage", D2, "Remonter sa route des dernières secondes."), CR("Arrêt du temps", D2, "Les passants se figent, pas toi."), CR("Trou noir", D2, "Il attire tout ce qui est autour de toi."),
    CR("Menu dessiné à part", D3, "Dans l'image du jeu, sans passer par le menu de Leonida."), CR("Lancement tout seul", D4, "Le menu part avec le jeu, à côté de LPZ Framegen."), CR("Danses sur PS5", D5, "Les danses de VI Emotes adaptées à la PS5, leur musique, et les passants qui dansent avec toi."), CR("Carte des natives PS5", D6, "6 829 fonctions du jeu retrouvées sur PS5. Les noms viennent de ragetools."), CR("Homestead sur PS5", D6, "Portage du mod PC de seven."), CR("Rent Mod sur PS5", D7, "Portage du mod PC d'extralifemike."), CR("Mon double", D7, "Il refait tes dernières secondes. Tiens Gauche, menu fermé."),
    SEC("LEONIDA"), CR("AlexZero", C2, "Créateur de Leonida et du menu d'origine. Merci pour tout ce que ce menu lui doit."), CR("GoodFeelings", C3, "L'équipe autour de Leonida."), CR("xS3Cx", C14, "Son SDK a donné l'idée des plugins Lua."),
    SEC("FONCTIONS VENUES DU PC"), CR("extralifemike", C4, "Acheter des commerces et toucher les loyers. L'écran du téléphone vient aussi de là."), CR("seven (svnvs)", C5, "Acheter et revendre des maisons, avec ses photos et son dessin."), CR("skicarver522", C6, "VI Emotes : la roue et les 118 danses."), CR("letilav0", C7, "La méthode pour lire et payer avec la banque, et pour afficher des photos."), CR("ragetools", C8, "vi-natives : les noms des fonctions du jeu."),
    SEC("CONSOLE ET OUTILS"), CR("Lilpez", C9, "Les images en plus, et l'affichage du menu."), CR("John Törnblom", C10, "ps5-payload-sdk, pour fabriquer le menu."), CR("PUC-Rio", C11, "Lua.org. Le moteur des plugins."), CR("Rasmus Andersson", C12, "Les lettres que tu lis."), CR("Vernon Adams", C15, "Les titres de la page Homestead."), CR("Microsoft", C16, "Les textes de la page Homestead.") };
#define D(t, a) { t, a, NEL(a), -1 }
const pagedef PAGES[PG_N] = {
    [PG_FAV] = { "Favoris" }, [PG_SELF] = D("Joueur", I_SELF), [PG_WANT] = D("Recherche", I_WANT), [PG_VEH] = D("Véhicule", I_VEH), [PG_WEAP] = D("Armes", I_WEAP), [PG_TP] = D("Téléport", I_TP), [PG_WORLD] = D("Monde", I_WORLD), [PG_LOOK] = D("Tenues", I_LOOK),
    [PG_ESP] = D("", I_ESP), [PG_TEST] = D("", I_TEST), [PG_TICO] = D("", I_TICO), [PG_TTEX] = D("", I_TTEX), [PG_VREAL] = D("", I_VREAL), [PG_BANC] = D("", I_BANC),
    [PG_LEO] = { "Folies", I_LEO, NEL(I_LEO), 1 }, [PG_SHOP] = { "Immobilier", I_SHOP, NEL(I_SHOP), 2 }, [PG_SET] = D("Réglages", I_SET), [PG_MOVE] = D("", I_MOVE), [PG_BODY] = D("", I_BODY), [PG_STAT] = D("", I_STAT), [PG_FF] = D("", I_FF), [PG_VSPAWN] = D("", I_VSPAWN), [PG_VDRIVE] = D("", I_VDRIVE), [PG_VLOOK] = D("", I_VLOOK), [PG_VPAINT] = D("", I_VPAINT),
    [PG_VHAND] = D("", I_VHAND), [PG_VBREAK] = D("", I_VBREAK), [PG_WBUL] = D("", I_WBUL), [PG_WX] = D("", I_WX), [PG_TIME] = D("", I_TIME), [PG_WATER] = D("", I_WATER), [PG_FXP] = D("", I_FXP), [PG_STREET] = D("", I_STREET), [PG_CHAOS] = D("", I_CHAOS), [PG_SCENE] = D("", I_SCENE), [PG_GUARD] = D("", I_GUARD), [PG_MONEY] = D("", I_MONEY), [PG_HELP] = D("", I_HELP), [PG_ZOMB] = D("", I_ZOMB), [PG_HUNG] = D("", I_HUNG), [PG_CRED] = D("", I_CRED), [PG_ECHO] = D("", I_ECHO) };
const i16 CATPAGE[NCAT] = { PG_SELF, PG_WANT, PG_VEH, PG_WEAP, PG_TP, PG_WORLD, PG_LOOK, PG_LEO, PG_SHOP, PG_SET };
const char *const CATNAME[NCAT] = { "Joueur", "Recherche", "Véhicule", "Armes", "Téléport", "Monde", "Tenues", "Folies", "Immobilier", "Réglages" };
static const u8 CATICON[NCAT] = { KI2_SELF, KI2_STAR, KI2_CAR, KI2_GUN, KI2_PIN, KI2_WORLD, KI2_SHIRT, KI2_BOLT, KI2_HOME, KI2_GEAR };

/* ---- emotes et maisons (fonctions du runtime) ---- */
static void money_str(char *b, int n, int v) { char t[16]; int k = 0, j = 0; do { t[k++] = (char)('0' + v % 10); v /= 10; } while (v && k < 12); while (k && j < n - 4) { b[j++] = t[--k]; if (k && k % 3 == 0) b[j++] = ' '; } b[j++] = ' '; b[j++] = '$'; b[j] = 0; }
static int hs_wait, hs_sell = -1; static u64 hs_sell_t;
/* « Y aller » : teleport du menu (charge la zone, cherche le sol), maison achetee ou non. « Vendre » : deux fois croix, la vente ne rembourse rien. */
static void home_sleep(int i)     /* +8 h (la date suit), vie au maximum, puis sauvegarde automatique du jeu */
{
    static u64 t; int pr = 0, own = 0; S.hs_get(i, &pr, &own); const float *p = S.hs_pos ? S.hs_pos(i) : 0;
    if (!own) { bad("Elle n'est pas à toi"); return; } if (!p || dist((V3){ p[0], p[1], p[2] }, MP) > 40.f) { bad("Rentre d'abord dans cette maison"); return; }
    if (ps_on) { bad("Reprends d'abord ton corps"); return; } if (drv()) { bad("Descends d'abord du véhicule"); return; } if (g_now < t) { bad("Tu viens de dormir"); return; }
    t = g_now + 30000000; f_tsync = 0; tm_h = -1; NC(0x6f148f0ull, 8, 0, 0); a_heal(9); good(NB(0x70c63d0ull) ? "Bien dormi : 8 heures de plus, partie sauvegardée" : "Bien dormi : 8 heures de plus");
}
static void home_do(int i, int what)
{
    if (!S.hs_do) { bad("Pas disponible"); return; }
    if (what == 2 && S.hs_pos) { const float *p = S.hs_pos(i); if (!p) return; if (tp.st) { bad("Téléport en cours..."); return; } tp_go((V3){ p[0], p[1], p[2] + 1.f }, head_of(efwd(MEe)), 0, p[2] + 2.f); say("En route vers la maison"); return; }
    if (what == 4) { home_sleep(i); return; }
    if (what == 3) { int pr = 0, own = 0; S.hs_get(i, &pr, &own); if (own && (hs_sell != i || g_now > hs_sell_t)) { hs_sell = i; hs_sell_t = g_now + 4000000; snd(6); say("Encore croix pour vendre, sans remboursement"); return; } }
    hs_sell = -1; S.hs_do(i, what); hs_wait = 120;
}
static void home_note(void)       /* reponse de Homestead -> message du menu */
{
    static const struct { const char *a, *b; int ok; } M[] = { { "achetee", "Maison achetée", 1 }, { "deja", "Elle est déjà à toi", 0 }, { "argent manquant", "Pas assez d'argent", 0 }, { "achat refuse", "Achat refusé par le jeu", 0 }, { "vendue", "Maison vendue", 1 }, { "pas a toi", "Elle n'est pas à toi", 0 }, { "achete d", "Achète-la d'abord", 0 } };
    if (hs_wait <= 0 || !S.hs_note) return; const char *n = S.hs_note(); if (!n || !n[0]) { hs_wait--; return; } hs_wait = 0;
    while (*n && *n != '-') n++; if (*n) n += 2;
    for (int i = 0; i < NEL(M); i++) { int k = 0; while (M[i].a[k] && M[i].a[k] == n[k]) k++; if (!M[i].a[k]) { if (M[i].ok) good(M[i].b); else bad(M[i].b); return; } }
    good("Te voilà devant la maison");
}

#include "ch_lua.h"

/* ---- pages calculees ---- */
static int no_fav(int pg) { return pg == PG_LUA || pg == PG_OUTF || pg == PG_CUST || (pg >= PG_WDS && pg < PG_EMO); }
static void nm(char *buf, u32 t, u32 h, const char *def) { if (g_novis) return; if (t) { scpy(buf, 72, DT(t)); return; } const char *s = gtext(h); scpy(buf, 72, s ? s : def); }
static void w_do(int pg, int arg, int i, int dir);
/* arg de PG_WDL : categorie | genre << 12 | tranche + 1 << 16. > 0 : pieces depuis *f ; < 0 : nombre de tranches ; 0 : vide */
static int wd_range(int arg, int *f)
{
    int s = arg >> 12 & 3, k = arg >> 16; *f = 0; if (wl_cat != (arg & 0xfff) || s > 2) return 0; int n = wl_c[s]; *f = wl_f[s];
    if (!k) return n > WD_PG ? -((n + WD_PG - 1) / WD_PG) : n;
    k = (k - 1) * WD_PG; if (k >= n) return 0; *f += k; return n - k > WD_PG ? WD_PG : n - k;
}
/* vraies sapes. pieces : { piece, variante (0 = normale), nom }. tenues : pieces mises d'un coup (une par categorie ; numero repete = rien de plus). Ajouter une ligne suffit */
static const struct { u32 h, v; const char *n; } D_SAPE[] = {
    { 0xc7192c60u, 0x668eb5c3u, "Veste survêt zippée, marine" }, { 0xf2038834u, 0, "Bas de survêt marine" },
    { 0xcb5314acu, 0x9ed83011u, "Pull à capuche blanc" }, { 0xe25e5d92u, 0, "Bas de survêt blanc" },
    { 0x6fd3c25eu, 0, "Requins TN" }, { 0xb825f7b9u, 0x1465a09bu, "Casquette Tn à l'envers" }, { 0x40950ac3u, 0, "Short de survêt marine" },
    { 0xf808ca61u, 0, "Requins TN à scratchs" }, { 0x50f04c46u, 0x1465a09bu, "Casquette noire et blanche à l'envers" },
    { 0xce72ae4bu, 0x5c65b9f9u, "Débardeur marine rentré" }, { 0x1cd3f55fu, 0, "Chaussettes Nike blanches" } };
static const struct { const char *n; u8 p[6]; } D_TENUE[] = { { "Survêt marine, complet", { 0, 1, 4, 5, 9, 10 } }, { "Marine en short, chaussettes hautes", { 0, 6, 4, 5, 9, 10 } }, { "Blanc à capuche, complet", { 2, 3, 7, 5, 10, 10 } } };
#define NTEN ((int)NEL(D_TENUE))
/* hauts retires quand une tenue fermee est mise : t-shirts, base, debardeurs, chemises, sweats, capuches, vestes, manteaux, gilets, costumes, corps entier ; puis pantalons et shorts, chaussures et bottes, qui ne se remplacent pas entre eux */
static const u32 D_HAUT[] = { 0xb7174333u, 0x34596ce1u, 0x3f50f104u, 0x1b3e549cu, 0x690ffee0u, 0x70d4be6au, 0xb82d0dbau, 0xe06d30ceu, 0x485ee834u, 0xac641c9au, 0x596dbab8u, 0xac82ad6bu, 0x1d4c528au, 0x917311a8u, 0xd7c6baddu, 0x777ec6efu };
static u32 sp_cat(u32 h) { u8 *d = wd_def(h); return d ? *(u32 *)(d + 0x18) : 0; }
/* 1 = h est un haut a retirer pour la tenue t */
static int sp_trop(int t, u32 h)
{
    u32 c = sp_cat(h); int k = 0; for (; k < NEL(D_HAUT); k++) if (D_HAUT[k] == c) break; if (!c || k == NEL(D_HAUT)) return 0;
    for (k = 0; k < 6; k++) if (sp_cat(D_SAPE[D_TENUE[t].p[k]].h) == c) return 0;     /* meme categorie : la pose le remplace deja */
    return 1;
}
/* pieces peintes en vraies couleurs (26/12) : comme les requins F808CA61, la fiche dit « sans teinte » (palette fcef23e3) et donne sa propre image.
 * Image prise a une piece que personne ne porte, repeinte dans ttdb_peds_2_3. Rien n'est ecrit si la fiche n'est pas exactement celle attendue. */
#define SP_NU 0xfcef23e3u
#define NPE 5
#define ST13 { 0x44e21c90u, 0x209251c0u, 0x1e2f0834u, 0x6fa34840u, 0x79235e4au, 0xc90f7944u, 0xb8ccc339u, 0x808aafb5u, 0x3d26f8c9u, 0x50b5fafeu, 0xe2739e7bu, 0xc895831du, 0xb93ce448u }
static const struct { u32 h, par, lay; u64 img; u32 st[13]; int n; u32 th, tv; } D_PEINT[NPE] = {      /* th : piece mise un instant a la place, pour que le jeu recharge */
    { 0xc7192c60u, 0xea96a76du, 0, 0, { 0 }, 0, 0xc7192c60u, 1 },
    { 0xf2038834u, 0x555a7174u, 0x90627b3bu, 0x43c1bfcbeefc5ec2ull, { 0x44e21c90u, 0xdaff4881u }, 2, 0xe25e5d92u, 0x44e21c90u },
    { 0xb825f7b9u, 0x269b67a5u, 0x673c98d4u, 0x092bda94d92cd58eull, { 0x44e21c90u, 0x1465a09bu, 0xe8cddf6bu }, 3, 0x50f04c46u, 0x1465a09bu },
    { 0x6fd3c25eu, 0x33434154u, 0xabefbadfu, 0x42174d3092c4e66eull, ST13, 13, 0xf808ca61u, 0x44e21c90u },
    { 0x1cd3f55fu, 0x73a5cda2u, 0x3479a1cdu, 0xdbe25ba1fbc3651aull, { 0x44e21c90u, 0x209251c0u, 0x79235e4au, 0x808aafb5u, 0x6fa34840u, 0xb8ccc339u, 0x50b5fafeu, 0xc895831du }, 8, 0x1cd3f55fu, 1 } };
#define SP_TOUT ((1 << NPE) - 1)
/* veste : image 2048 (crocodile brode, 27/12) sur etat ferme seulement ; autres etats herites. l'image 1024 repeinte reste en secours */
static u8 sp_vs[3][0xb8] __attribute__((aligned(16)));
#define SP_V2K 0xa3a8290665ff45daull
static u8 sp_st[26][0xb8] __attribute__((aligned(16))); static int sp_ok, sp_suite, sp_remis, sp_fin, sp_bas;
/* preuve dans le journal du chargeur, par le meme canal que les actions du menu : « menu : page P arg A ligne L ». page 200 + piece : bits vus ; 210 + piece : etat final relu ; 218 chaussettes et requins ; 219 matiere du bas */
static u32 sp_dq[24]; static int sp_dn, sp_dw;
static void sp_dit(int pg, u32 a, u32 l) { if (sp_dn < NEL(sp_dq)) sp_dq[sp_dn++] = (u32)(pg & 255) << 16 | (a & 255) << 8 | (l & 255); }
/* matiere du bas : sans autocollant il sortait brillant comme du cuir (retour du 26/12). reglages a essayer en direct */
static int sp_mat; static const char *const O_MAT[4] = { "Matière du bas : comme la veste", "Matière du bas : survêt mat 1", "Matière du bas : survêt mat 2", "Matière du bas : brillante" };
static u64 sp_mveste(u8 *v) { u8 *q = v ? *(u8 **)(v + 0x10) : 0; u32 n = v ? *(u32 *)(v + 0xc) : 0; for (u32 i = 0; q && i < n && i < 32; i++, q += 0xb8) if (*(u32 *)q == 0x668eb5c3u) return *(u64 *)(q + 0x20); return 0; }     /* tissu mat de la veste fermee */
static void sp_matiere(int m)
{
    u8 *d = wd_def(0xf2038834u), *v = wd_def(0xea96a76du); if (!d || !v || *(u32 *)(d + 0xc) != 2 || *(u8 **)(d + 0x10) != sp_st[0]) return; sp_mat = m;
    u64 D = sp_mveste(v);
    for (int i = 0; i < 2; i++) *(u64 *)(sp_st[i] + 0x20) = m == 0 ? D : 0;       /* 0x20 = matiere : celle de la veste fermee, sinon heritee */
    u32 lay = m == 1 ? 0x6f1706ccu : m == 2 ? 0x970beb96u : 0;                      /* 6f1706cc : survet peint du jeu 3A96E69F ; 970beb96 : meme modele de bas, 005 005 */
    d[0x20] = d[0x21] = d[0x22] = m == 1 ? 0xff : m == 2 ? 0x7a : 0; *(u32 *)(d + 0x24) = lay; *(u32 *)(d + 0x1c) = lay ? 0 : SP_NU; sp_dit(219, (u32)m, D != 0);
}
static void sp_peint(void)
{
    static int essais; essais++;
    for (int i = 0, k = 0; i < NPE; k += D_PEINT[i].n, i++) {
        if (sp_ok >> i & 1) continue; u8 *d = wd_def(D_PEINT[i].h); u32 b = 0;
        if (d) b = 1 | (*(u32 *)d == D_PEINT[i].h) << 1 | (*(u32 *)(d + 4) == D_PEINT[i].par) << 2 | (*(u32 *)(d + 0x1c) == 0) << 3 | (*(u32 *)(d + 0x24) == D_PEINT[i].lay) << 4 | (*(u32 *)(d + 0xc) == 0) << 5 | (*(u8 **)(d + 0x10) == 0) << 6;
        if ((b & 0x37) != 0x37) { if (essais == 8) sp_dit(200 + i, b, d ? *(u32 *)(d + 0xc) : 255); continue; }       /* palette : pas exigee (casquette : differente en jeu, vu le 26/12 23h31), elle est remplacee ; pointeur vide : pas exige nul, le jeu ne regarde que le nombre */
        for (int j = 0; j < D_PEINT[i].n; j++) { u8 *q = sp_st[k + j]; memset(q, 0, 0xb8); *(u32 *)q = D_PEINT[i].st[j]; *(u64 *)(q + 0x10) = D_PEINT[i].img; if (i == 3) *(u64 *)(q + 0x18) = 0x748e09eb3e933f72ull; /* relief du requin, meme paquet que son image */ if (i == 2 || i == 4) *(u64 *)(q + 0x20) = sp_mveste(wd_def(0xea96a76du)); /* casquette, chaussettes : tissu mat aussi */ for (int z = 0; z < 5; z++) *(u32 *)(q + (int[]){ 0x28, 0x58, 0x70, 0x88, 0xa0 }[z]) = 1; }
        if (D_PEINT[i].n) { *(u8 **)(d + 0x10) = sp_st[k]; *(u32 *)(d + 8) = (u32)D_PEINT[i].n; __asm__ volatile("" ::: "memory"); *(u32 *)(d + 0xc) = (u32)D_PEINT[i].n; }
        if (!i) { static const u32 V[3] = { 0x44e21c90u, 0x668eb5c3u, 0x788c69c1u }; for (int j = 0; j < 3; j++) { u8 *q = sp_vs[j]; memset(q, 0, 0xb8); *(u32 *)q = V[j]; if (j == 1) *(u64 *)(q + 0x10) = SP_V2K; for (int z = 0; z < 5; z++) *(u32 *)(q + (int[]){ 0x28, 0x58, 0x70, 0x88, 0xa0 }[z]) = 1; } *(u8 **)(d + 0x10) = sp_vs[0]; *(u32 *)(d + 8) = 3; __asm__ volatile("" ::: "memory"); *(u32 *)(d + 0xc) = 3; }
        d[0x20] = d[0x21] = d[0x22] = 0; *(u32 *)(d + 0x24) = 0; *(u32 *)(d + 0x1c) = SP_NU; sp_ok |= 1 << i; sp_dit(200 + i, b, 100); if (i == 1) sp_matiere(sp_mat);
    }
}
/* relit fiches et pieces portees : bit 0 fiche sans teinte, 1 sans autocollant, 2 nombre d'etats, 3 image, 4 piece portee */
static void sp_preuve(void)
{
    wd_worn();
    for (int i = 0; i < NPE; i++) { u8 *d = wd_def(D_PEINT[i].h); u32 b = 0; if (d) { b = (*(u32 *)(d + 0x1c) == SP_NU || (i == 1 && (sp_mat == 1 || sp_mat == 2))) | (*(u32 *)(d + 0x24) != D_PEINT[i].lay || !D_PEINT[i].lay) << 1 | (*(u32 *)(d + 0xc) == (i ? (u32)D_PEINT[i].n : 3u)) << 2; u8 *q = *(u8 **)(d + 0x10); b |= (b & 4 && q && *(u64 *)(q + (i ? 0x10 : 0xb8 + 0x10)) == (i ? D_PEINT[i].img : SP_V2K)) << 3; } sp_dit(210 + i, b | wd_has(D_PEINT[i].h) << 4, (u32)sp_ok); }
    u32 v = 0; for (int i = 0; i < wn_n; i++) if (wn_i[i][0] == 0x1cd3f55fu) v |= 1 | (wn_i[i][1] == 0x44e21c90u) << 1; else if (wn_i[i][0] == 0x6fd3c25eu) v |= 4 | (wn_i[i][1] == 0x44e21c90u) << 3; sp_dit(218, v, (u32)wn_n);     /* chaussettes portees, variante normale ; requins portes, variante normale */
}
static int sp_full(int t) { for (int k = 0; k < 6; k++) if (!wd_has(D_SAPE[D_TENUE[t].p[k]].h)) return 0; return 1; }
static void sp_do(int i)
{
    static int der = -1; static u64 dt;
    if (wq_n || wj.st || wd_dirty) { say("Attends, ça se met..."); return; }     /* « Porté » pas encore a jour : un clic de plus enleverait la piece (pieds nus du 26/12) */
    if (i == NTEN + (int)NEL(D_SAPE)) { sp_matiere((sp_mat + 1) % 4); say(O_MAT[sp_mat]); if (wd_has(0xf2038834u)) { der = -1; wd_put(0xe25e5d92u, 0x44e21c90u); sp_bas = 1; } return; }
    if (i >= NTEN) {
        i -= NTEN; u32 h = D_SAPE[i].h; if (!wd_has(h)) { der = -1; wd_put(h, D_SAPE[i].v); return; }
        if (der == i && g_now - dt < 3000000) { der = -1; wd_put(h, 1); return; }
        der = i; dt = g_now; say("Déjà mise. Encore croix pour l'enlever"); return;
    }
    der = -1;
    if (i < 2 && !sp_remis) {                        /* tenue peinte deja sur lui avant que les fiches soient pretes : la quitter un instant, sinon le jeu garde les anciennes images */
        sp_remis = 1; int v = 0; for (int k = 0; k < NPE; k++) if (sp_ok >> k & 1 && wd_has(D_PEINT[k].h)) { wd_put(D_PEINT[k].th, D_PEINT[k].tv); v = 1; }
        if (v) { sp_suite = i + 1; return; }
    }
    int q = 0; for (int k = 0; k < 6; k++) { int j = D_TENUE[i].p[k]; if (!wd_has(D_SAPE[j].h)) { wd_put(D_SAPE[j].h, D_SAPE[j].v); q++; } }
    for (int k = 0; k < wn_n; k++) if (sp_trop(i, wn_i[k][0])) { wd_put(wn_i[k][0], 1); q++; }       /* apres : le torse n'est jamais nu entre deux */
    if (i < 2) sp_fin = 1; if (!q) good("Tenue déjà mise");
}
static void sp_tick(void)
{
    static int att, vu; if (sp_ok != SP_TOUT && EVERY(30)) sp_peint();
    static u64 ds; if (sp_dw < sp_dn && g_now - ds > 400000) { ds = g_now; static u32 na_; S.act = ++na_ << 24 | sp_dq[sp_dw++]; if (sp_dw == sp_dn) sp_dw = sp_dn = 0; }
    /* fin de tenue : chaussettes remises en dernier (absentes a l'ecran le 26/12 au soir), puis preuve */
    if (sp_fin && !sp_suite && !wq_n && !wj.st && !wd_dirty) { if (sp_fin == 1) { sp_fin = 2; if (wd_has(0x1cd3f55fu)) wd_put(0x1cd3f55fu, 1); } else if (sp_fin == 2) { sp_fin = 3; wd_put(0x1cd3f55fu, 0x44e21c90u); } else { sp_fin = 0; sp_preuve(); } }
    if (sp_bas && !wq_n && !wj.st && !wd_dirty) { sp_bas = 0; wd_put(0xf2038834u, 0x44e21c90u); }
    if (sp_suite && !wq_n && !wj.st && !wd_dirty) { int i = sp_suite - 1; sp_suite = 0; sp_do(i); }
    if (sp_ok && !vu && ++att > 300 && !wq_n && !wj.st && !wd_dirty && !of_st && !pm.st) { vu = 1; wd_worn(); if (wd_has(0xc7192c60u)) sp_do(wd_has(0x40950ac3u)); }     /* partie reprise avec la tenue : remise toute seule, une fois */
}
#include "ch_banc.h"
static int dyn_n(int pg, int arg)
{
    if (pg < PG_DYN) return -1; if (pg == PG_LUA) return lua_rows();
    switch (pg) {
    case PG_VCLS: return NEL(D_VEHC); case PG_VLIST: return D_VEHC[arg].n; case PG_WCLS: return NEL(D_WEAPC); case PG_WLIST: return D_WEAPC[arg].n; case PG_PCLS: return NEL(D_PLACEC); case PG_SCLS: return NEL(D_SECC); case PG_PLIST: return arg < 100 ? D_PLACEC[arg].n : D_SECC[arg - 100].n;
    case PG_MCLS: return arg == 2 ? 7 : NEL(D_MODELC); case PG_MLIST: return D_MODELC[arg & 255].n; case PG_OUTF: return of_n ? of_n : 1; case PG_CUST: return vc_nr ? vc_nr + 1 : 1; case PG_FXL: return D_FXR[arg][1];
    case PG_WDG: return NEL(D_WGRP); case PG_WDC: return D_WGRP[arg][2]; case PG_WDS: return wl_cat == arg ? 3 : 1; case PG_WDV: return wv_n ? wv_n : 1; case PG_BS: return bs_nr ? bs_nr : 1; case PG_PV: return pv_n ? pv_n : 1; case PG_SAPE: return NEL(D_SAPE) + NTEN + 1;
    case PG_WDL: { int f, k = wd_range(arg, &f); return k < 0 ? -k : k ? k : 1; }
    case PG_TSND: return NEL(D_TSND); case PG_TFNT: return NEL(D_TFNT) - 1;
    case PG_EMO: return S.em_n > 0 ? S.em_n + 1 : 1; case PG_HOMES: return S.hs_n > 0 ? S.hs_n : 1; case PG_HOME: return 4;
    }
    return 0;
}
static void dyn_row(int pg, int arg, int i, row *r, char *b)
{
    r->t = KI_ACTION; r->l = b; r->page = -1; b[0] = 0; int n = dyn_n(pg, arg); if (i < 0 || i >= n) return;
    switch (pg) {
    case PG_VCLS: r->t = KI_PAGE; r->l = DT(D_VEHC[i].t); r->page = PG_VLIST; r->arg = i; return;
    case PG_VLIST: { int k = D_VEHC[arg].s + i; if (D_VEH[k].t) r->l = DT(D_VEH[k].t); else nm(b, 0, D_VEH[k].h, "Véhicule"); return; }
    case PG_WCLS: r->t = KI_PAGE; r->l = DT(D_WEAPC[i].t); r->page = PG_WLIST; r->arg = i; return;
    case PG_WLIST: { int k = D_WEAPC[arg].s + i; if (D_WEAP[k].t) r->l = DT(D_WEAP[k].t); else nm(b, 0, D_WEAP[k].lh, "Arme"); return; }
    case PG_PCLS: r->t = KI_PAGE; r->l = DT(D_PLACEC[i].t); r->page = PG_PLIST; r->arg = i; return;
    case PG_SCLS: r->t = KI_PAGE; r->l = DT(D_SECC[i].t); r->page = PG_PLIST; r->arg = 100 + i; return;
    case PG_PLIST: r->l = DT(D_PLACE[(arg < 100 ? D_PLACEC[arg].s : D_SECC[arg - 100].s) + i].t); return;
    case PG_MCLS: { int k = arg == 2 ? 2 + i : i; r->t = KI_PAGE; r->l = DT(D_MODELC[k].t); r->page = PG_MLIST; r->arg = k | arg << 8; return; }
    case PG_MLIST: r->l = DT(D_MODEL[D_MODELC[arg & 255].s + i].t); return;
    case PG_OUTF: if (!of_n) { r->l = "Aucune tenue pour ce modèle"; return; } if (of_l[i].t >= 0) r->l = DT(of_l[i].t); else { scpy(b, 72, "Tenue "); snum(b, 72, i + 1); } if (of_l[i].h == of_cur) r->hint = "Portée"; return;
    case PG_CUST: if (!vc_nr) { r->l = "Monte dans un véhicule"; return; } if (i == vc_nr) { r->l = "Style au hasard"; return; } { int c = vc_rows[i]; r->t = KI_SLIDER; r->l = DT(D_VCAT[c].t); r->v = &vc_val[c]; r->mx = vc_cnt[c]; } return;
    case PG_FXL: r->l = DT(D_FX[D_FXR[arg][0] + i].t); return;
    case PG_WDG: r->t = KI_PAGE; r->l = WT(D_WGRP[i][0]); r->page = PG_WDC; r->arg = i; return;
    case PG_WDC: { int c = D_WGRP[arg][1] + i; const ch_wcat *C = &D_WCAT[c]; r->t = KI_PAGE; r->l = WT(C->t); r->page = C->f & 4 ? PG_WDL : PG_WDS; r->arg = C->f & 4 ? c | 2 << 12 : c; return; }
    case PG_WDS: { static const char *const N[] = { "Homme", "Femme", "Mixte et autres" }; if (wl_cat != arg) { r->l = "Rouvre cette page"; return; } r->t = KI_PAGE; r->page = PG_WDL; r->arg = arg | i << 12; r->l = b; scpy(b, 40, N[i]); scat(b, 40, " ("); snum(b, 40, wl_c[i]); scat(b, 40, ")"); return; }
    case PG_WDL: { int f, k = wd_range(arg, &f); if (!k) { r->l = "Rien pour ce choix"; return; } if (k < 0) { r->t = KI_PAGE; r->page = PG_WDL; r->arg = arg | (i + 1) << 16; int n = wl_c[arg >> 12 & 3], z = (i + 1) * WD_PG; snum(b, 72, i * WD_PG + 1); scat(b, 72, " à "); snum(b, 72, z < n ? z : n); return; } u32 h = (u32)wl[f + i]; if (g_novis) return; wd_name(b, 72, h); if (wd_has(h)) r->hint = "Porté"; return; }
    case PG_WDV: { if (!wv_n) { r->l = "Rien à régler sur cette tenue"; return; } if (g_novis) return; int c = wd_catof(wv[i].h); if (c >= 0) scpy(b, 36, WT(D_WCAT[c].t)); else wd_name(b, 36, wv[i].h); wv_word(b + 38, 34, wv[i].v[wv[i].cur]); r->hint = b + 38; return; }
    case PG_BS: if (!bs_nr) { r->l = "Pas de réglage pour ce modèle"; return; } r->t = KI_SLIDER; r->l = bs_l[bs_r[i]]; r->v = &bs_v[bs_r[i]]; r->mx = bs_n[bs_r[i]] - (bs_r[i] != 0); return;
    case PG_LUA: lua_row(i, r, b); return;
    case PG_TSND: if (D_TSND[i].n) r->l = D_TSND[i].n; else { scpy(b, 72, "Son "); snum(b, 72, i + 1); } return;
    case PG_TFNT: if (D_TFNT[i + 1]) { r->l = D_TFNT[i + 1]; scpy(b, 40, "Police "); snum(b, 40, i + 1); r->hint = b; } else { scpy(b, 72, "Police "); snum(b, 72, i + 1); } return;
    case PG_EMO: if (S.em_n <= 0) { r->l = "Pas disponible"; return; } if (!i) { r->l = "Arrêter la danse"; return; } r->l = S.em_name(i - 1); if (S.em_play && *S.em_play == i) r->hint = "En cours"; return;
    case PG_HOMES: case PG_HOME: {
        if (S.hs_n <= 0) { r->l = "Pas disponible"; return; } int p = 0, own = 0; const char *n = fr_name(S.hs_get(pg == PG_HOMES ? i : arg, &p, &own));
        if (pg == PG_HOMES) { r->t = KI_PAGE; r->l = n; r->page = PG_HOME; r->arg = i; if (own) r->hint = "À toi"; else { money_str(b, 40, p); r->hint = b; } return; }
        if (!i) { r->l = "Acheter"; if (own) r->hint = "Déjà à toi"; else { money_str(b, 40, p); r->hint = b; } } else if (i == 1) { r->l = "Y aller"; if (!own) r->hint = "Visiter"; } else if (i == 3) { r->l = "Dormir ici"; r->hint = own ? "8 heures, vie pleine, sauvegarde" : ""; } else { r->l = "Vendre"; r->hint = own ? "Sans remboursement" : ""; } return; }
    case PG_SAPE: if (i == NTEN + (int)NEL(D_SAPE)) { r->l = O_MAT[sp_mat]; return; } r->l = i < NTEN ? D_TENUE[i].n : D_SAPE[i - NTEN].n; if (i < NTEN ? sp_full(i) : wd_has(D_SAPE[i - NTEN].h)) r->hint = "Porté"; return;
    case PG_PV: if (!pv_n) { r->l = "Aucun véhicule perso sur la carte"; return; } if (pv[i].veh >= 0 && D_VEH[pv[i].veh].t) scpy(b, 40, DT(D_VEH[pv[i].veh].t)); else { scpy(b, 40, pv[i].spr == 0x525cc367u ? "Moto " : "Véhicule "); snum(b, 40, i + 1); } snum(b + 42, 30, (i64)dist(pv[i].p, MP)); scat(b + 42, 30, " m"); r->hint = b + 42; return;
    }
}
static void dyn_do(int pg, int arg, int i, int dir)
{
    if (!MEe) return;
    if (pg == PG_CUST && vc_nr && i < vc_nr) { if (!dir) dir = 1; int c = vc_rows[i], v = vc_val[c] + dir; if (v > vc_cnt[c]) v = 0; if (v < 0) v = vc_cnt[c]; vc_val[c] = v; snd(5); vc_apply(c); return; }
    if (pg >= PG_WDG && pg < PG_EMO) { w_do(pg, arg, i, dir); return; }
    if (dir) return;
    if (pg == PG_EMO) { if (S.em_req && S.em_n > 0) { *S.em_req = i ? i : -1; snd(5); } return; }
    if (pg == PG_HOME) { home_do(arg, i + 1); return; }
    if (pg == PG_LUA) { lua_do(i); return; }
    if (pg == PG_TSND) { snd_try(i); return; } if (pg == PG_TFNT) { nf_font(i + 1); return; }
    switch (pg) {
    case PG_VLIST: a_spawn(D_VEHC[arg].s + i); break; case PG_WLIST: a_wgive(D_WEAPC[arg].s + i); break;
    case PG_PLIST: { const ch_place *p = &D_PLACE[(arg < 100 ? D_PLACEC[arg].s : D_SECC[arg - 100].s) + i]; int g = p->z > -99999.f; tp_go((V3){ p->x, p->y, g ? p->z + 1.f : 40.f }, p->h > 50.f ? head_of(efwd(MEe)) : p->h, 0, g ? p->z + 2.f : 1000.f); break; }
    case PG_MLIST: { int k = D_MODELC[arg & 255].s + i, m = arg >> 8; if (m == 1) a_gmodel(k); else if (m == 2) a_pet(k); else a_model(k); break; }
    case PG_OUTF: if (of_n) a_outfit(i); break; case PG_CUST: if (vc_nr) a_vcrand(0); else { vc_scan(); if (!vc_nr) bad("Monte dans un véhicule"); } break; case PG_FXL: a_fx(D_FXR[arg][0] + i); break;
    }
}
static void w_do(int pg, int arg, int i, int dir)
{
    if (pg == PG_BS && bs_nr) { bs_do(i, dir); return; }
    if (pg == PG_WDV && wv_n) { __typeof__(wv[0]) *w = &wv[i]; w->cur = (u8)((w->cur + (dir ? dir : 1) + w->n) % w->n); snd(5); wd_put(w->h, w->v[w->cur]); return; }
    if (dir) return; int f; if (pg == PG_SAPE) { snd(5); sp_do(i); return; }
    if (pg == PG_WDL && wd_range(arg, &f) > 0) { snd(5); wd_put((u32)wl[f + i], 0); } else if (pg == PG_PV && pv_n) a_pv(i); else page_enter(pg, arg);
}
static void trace_(void) { u32 n = 0; for (int i = 0; i < EC_N; i++) if (ec[i].st >= 3) n++; S.trace = (pm.st ? (u32)(pm.mode + 1) & 255 : 0) << 24 | (u32)zb_n << 16 | (u32)gd_n << 8 | n << 4 | (ec_cur >= 0 ? (u32)ec[ec_cur].st : 0); }
static const char *dyn_help(int pg, int arg)
{
    if (pg == PG_LUA) return lua_help(g_st[g_sp].sel);
    switch (pg) { case PG_TSND: return "Croix pour écouter."; case PG_TFNT: return "Croix : le jeu écrit un texte d'aide avec cette police."; case PG_EMO: return "Croix pour danser. Ferme le menu pour mieux voir, rond pour arrêter."; case PG_HOMES: return "Croix pour voir la maison, l'acheter ou y aller."; case PG_HOME: return "Tu peux y aller avant de l'acheter. Vendre : deux fois croix."; case PG_VLIST: return "Croix pour le faire apparaître. Carré pour le garder en favori."; case PG_WLIST: return "Croix pour l'avoir en main, munitions pleines."; case PG_PLIST: return "Croix pour y aller, avec ton véhicule si tu conduis."; case PG_MLIST: return arg >> 8 == 1 ? "Croix pour choisir l'apparence des gardes." : arg >> 8 ? "Croix pour le faire venir." : "Croix pour devenir ce personnage."; case PG_CUST: return "Gauche/droite pour changer la pièce. 0 = d'origine."; case PG_OUTF: return "Croix pour la mettre."; case PG_WDL: return "Croix pour mettre la pièce, encore croix pour l'enlever."; case PG_SAPE: return "Croix pour mettre. Sur une pièce portée : deux fois croix pour l'enlever."; case PG_WDV: return "Gauche/droite pour changer la façon de porter."; case PG_BS: return "Gauche/droite pour régler. Le perso change tout de suite."; case PG_PV: return "Croix pour y aller et monter dedans (place : Téléport)."; case PG_FXL: return "Croix pour appliquer. « Image normale » pour enlever."; }
    return "Croix pour ouvrir.";
}
static void page_enter(int pg, int arg)
{
    if (!MEe) return;
    if (pg == PG_SAPE) wd_worn(); else if (pg == PG_WDS || pg == PG_WDL) { wd_scan(arg & 0xfff); wd_worn(); } else if (pg == PG_WDV) wv_scan(); else if (pg == PG_BS) bs_scan(); else if (pg == PG_PV) pv_scan();
    if (pg == PG_TTEX) I_TTEX[2].mx = tex_pages(c_tdir);
    if (pg == PG_OUTF) of_scan(); else if (pg == PG_CUST) vc_scan(); else if (pg == PG_STAT) stats_read(); else if (pg == PG_VPAINT) { pt_scan(); I_VPAINT[2].mx = pt_nr > 1 ? pt_nr - 1 : 0; }
}

/* ---- boucle ---- */
static int ctx(void)
{
    MEe = VEHe = 0; ME = VEH = (H){ 0, 0 }; if (!GP(G_PL)) return 0; ME = NH(N_ME); MEe = he(ME); if (!MEe || etype(MEe) != 3) { MEe = 0; ME = VEH; return 0; }
    VEH = NH(N_VEHIN, ME, 0); VEHe = he(VEH); if (!VEHe || etype(VEHe) != 2) { VEHe = 0; VEH = (H){ 0, 0 }; } MP = epos(MEe); MV = vel_of(me_veh_or_ped()); return 1;
}
static void auto_max(void) { static H l; static int w; if (!same(l, VEH)) { l = VEH; w = drv() && same(VEH, vs_last) && c_max ? 20 : 0; } if (w && !--w) { if (c_max & 1) a_vcmax(0); if (c_max & 2) a_vcrand(0); } }
/* 60 images/s : le code du jeu est deja modifie par le chargeur (S.fps60) ; ici les 4 valeurs, comme fps_tick de l'ancien menu */
static void fps_tick(void)
{
    static int was; if (f_fps && (S.lpz || !S.fps60)) { f_fps = 0; bad(S.lpz ? "LPZ double déjà les images" : "60 images/s non préparé par le chargeur"); }
    if (f_fps != was) G8(0xebbbb08ull) = 0xff; if (!(f_fps | was)) return; was = f_fps;
    G32(0xe086f00ull) = f_fps ? 60 : 30; G32(0xe7be220ull) = f_fps ? 0x411a : 0x8235; G32(0xafab49cull) = 0x39aec33e; G32(0xafab4a0ull) = f_fps ? 0x39aec33e : 0x3d088889;
}
static volatile u32 g_busy; static u64 g_last;
__attribute__((used)) void ch_script(void *c)
{
    (void)c; if (!S.now || g_busy) return; u64 t = S.now(); if (!S.epoch_at) S.epoch_at = t; u32 ix = G32(0xeab6fe8ull);
    if (t - g_last < 12000) {                             /* image du jeu arrivee plus tot que le tour du menu : on redessine quand meme, sinon ca clignote */
        if (dr_need(ix, t) && !__atomic_exchange_n(&g_busy, 1, __ATOMIC_ACQUIRE)) { if (ctx()) draw_pass(ix, t); __atomic_store_n(&g_busy, 0, __ATOMIC_RELEASE); }
        return;
    }
    if (__atomic_exchange_n(&g_busy, 1, __ATOMIC_ACQUIRE)) return;
    g_last = g_now = t; g_fr++; S.ticks = g_fr; g_rng ^= (u32)t; if (!g_rng) g_rng = 1; int in = ctx();
    static int nf, ns, first = 1; if (first && S.nc_flag && S.nc_speed) { first = 0; nf = f_nc = *S.nc_flag; ns = c_ncs = *S.nc_speed; }
    menu_input();
    if (S.nc_flag) { if (f_nc != nf) *S.nc_flag = f_nc; nf = f_nc = *(volatile int *)S.nc_flag; } if (S.nc_speed) { if (c_ncs != ns) *S.nc_speed = c_ncs; ns = c_ncs = *(volatile int *)S.nc_speed; }
    if (in) { self_tick(); tl_move(); tl_body(); hk_find(); tl_arme(); wanted_tick(); tp_tick(); spawn_tick(); veh_tick(); auto_max(); weap_tick(); money_tick(); rel_tick(); env_tick(); pm_tick(); of_tick(); wd_tick(); sp_tick(); bk_tick(); fps_tick(); fun_tick(); new_tick(); ec_tick(); ps_tick(); trace_(); LUA_TICK home_note(); sh_tick(PG_TICO, PG_TTEX); if (S.hs_warp) { int i = S.hs_warp - 1; S.hs_warp = 0; home_do(i, 2); } if (S.open && g_st[g_sp].pg == PG_PV && EVERY(40)) pv_scan(); }
    if (S.open) { g_status[0] = 0; int h = (int)G32(0xe0ec6e0ull) % 24, m = (int)G32(0xe0ec6e4ull) % 60; if (h < 10) scat(g_status, 24, "0"); snum(g_status, 24, h); scat(g_status, 24, ":"); if (m < 10) scat(g_status, 24, "0"); snum(g_status, 24, m); }
    if (in && dr_need(ix, t)) draw_pass(ix, t);
    static int wo; if (S.open || wo) view_build(); wo = (int)S.open;
    __atomic_store_n(&g_busy, 0, __ATOMIC_RELEASE);
}
