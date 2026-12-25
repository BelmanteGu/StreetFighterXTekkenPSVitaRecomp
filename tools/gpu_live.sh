#!/bin/bash
# gpu_live.sh "hi=50" "tex1=1" ...: what each RECOMP_GPU_LIVE setting costs the GPU in the scene the game is in: ms/frame, and millions of
# cycles/frame (ms x the clock: the phone moves it, so only cycles compare). Start the game with RECOMP_GPU_LIVE=<files>/live.txt RECOMP_GPU_FENCE_TRACE=1
export ANDROID_ADB_SERVER_PORT=${ANDROID_ADB_SERVER_PORT:-5038}; F=/sdcard/Android/data/io.github.belmantegu.sfxtvita/files
for v; do adb shell "echo '$v' > $F/live.txt; sleep .8; for i in 1 2 3 4 5 6 7 8; do echo clk \$(cat /sys/kernel/gpu/gpu_clock) \$(cat /sys/kernel/gpu/gpu_max_clock); sleep .1; done; tail -n 1500 $F/session.log | grep 'gpu fence mark' | tail -n 230" | python3 -c '
import re,sys,collections
d=collections.defaultdict(float);fr=set();c=[];mx=0
for l in sys.stdin:
    if l[:3]=="clk": c.append(int(l.split()[1])/1e3); mx=l.split()[2]; continue
    m=re.search(r"busy ([\d.]+) ms.*\[f(\d+) (?:tgt \S+ fmt \d+ (\S+))?",l)
    if m: d[m[3] or "present"]+=float(m[1]); fr.add(m[2])
k=sum(c)/len(c); n=max(1,len(fr)); t=sum(d.values())/n
print("%-22s %5.2f ms  %4.0f MHz (max %s)  %5.2f Mcycles "%(sys.argv[1],t,k,mx,t*k/1e3),{a:round(v/n*k/1e3,2) for a,v in d.items()})' "$v"; done; adb shell "echo rs=1 > $F/live.txt"
