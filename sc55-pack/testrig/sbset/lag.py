#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (testrig/sbset, beta.134-awe.5)
"""lag.py ZIP SBPROF.EXE [text|3d] [qemu|86box] - how slow SETTINGS > AWE32 options is per key / per frame.
SBPROF.EXE = testrig/sbset/mkprof.sh build (SBSET -DSBPROF; PFDEF=-DSBPROF_OLD = awe.4 behaviour) put in as
C:\\SC55\\SBSET.EXE; ROMS = the user's full set (store-personal tmp/p52/NUKEDSB/FILES/ROMS, 44 files).
qemu: SBSET /PAGE:AWE, 24 keypad arrows sent (down x12, up x12), Esc.
86box: P3B-F Pentium II 450 (vms/dos71/86box/86box.cfg) via testrig/common/run.sh; the same keys scripted inside
SBSET (SBPROFK=24) because sent keys get lost there.
Prints SBPROF.TXT: passes (keys in text mode, frames in 3D), avg/max ms per pass, ROM-folder scans, XMS queries."""
import os, shutil, subprocess, sys, time, zipfile
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)) + '/../awectl')
import dos   # Q (QEMU monitor), mtype, OFF, IMG, BASE

ZIP, EXE = sys.argv[1], sys.argv[2]
MODE = sys.argv[3] if len(sys.argv) > 3 else 'text'
EMU = sys.argv[4] if len(sys.argv) > 4 else 'qemu'
ROMS = os.environ.get('ROMS_USER', '/home/claude/tmp/p52/NUKEDSB/FILES/ROMS')
W = '/tmp/sbsetlag/%s-%s' % (MODE, EMU)  # env PAGE=SC|SF|VOL|ADV|JOY: another page for comparison

def sh(*a): subprocess.run(a, check=True)

shutil.rmtree(W, ignore_errors=True); os.makedirs(W + '/c')
zipfile.ZipFile(ZIP).extractall(W + '/c')
for f in os.listdir(ROMS): shutil.copy(ROMS + '/' + f, W + '/c/NUKEDSB/FILES/ROMS/' + f)
cfg = r'ECHO STYLE=0> C:\SC55\MENU3D.CFG' if MODE == '3d' else r'DEL C:\SC55\MENU3D.CFG > NUL'
bat = '\n'.join([
    '@ECHO OFF', 'C:', r'CD \NUKEDSB', 'CALL SETUP C > NUL', r'ECHO %s> C:\SC55\SBOPTS.TXT' % dos.BASE, cfg,
    r'COPY C:\SBPROF.EXE C:\SC55\SBSET.EXE > NUL', r'C:\HDPMI\HDPMI32I.EXE -r > NUL', r'CD \SC55',
    'SET SBPROFK=24' if EMU == '86box' else 'REM', 'ECHO GO', r'SBSET.EXE C:\SC55 /PAGE:' + os.environ.get('PAGE', 'AWE'), 'ECHO ALLDONE',
    r'TYPE C:\SBPROF.TXT > C:\RESULT.LOG', r'ECHO PASS >> C:\RESULT.LOG', ''])
open(W + '/c/T.BAT', 'w', newline='\r\n').write(bat)
open(W + '/c/AUTOEXEC.BAT', 'w', newline='\r\n').write('@ECHO OFF\nPATH C:\\DOS;C:\\SC55\nCALL C:\\T.BAT\n')
shutil.copy(EXE, W + '/c/SBPROF.EXE')
shutil.copy(dos.IMG, W + '/hd.img')
for n in ('NUKEDSB', 'T.BAT', 'AUTOEXEC.BAT', 'SBPROF.EXE'): sh('mcopy', '-o', '-s', '-i', W + '/hd.img' + dos.OFF, W + '/c/' + n, '::/')

if EMU == '86box':
    rig = os.path.dirname(os.path.abspath(__file__)) + '/../common/run.sh'
    r = subprocess.run([rig, '-e', '86box', '-t', '900', '-r', '-i', '-c', os.path.dirname(dos.IMG) + '/86box/86box.cfg',
                        W + '/hd.img', W + '/c/T.BAT'], capture_output=True, text=True,
                       env=dict(os.environ, ROMS=os.environ.get('ROMS', '/home/claude/roms-6.0')))
    out = [l for l in r.stdout.splitlines() if 'passes=' in l]
    print(MODE, EMU, out[0] if out else r.stdout[-400:] + r.stderr[-400:])
    sys.exit(0)

q = dos.Q(W)
try:
    if MODE == 'text': q.wait('AWE32 options', 300)
    else:
        q.wait('GO', 300); time.sleep(8)
    q.key(*['down'] * 12, *['up'] * 12, gap=0.25)
    time.sleep(5); q.key('esc')
    for _ in range(40):                           # slow frames queue the keys: Esc again every 15 s
        time.sleep(5)
        if 'ALLDONE' in q.screen(): break
        if _ % 3 == 2: q.key('esc')
    q.cmd('screendump %s/end.ppm' % W)
finally:
    q.quit()
r = dos.mtype(W, 'SBPROF.TXT').strip()
print(MODE, EMU, r or 'no SBPROF.TXT')
