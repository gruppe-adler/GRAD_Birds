cd "$GZ_BIRDS"; cp nest/lab/GZ_NestList.c real/addons/BirdReal/Scripts/Game/
printf 'GZ_NestList L {\n coords 1900 0 1250\n}\n' > real/addons/BirdReal/worlds/real_Layers/default.layer
GPU=1 INST=real W=640 H=360 bash pr/run.sh 110 | tail -1; C=$(find real/profile -name console.log | head -1); grep -h "SCRIPT.*(E).*GZ_\|VM Exc\|Can't comp\|LAB\]" $C | head -8
rm real/addons/BirdReal/Scripts/Game/GZ_NestList.c; cp "$(find real/profile -name nestlist.txt | head -1)" nest/nestlist.txt; grep -c "^S" nest/nestlist.txt; grep -c "^H" nest/nestlist.txt
