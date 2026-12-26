O=/mnt/c/ps5-autoloader/krims-menu/krm-tenue/origine; mkdir -p $O; cd /dev/shm/tenue/i
for d in */; do d=${d%/}; cp $d/*.png $O/$d.png; done; du -sk $O
