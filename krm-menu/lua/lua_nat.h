/* natifs ouverts aux plugins : seulement ceux que le menu utilise deja, avec leurs types.
 * e entite (2 cellules), v vecteur (2 cellules), i entier, u hash, f nombre, b vrai/faux ; retour : meme code, - = rien */
static const struct { const char *n; uint32_t a; const char *t; char r; } LNAT[] = {
{"PLAYER_PED_ID",0x707c1d0,"",'e'},{"GET_PARTNER_PED",0x707c390,"",'e'},{"GET_LAST_DRIVEN_VEHICLE",0x719f040,"",'e'},{"GET_VEHICLE_PED_IS_USING",0x6eeeb50,"eb",'e'},
{"GET_ENTITY_COORDS",0x6f5d2e0,"eb",'v'},{"GET_ENTITY_SPEED",0x6f5c270,"e",'f'},{"GET_ENTITY_VELOCITY",0x6f64340,"eb",'v'},{"GET_ENTITY_HEALTH",0x6f5d3f0,"e",'i'},{"GET_ENTITY_HEIGHT_ABOVE_GROUND",0x6f6cd60,"eb",'f'},
{"SET_ENTITY_HEALTH",0x6f5e690,"eiebb",'-'},{"SET_ENTITY_VELOCITY",0x6f61490,"ev",'-'},{"SET_ENTITY_ANGULAR_VELOCITY",0x6f64820,"ev",'-'},{"SET_ENTITY_ROTATION",0x6f61090,"evib",'-'},{"SET_ENTITY_VISIBLE",0x6f60110,"eb",'-'},{"SET_ENTITY_INVINCIBLE",0x6f63a70,"eb",'-'},
{"SET_ENTITY_HAS_GRAVITY",0x6f639a0,"eb",'-'},{"FREEZE_ENTITY_POSITION",0x6f641e0,"eb",'-'},{"IS_ENTITY_UPSIDEDOWN",0x6f62940,"e",'b'},{"IS_ENTITY_DEAD",0x6f5b5b0,"e",'b'},
{"GET_PED_MAX_HEALTH",0x703c8e0,"e",'i'},{"IS_PED_JUMPING",0x70373f0,"e",'b'},{"IS_PED_RAGDOLL",0x70374d0,"e",'b'},{"IS_PED_SHOOTING",0x70392e0,"e",'b'},{"IS_PED_SWIMMING",0x70393b0,"e",'b'},{"IS_PED_SPRINTING",0x7120250,"e",'b'},
{"SET_PED_CAN_RAGDOLL",0x703ed40,"eb",'-'},{"SET_PED_SWEAT",0x7036ad0,"ef",'-'},{"CLEAR_PED_BLOOD_DAMAGE",0x7043c40,"e",'-'},{"CLEAR_PED_WETNESS",0x703c380,"e",'-'},{"SET_PED_MAX_MOVE_BLEND_RATIO",0x7053340,"ef",'-'},{"SET_PED_MIN_MOVE_BLEND_RATIO",0x7053630,"ef",'-'},
{"CLEAR_PED_TASKS",0x711db30,"ebb",'-'},{"MAKE_PED_DROP_WEAPON",0x717b240,"ebibb",'e'},{"SET_PED_INFINITE_AMMO_CLIP",0x7183800,"eb",'-'},{"REFILL_AMMO_IN_CURRENT_PED_WEAPON",0x717eb00,"e",'b'},
{"GET_PLAYER_WANTED_LEVEL",0x6fb9b40,"e",'i'},{"SET_WANTED_LEVEL_FOR_PED",0x6fb9f60,"ei",'-'},{"CLEAR_PLAYER_WANTED_LEVEL",0x6fbad60,"e",'-'},{"SET_POLICE_IGNORE_PLAYER",0x6fba9d0,"eb",'-'},
{"SHOOT_SINGLE_BULLET_BETWEEN_COORDS",0x6fc89d0,"vvibuebfb",'-'},{"SET_TIME_SCALE",0x6fc4840,"f",'-'},{"SET_CLOCK_TIME",0x6f144d0,"iiib",'-'},{"SHAKE_GAMEPLAY_CAM",0x6f1a130,"uf",'-'},{"STOP_GAMEPLAY_CAM_SHAKING",0x6f1cd30,"b",'-'},{"GET_FINAL_RENDERED_CAM_COORD",0x6f1b410,"",'v'},
{"SET_TIMECYCLE_MODIFIER_BY_HASH",0x6f87970,"u",'-'},{"DRAW_LIGHT_WITH_RANGE",0x6f80860,"viiiff",'-'},{"INSTANTLY_FILL_PED_POPULATION",0x705a390,"",'-'},
{"SET_VEHICLE_FIXED",0x7195430,"e",'-'},{"SET_VEHICLE_LIGHTS",0x7196ba0,"ei",'-'},{"SET_VEHICLE_SIREN",0x71c8720,"eb",'-'},{"START_VEHICLE_ALARM",0x7198850,"e",'-'},{"SET_VEHICLE_DOOR_OPEN",0x719aa50,"eibb",'-'},
{"SET_VEHICLE_ENGINE_ON",0x719abf0,"ebbb",'-'},{"SET_VEHICLE_DIRT_LEVEL",0x719e2b0,"ef",'-'},{"SET_VEHICLE_TYRES_CAN_BURST",0x71aa5b0,"eb",'-'},{"SET_VEHICLE_INDICATOR_LIGHTS",0x71b07f0,"eib",'-'},{"SET_VEHICLE_ENGINE_HEALTH",0x71a6780,"ef",'-'},{"SET_VEHICLE_ON_GROUND_PROPERLY",0x71b2690,"ebib",'b'},
{"IS_VEHICLE_SEAT_FREE",0x7197c60,"ei",'b'},{"EXPLODE_VEHICLE",0x7192a70,"ebbe",'-'},{"IS_VEHICLE_ATTACHED_TO_TRAILER",0x71b2200,"e",'b'},{"DETACH_VEHICLE_FROM_TRAILER",0x71aaca0,"e",'-'},
};
