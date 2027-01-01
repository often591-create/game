# Joins the shots of film.sh into the opening: film_join.sh w h out.mp4. Scenes begin at 0, 2.85, 4.90 and
# 7.15 s and the whole lasts 11.55 s: Opening.SCENE and Opening.FILM say the same.
W=$1 H=$2 O=/tmp/film; for s in a b c d; do cat $(ls $O/${s}_*.final | sort) > $O/$s.raw; done
I="-f rawvideo -pix_fmt rgba -s ${W}x$H -r 30"
ffmpeg -v error -y $I -i $O/a.raw $I -i $O/b.raw $I -i $O/c.raw $I -i $O/d.raw -filter_complex "
[0]format=yuv420p,eq=contrast=1.06:saturation=1.10:gamma=1.10[a];[1]format=yuv420p,eq=contrast=1.08:saturation=1.10[b];[2]format=yuv420p,eq=contrast=1.08:saturation=1.10[c];
[3]format=yuv420p,eq=contrast=1.14:saturation=1.22:brightness=-0.035[d];
[a][b]xfade=transition=fade:duration=0.35:offset=2.85[x];[x][c]xfade=transition=fade:duration=0.35:offset=4.90[y];[y][d]xfade=transition=fade:duration=0.35:offset=7.15,vignette=PI/5.5,format=yuv420p[o]" -map "[o]" -an -c:v libx264 -pix_fmt yuv420p -profile:v high -b:v 8M -maxrate 12M -bufsize 16M -preset slow -movflags +faststart $3; rm -f $O/?.raw
ffprobe -v error -show_entries format=duration,size -of csv $3
