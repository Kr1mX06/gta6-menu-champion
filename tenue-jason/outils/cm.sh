M=/mnt/c/ps5-autoloader/krims-menu/krm-tenue/modeles; mkdir -p $M; cd /dev/shm/tenue
while read n h; do s=$(ls -d g/*/hash_$h.drawable_dictionary 2>/dev/null) && [ ! -d $M/$h ] && cp -r $s $M/$h; done < <(cat /mnt/c/ps5-autoloader/krims-menu/krm-tenue/tetes/h.txt; echo); du -sm $M; ls $M; grep -h Exported g_*.log; pgrep -af openrage | cut -c60-140
