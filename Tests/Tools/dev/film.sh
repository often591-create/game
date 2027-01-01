# The opening film, shot by shot, with the game's own renderer: film.sh [frames step] [w h]
# film.sh 30 480 216  takes every 30th picture for a contact sheet; film.sh 1 1280 576  the real thing.
# Needs the host in /tmp/rn and Taipei's pack in /tmp/pack/d. Joined by film_join.sh.
S=${1:-1} W=${2:-1280} H=${3:-576} O=/tmp/film; mkdir -p $O; A=$((1<<24)); G=$((A|1)); N=$((A|5))
shot(){ # name frames skip hour keys put cam, then more settings
 n=$1 f=$2 k=$3 h=$4 K=$5 P=$6 C=$7; shift 7; rm -f $O/${n}_*.final
 env CAR=0 TICK=33333333 PLACE=0 PUT=$P CAM=$C SEQ=$(((f+S-1)/S)) EVERY=$S SKIP=$k SCRIPT="2000:0:$K" "$@" timeout 3000 /tmp/rn/host /tmp/rn/assets $O/$n $W $H 1 $K 6:$h:0 >$O/$n.log 2>&1; ls $O/${n}_*.final | wc -l; }
[ -z "$ONLY" -o "$ONLY" = a ] && shot a 96 14 20 $G -960,-1755,4.82,12 -2.55,-.10,.8,1.9,.60,.95 TOWN=/tmp/pack/d CRUISE=13
[ -z "$ONLY" -o "$ONLY" = b ] && shot b 72 10 15.5 $N 1500,600,.262,75,9 1.05,.25,1.2,2.4,.72,1.0
[ -z "$ONLY" -o "$ONLY" = c ] && shot c 78 50 16.3 $N 1500,450,3.403,66,-.38 2.35,.55,.9,1.6,.75,.95
[ -z "$ONLY" -o "$ONLY" = d ] && shot d 132 62 17.5 $N -1400,-1700,.6,500,5200 1.75,.20,1.5,2.5,.66,1.05
true
