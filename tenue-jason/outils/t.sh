cd /dev/shm/tenue; O=/mnt/c/ps5-autoloader/krims-menu/vimod/bin/openrage-cli; ls -ls *.ttpf; 
( time timeout 35 $O ttpf info ttdb_peds_0_3.ttpf > i0.txt 2>&1 ) 2>&1 | grep real; wc i0.txt; head -c 900 i0.txt; echo; sed -n 5938,5942p i0.txt
( time timeout 25 $O ttpf export ttdb_peds_0_3.ttpf i --index 4514 ) 2>&1 | cut -c1-300 | head; uptime; cat g_*.log | grep Exported; ls -d g/*/* | wc -l
