# banc.sh : essaie oppressor.lua sur PC (WSL, clang) : vrai moteur Lua du menu, fausse moto
cd "$(dirname "$0")"; D=/tmp/opp; rm -rf $D; mkdir -p $D/a $D/krm-oppressor $D/krm-toile/champ2; cp oppressor.lua $D/a; cp banc.c $D/krm-oppressor
cp -r ../../krm-menu/lua $D/krm-toile/lua; cp ../../krm-menu/champ2/ch_lbr.h $D/krm-toile/champ2/
cd $D/krm-oppressor; clang -O1 -w -DKRM_LUA banc.c -o ../ba -lm || exit 1
timeout 60 ../ba $D/a; tail -5 $D/a/plugins.log
