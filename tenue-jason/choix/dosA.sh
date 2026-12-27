cd /c/ps5-autoloader/krims-menu/krm-tenue; P=choix/pousse_dosA.txt
date +%T; timeout 5400 python -u tenue_blanche/pose_douce.py pousser dosA > $P 2>&1; tail -2 $P; date +%T
grep -qa "relu identique, pret a activer c22f76c2f48e84126b2b0adf8ab4f562b962e7a8aa03dc21f8c0d975839baf81" $P || { echo "PAS ACTIVE, version actuelle intacte"; exit; }
python tenue_blanche/pose_blanche.py retire dosA 2>&1 && python tenue_blanche/pose_blanche.py pose dosA 2>&1 | tail -1 | tee choix/pose_dosA.txt; grep -q "en service" choix/pose_dosA.txt || { echo "POSE KO"; exit; }
python menu_v26/envoi_v26.py go 2>&1 | tail -3; date +%T; echo FIN_DOSA
