cd /home/claude/repo; for n in "$@";do g++ -O2 -std=c++17 -I. -IPreview -I/tmp/pk -ISource/NeonDrive /tmp/pk/$n.cpp -o /tmp/pk/$n 2>&1 | grep -E 'error' | head -5 & done; wait
