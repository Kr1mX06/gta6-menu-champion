cd /c/ps5-autoloader/krims-menu/krm-tenue; P=choix/pousse_final.txt
date +%T; timeout 5400 python -u tenue_blanche/pose_douce.py pousser final > $P 2>&1; tail -2 $P; date +%T
grep -qa "relu identique, pret a activer 7e9300c5bd0b18d77e20cab4533df885e3387d0201d47f9be338118f0bf6984b" $P || { echo "PAS ACTIVE, version actuelle intacte"; exit; }
python tenue_blanche/pose_blanche.py retire final 2>&1 && python tenue_blanche/pose_blanche.py pose final 2>&1 | tail -1 | tee choix/pose_final.txt; grep -q "en service" choix/pose_final.txt || { echo "POSE KO"; exit; }
python menu_v24/envoi_v24.py go 2>&1 | tail -3; date +%T; echo FIN_FINAL
