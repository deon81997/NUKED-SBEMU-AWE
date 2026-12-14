#!/bin/sh
# Builds test/harness_ref: the same harness driving 86Box's snd_emu8k.c.
# 86Box source is GPL-2; it is fetched into $DL, never committed here.
set -e
HERE=$(cd "$(dirname "$0")" && pwd)
DL=${DL:-/tmp/dl/86box}
# Pinned: the 86Box EMU8000 this engine was ported from (2026-11-20). 86Box master since then renders on a worker
# thread (snd_worker.h) and carries the measured "AWE32Emu" reverb/chorus, which awe/synth/test/fxspec.py checks instead.
REF86=${REF86:-82ec4c0652e0ae7c8a0fbc2e4906ddbbdeb2eafd}
if [ ! -d "$DL/.git" ]; then
  git clone -q --depth 1 --filter=blob:none --sparse https://github.com/86Box/86Box "$DL"
  git -C "$DL" sparse-checkout set src/sound src/include/86box
fi
if [ "$(git -C "$DL" rev-parse HEAD)" != "$REF86" ]; then
  git -C "$DL" cat-file -e "$REF86" 2>/dev/null || git -C "$DL" fetch -q --depth 1 origin "$REF86"
  git -C "$DL" checkout -q "$REF86"
fi
cp "$DL/src/include/86box/snd_emu8k.h" "$HERE/ref86box/inc/86box/"
# 86Box bug: the mix pointer only advances on samples where the voice has
# volume, so a voice silent for k samples lands k samples early in that
# chunk. Patch a copy so the reference is sample-aligned.
sed -e 's|(\*buf++) += (dat \* emu_voice->vol_l) >> 8;|buf[(pos - emu8k->pos) * 2] += (dat * emu_voice->vol_l) >> 8;|' \
    -e 's|(\*buf++) += (dat \* emu_voice->vol_r) >> 8;|buf[(pos - emu8k->pos) * 2 + 1] += (dat * emu_voice->vol_r) >> 8;|' \
    "$DL/src/sound/snd_emu8k.c" > "$HERE/ref86box/snd_emu8k_fixed.c"
grep -q 'buf\[(pos - emu8k->pos) \* 2 + 1\]' "$HERE/ref86box/snd_emu8k_fixed.c" || { echo "86Box patch failed"; exit 1; }
${CC:-cc} -O2 -std=gnu11 -DREF86 -I"$HERE/ref86box/inc" -I"$HERE/.." -w \
  "$HERE/harness.c" "$HERE/ref86box/glue.c" "$HERE/ref86box/snd_emu8k_fixed.c" -lm -o "$HERE/harness_ref"
echo built "$HERE/harness_ref"
