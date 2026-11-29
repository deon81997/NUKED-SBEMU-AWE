# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (AWE line)
# mkdiag.py OLD.zip NEW.zip (repo root): a diagnostic zip = OLD with only the rebuilt SBEMU.EXE (DOS, make) and
# SC55WM.EXE / SC55W2.EXE (Win98 helpers, build98.sh exe part) swapped in. Run with -I.
import zipfile, sys
old, new = sys.argv[1], sys.argv[2]
swap = {'NUKEDSB/FILES/SC55/SBEMU.EXE': 'sc55-pack/output/sbemu.exe',
        'NUKEDSB/FILES/WIN98/SC55WM.EXE': 'sc55-pack/win98/out/SC55WM.EXE',
        'NUKEDSB/FILES/WIN98/SC55W2.EXE': 'sc55-pack/win98/out/SC55W2.EXE'}
with zipfile.ZipFile(old) as zi, zipfile.ZipFile(new, 'w', zipfile.ZIP_DEFLATED, compresslevel=9) as zo:
    for i in zi.infolist():
        d = open(swap.pop(i.filename), 'rb').read() if i.filename in swap else zi.read(i)
        zo.writestr(i, d, compress_type=zipfile.ZIP_DEFLATED)
assert not swap, swap
print(new)
