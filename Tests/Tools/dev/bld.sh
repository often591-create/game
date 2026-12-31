rm -f /tmp/rn/host; cd /home/claude/repo; bash Tests/Host/build.sh . /tmp/rn 2>&1 | grep -iE 'error' -A3; ls /tmp/rn/host
