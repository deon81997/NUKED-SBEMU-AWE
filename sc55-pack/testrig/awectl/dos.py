#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later - part of NUKED SB-EMU (testrig/awectl, beta.134-awe.3)
"""dos.py ZIP [menu|sound|all] - AWE Control / AWEUTIL settings in DOS (QEMU, store-dos71, HIMEM + HDPMI32I).
menu:  SETTINGS > AWE32 options driven by keys (reverb Plate, chorus Feedback Chorus, reverb level 50, chorus level 0,
       bass +12, treble -6), screenshots, save, reload, SBOPTS.TXT line, SC55.BAT start line ("AWE Control: ..."), then
       SBEMU run again with /AWEBASS:0 /AWER:100 (the resident one says "AWE32: ..." = applied at once).
sound: 86Box PII-450 (snd86.sh), one boot per setting, /AWE:620 /AWEMPU:GM, MIDPLAY avmidi 02.mid 20 s -> WAV;
       band levels vs the default run (bass, treble), reverb tail after the song (levels 0 vs 100), Delay vs Hall 2.
Out: /tmp/awectl/*; last line PASS/FAIL."""
import os, shutil, socket, subprocess, sys, time, zipfile, wave
import numpy as np
W = '/tmp/awectl'; IMG = os.environ.get('DOS71', '/home/claude/vms/dos71/msdos71.img')
ROM = os.environ.get('AWEROM', '/home/claude/tmp/p52/NUKEDSB/FILES/ROMS/AWE32.RAW')
MID = os.path.dirname(os.path.abspath(__file__)) + '/../../upstream/Nuked-SC55/test/integration/avmidi/02.mid'
OFF = '@@32256'
BASE = '/A:220 /I:5 /D:1 /H:5 /T:6 /P:330 /AWE:620 /AWEMPU:GM'

def sh(*a): subprocess.run(a, check=True)

def build(zp, d, tbat):
    shutil.rmtree(d, ignore_errors=True); os.makedirs(d + '/c')
    zipfile.ZipFile(zp).extractall(d + '/c')
    shutil.copy(ROM, d + '/c/NUKEDSB/FILES/ROMS/AWE32.RAW')
    shutil.copy(MID, d + '/c/T.MID')
    open(d + '/c/T.BAT', 'w', newline='\r\n').write(tbat)
    open(d + '/c/AUTOEXEC.BAT', 'w', newline='\r\n').write('@ECHO OFF\nPATH C:\\DOS;C:\\SC55\nCALL C:\\T.BAT\n')
    shutil.copy(IMG, d + '/hd.img')
    for n in ('NUKEDSB', 'T.BAT', 'AUTOEXEC.BAT', 'T.MID'): sh('mcopy', '-o', '-s', '-i', d + '/hd.img' + OFF, d + '/c/' + n, '::/')

class Q:
    def __init__(s, d):
        s.d = d
        s.p = subprocess.Popen(['qemu-system-i386', '-machine', 'pc', '-cpu', 'pentium3', '-m', '64', '-vga', 'std',
            '-display', 'none', '-drive', 'file=%s/hd.img,format=raw,if=ide,cache=writeback' % d, '-boot', 'c',
            '-audiodev', 'wav,id=snd,path=%s/out.wav,timer-period=2000' % d, '-device', 'AC97,audiodev=snd',
            '-monitor', 'unix:%s/mon,server,nowait' % d], stdout=open(d + '/qemu.log', 'w'), stderr=subprocess.STDOUT)
        for _ in range(50):
            try: s.m = socket.socket(socket.AF_UNIX); s.m.connect(d + '/mon'); break
            except OSError: time.sleep(0.2)
        s.cmd('info status')
    def cmd(s, c):
        s.m.sendall((c + '\n').encode()); time.sleep(0.15); s.m.settimeout(0.3)
        try:
            while s.m.recv(65536): pass
        except OSError: pass
    def screen(s):
        f = s.d + '/scr.bin'
        if os.path.exists(f): os.remove(f)
        s.cmd('pmemsave 0xb8000 4000 "%s"' % f)
        for _ in range(20):
            if os.path.exists(f) and os.path.getsize(f) == 4000: break
            time.sleep(0.1)
        b = open(f, 'rb').read()
        return '\n'.join(bytes(b[r * 160 + c * 2] for c in range(80)).decode('cp437') for r in range(25))
    def wait(s, txt, secs=120):
        t = time.time()
        while time.time() - t < secs:
            sc = s.screen()
            if txt in sc: return sc
            time.sleep(0.5)
        raise SystemExit('timeout waiting for %r\n%s' % (txt, s.screen()))
    def key(s, *ks, gap=0.35):   # keypad arrows (gray arrows arrive twice in QEMU's DOS)
        kp = {'down': 'kp_2', 'up': 'kp_8', 'left': 'kp_4', 'right': 'kp_6'}
        for k in ks: s.cmd('sendkey ' + kp.get(k, k)); time.sleep(gap)
    def shot(s, name):
        sc = s.screen(); open('%s/%s.txt' % (s.d, name), 'w').write(sc)
        s.cmd('screendump %s/%s.ppm' % (s.d, name)); time.sleep(0.5)
        subprocess.run(['convert', '%s/%s.ppm' % (s.d, name), '%s/%s.png' % (W, name)])
        return sc
    def quit(s): s.cmd('quit'); time.sleep(1); s.p.kill()

def mtype(d, src):
    return subprocess.run('mtype -i %s/hd.img%s ::/%s | tr -d "\\r"' % (d, OFF, src), shell=True, capture_output=True,
                          text=True, errors='replace').stdout

def menu():
    d = W + '/menu'; ok = True
    build(ZIP, d, r'''@ECHO OFF
C:
CD \NUKEDSB
CALL SETUP C > NUL
ECHO %s /FOO:BAR> C:\SC55\SBOPTS.TXT
C:\HDPMI\HDPMI32I.EXE -r > NUL
CD \SC55
SBSET.EXE C:\SC55 /PAGE:AWE
COPY C:\SC55\SBOPTS.TXT C:\OPTS.TXT > NUL
SBSET.EXE C:\SC55 /PAGE:AWE
CALL C:\SC55\SC55.BAT > C:\SB.TXT
SBEMU.EXE /AWEBASS:0 /AWER:100 > C:\RERUN.TXT
ECHO ALLDONE
''' % BASE)
    q = Q(d)
    try:
        q.wait('AWE32 options', 240); time.sleep(1); sc = q.shot('dos-1-awepage-before')   # (awe.5: the title shows before the rows)
        for t in ('Effects and tone', 'Hall 2 (default)', 'Chorus 3 (default)', '100 (default)', '0 dB (flat, default)'):
            ok &= t in sc; print('before:', t, t in sc)
        q.key(*['down'] * 5)                      # On, Port, RAM, ROM, Reverb + chorus -> Reverb type
        q.key('right')                            # Hall 2 -> Plate
        q.key('down', 'right', 'right')           # Chorus 3 -> Feedback Chorus
        q.key('down', *['left'] * 5)              # reverb level 100 -> 50
        q.key('down', *['left'] * 10)             # chorus level 100 -> 0
        q.key('down', *['right'] * 6)             # bass 0 -> +12
        q.key('down', *['left'] * 3)              # treble 0 -> -6
        sc = q.shot('dos-2-awepage-set')
        for t in ('Plate', 'Feedback Chorus', '50', '0 (off)', '+12 dB', '-6 dB'): ok &= t in sc; print('set:', t, t in sc)
        q.key('esc'); q.key('s'); time.sleep(2)
        for _ in range(12):                       # Esc until SBSET quits and the second one shows the page again
            sc = q.screen()
            if 'AWE32 options' in sc: break
            q.key('y' if 'Save them before leaving' in sc else 'esc'); time.sleep(5)
        sc = q.wait('AWE32 options', 60); q.shot('dos-3-awepage-reload')
        for t in ('Plate', 'Feedback Chorus', '+12 dB', '-6 dB', '0 (off)'): ok &= t in sc; print('reload:', t, t in sc)
        q.key('esc')
        t0 = time.time()
        while 'ALLDONE' not in q.screen() and time.time() - t0 < 300: time.sleep(1)
        fin = q.shot('dos-4-rerun')   # the resident SBEMU prints to the console (not to the re-run's redirected output)
    finally:
        q.quit()
    line = mtype(d, 'OPTS.TXT').strip(); print('SBOPTS.TXT:', line)
    for t in ('/AWEREV:5', '/AWECHO:4', '/AWER:50', '/AWEC:0', '/AWEBASS:12', '/AWETREB:-6', '/AWE:620', '/AWEMPU:GM', '/FOO:BAR'):
        r = (' ' + t + ' ') in ' ' + line + ' '; ok &= r; print('line has', t, r)
    sb = mtype(d, 'SC55/SBLOG.TXT') + mtype(d, 'SB.TXT')
    ctl = [l for l in sb.splitlines() if 'AWE Control' in l]; print('start:', ctl[:1])
    ok &= any('reverb Plate 50%, chorus Feedback Chorus 0%, bass +12 dB, treble -6 dB' in l for l in ctl)
    rl = [l.strip() for l in fin.splitlines() if 'changed from' in l]; print('re-run:', rl)
    ok &= any('/AWER changed from 50 to 100' in l for l in rl) and any('/AWEBASS changed from 12 to 0' in l for l in rl)
    rr = mtype(d, 'RERUN.TXT'); cur = {l.split(':')[0].strip(): l.split(':', 1)[1].strip() for l in rr.splitlines() if l.startswith('/AWE')}
    print('current settings:', cur)
    ok &= cur.get('/AWER') == '100' and cur.get('/AWEBASS') == '0' and cur.get('/AWEREV') == '5' and cur.get('/AWETREB') == '-6'
    open(W + '/menu.log', 'w').write('line: %s\nstart: %s\nrerun: %s\n' % (line, ctl, rl))
    return ok

CASES = [('def', '', ''), ('bass12', '/AWEBASS:12', ''), ('treb-12', '/AWETREB:-12', ''), ('rv0', '/AWER:0 /AWEC:0', ''),
         ('delay', '/AWEREV:6', ''), ('live', '', 'SBEMU.EXE /A220 /I5 /D1 /H5 /T6 /P330 /AWE:620 /AWEMPU:GM /AWEBASS:12 > NUL')]   # live: the resident SBEMU takes it at once (same line + the change, as SC55.BAT runs it)
def readwav(path):
    """PCM16 or float32 (OpenAL's wave backend writes WAVE_FORMAT_EXTENSIBLE float) -> mono int16-scale, rate"""
    import struct
    b = open(path, 'rb').read(); i = 12; fmt = None; data = b''
    while i + 8 <= len(b):
        cid, sz = b[i:i + 4], struct.unpack('<I', b[i + 4:i + 8])[0]
        if cid == b'fmt ': fmt = struct.unpack('<HHIIHH', b[i + 8:i + 24])
        if cid == b'data': data = b[i + 8:i + 8 + sz]; break
        i += 8 + sz + (sz & 1)
    ch, rate, bits = fmt[1], fmt[2], fmt[5]
    x = np.frombuffer(data[:len(data) // (bits // 8) * (bits // 8)], '<f4' if bits == 32 else '<i2').astype(float)
    if bits == 32: x = x * 32768
    return x[:len(x) // ch * ch].reshape(-1, ch).mean(1), rate

def bands(a, r):
    nz = np.nonzero(np.abs(a) > 50)[0]   # (beta.134-awe.3 made the built-in GM map quieter: peaks ~5000)
    if len(nz) < r: return None
    x = a[nz[0]:nz[-1]]; f = np.fft.rfftfreq(len(x), 1 / r); p = np.abs(np.fft.rfft(x * np.hanning(len(x)))) ** 2
    b = lambda lo, hi: 10 * np.log10(p[(f >= lo) & (f < hi)].sum() + 1)
    tail = a[nz[-1]: nz[-1] + r // 2]   # the 0.5 s after the last loud sample: reverb tail
    return dict(low=b(40, 120) - b(500, 2000), high=b(8000, 16000) - b(500, 2000), tail=10 * np.log10((tail ** 2).mean() + 1),
                lvl=10 * np.log10((x ** 2).mean() + 1))

def sound():
    """86Box (snd86.sh): the WAV checks + SBDIAG AWE32 % per case"""
    ok = True; res = {}; cpu = {}
    for n, e, after in [c for c in CASES if not os.environ.get('ONLY') or c[0] in os.environ['ONLY'].split(',')]:
        out = subprocess.run(['bash', os.path.dirname(os.path.abspath(__file__)) + '/snd86.sh', n, ZIP, e],
                             env=dict(os.environ, AFTER=after or 'REM'), capture_output=True, text=True).stdout
        print(out.strip())
        a, r = readwav('/tmp/snd86/%s/out.wav' % n)
        res[n] = bands(a, r); print(n, res[n])
        dg = open('/tmp/snd86/%s/DIAG.TXT' % n, errors='replace').read()
        cpu[n] = [l.strip() for l in dg.splitlines() if 'AWE32 needs' in l or 'of the CPU' in l]
        if res[n] is None: print('FAIL no sound in', n); return False
    d = res['def']
    def chk(c, t):
        nonlocal ok; ok &= c; print(('ok   ' if c else 'FAIL ') + t)
    chk(res['bass12']['low'] - d['low'] > 4, 'bass +12: low band %+.1f dB vs default' % (res['bass12']['low'] - d['low']))
    # (bass > 4 dB, not the shelf's +11: +12 dB on this loud song clips the mix at full scale, as a real card's output would: the high band rises a little)
    chk(res['treb-12']['low'] - d['low'] < 1, 'treble -12: low band unchanged (%+.1f)' % (res['treb-12']['low'] - d['low']))
    chk(d['high'] - res['treb-12']['high'] > 6, 'treble -12: high band %+.1f dB' % (res['treb-12']['high'] - d['high']))
    chk(d['tail'] - res['rv0']['tail'] > 6, 'reverb/chorus level 0: tail %+.1f dB vs 100' % (res['rv0']['tail'] - d['tail']))
    chk(abs(res['delay']['tail'] - d['tail']) > 1 or abs(res['delay']['lvl'] - d['lvl']) > 0.3,
        'Delay vs Hall 2: tail %+.1f dB, level %+.2f dB' % (res['delay']['tail'] - d['tail'], res['delay']['lvl'] - d['lvl']))
    chk(abs(res['live']['low'] - res['bass12']['low']) < 1, 'live re-run /AWEBASS:12 = /AWEBASS:12 at start: low band %+.1f vs %+.1f dB' % (res['live']['low'] - d['low'], res['bass12']['low'] - d['low']))
    for n in cpu: print('cpu', n, cpu[n])
    open(W + '/sound.log', 'w').write(repr(res) + '\n' + repr(cpu))
    return ok

if __name__ == '__main__':
    ZIP = sys.argv[1]; what = sys.argv[2] if len(sys.argv) > 2 else 'all'
    os.makedirs(W, exist_ok=True)
    ok = True
    if what in ('menu', 'all'): ok &= menu()
    if what in ('sound', 'all'): ok &= sound()
    print('PASS' if ok else 'FAIL')
    sys.exit(0 if ok else 1)
