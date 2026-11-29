#!/bin/sh
# mkprof.sh OUT.EXE - (PFDEF=-DSBPROF_OLD: the beta.134-awe.4 per-key scans) SBSET with -DSBPROF (writes C:\SBPROF.TXT: passes, ms per key/frame, ROM-folder scans, XMS queries)
cd "$(dirname "$0")/../.." && export PATH=/tmp/dl/djgpp/djgpp/bin:$PATH
L=$(make -n output/sbset.exe -W tools/sbset.c | grep 'g++ .*-o output/sbset.exe' | sed 's/-o output\/sbset.exe/-o '"$(echo "$1" | sed 's/\//\\\//g')"'/; s/output\/tools\/sbset.o/\/tmp\/sbprof.o/')
i586-pc-msdosdjgpp-gcc -O2 -Wall -march=i586 -DSBPROF $PFDEF -c tools/sbset.c -o /tmp/sbprof.o && eval "$L"
