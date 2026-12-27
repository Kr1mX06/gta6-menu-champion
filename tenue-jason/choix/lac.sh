cd /c/ps5-autoloader/krims-menu/krm-tenue; P=choix/pousse_lac.txt
date +%T; timeout 5400 python -u tenue_blanche/pose_douce.py pousser lac > $P 2>&1; tail -2 $P; date +%T
grep -qa "relu identique, pret a activer 482311e5ca112a5f19acfa4b893b8e7f3bab404b17f6dce042b09ebe5a971e9d" $P || { echo "PAS ACTIVE, version actuelle intacte"; exit; }
python tenue_blanche/pose_blanche.py retire lac 2>&1 && python tenue_blanche/pose_blanche.py pose lac 2>&1 | tail -1 | tee choix/pose_lac.txt; grep -q "en service" choix/pose_lac.txt || { echo "POSE KO"; exit; }
python menu_v29/envoi_v29.py go 2>&1 | tail -3; date +%T; echo FIN_DOSA
