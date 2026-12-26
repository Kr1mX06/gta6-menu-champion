cd /dev/shm/tenue; K=/mnt/c/ps5-autoloader/krims-menu; O=$K/vimod/bin/openrage-cli
timeout 80 $O meta to-xml p/hash_f06b207fe115dd02 cat.xml --anyway 2>&1 | tail -3 | cut -c1-300; ls -l cat.xml; head -c 1500 cat.xml
grep -n -i -m3 "83AF5914" cat.xml | cut -c1-200
L=$(grep -n -i -m1 "83AF5914" cat.xml | cut -d: -f1); [ -n "$L" ] && sed -n "$((L-3)),$((L+70))p" cat.xml | cut -c1-200
