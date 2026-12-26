cd /c/ps5-autoloader/krims-menu/krm-tenue; P=choix/pousse_noir.txt
date +%T; timeout 5400 python -u tenue_blanche/pose_douce.py pousser noir > $P 2>&1; tail -2 $P; date +%T
grep -qa "relu identique, pret a activer 170c207d3e9de712927a57f3b242e001e4f19cdec2bc0013b21db02253112d83" $P || { echo "PAS ACTIVE, version actuelle intacte"; exit; }
python tenue_blanche/pose_blanche.py retire noir 2>&1 && python tenue_blanche/pose_blanche.py pose noir 2>&1 | tail -1 | tee choix/pose_noir.txt; grep -q "en service" choix/pose_noir.txt || { echo "POSE KO"; exit; }
python menu_v23/envoi_v23.py go 2>&1 | tail -3; date +%T; echo FIN_NOIR
