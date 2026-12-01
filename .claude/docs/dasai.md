# Dasai idle animation

A Mochi-Dasai style animated face used as the idle face.

## Runtime
`display_dasai.cpp`: holds the idle expression (first frame of the idle clip) for `DASAI_IDLE_DELAY_MS`, then plays a random reaction clip at `DASAI_FPS`, then returns to the idle expression. `dasaiTrigger(clipId)` starts a chosen reaction (hook for a future button; not wired). Frames are decoded one at a time into a 1 KB buffer and drawn with `drawBitmap`.

## Data pipeline
- Source frames: external folder of 128x64 `frame_NNNNN.h` files (not committed; originally `/Users/rendy/Downloads/hinhdongesp32/frames`, 772 frames, 24 FPS).
- `tools/dasai/clips.json`: list of clips (`name`, `role` = `idle` or `reaction`, inclusive `frames` range). Exactly one idle clip; any number of reactions.
- `tools/dasai/gen_dasai.py` turns frames + manifest into `code/dasai_frames.h` (delta + RLE, one keyframe per clip). It exits non-zero when data exceeds the budget or a clip's first/last frame is more than `--max-jump` (550) pixels from the idle frame (visible snap).
- `python3 tools/dasai/gen_dasai.py --frames <dir> --manifest tools/dasai/clips.json --out code/dasai_frames.h`
- `... suggest --frames <dir>` lists runs of neutral-face frames to split clips on.

## Wire format
Per frame, tokens until 1024 bytes: `t < 0x80` = literal run of `t+1` bytes XORed into the buffer; `t >= 0x80` = skip `(t - 0x80) + 1` bytes. First frame of a clip is a keyframe (buffer cleared first). Implemented in `code/dasai_codec.h` and `gen_dasai.py`.

## Add or change expressions
Edit `clips.json`, regenerate the header, run the host tests, build. Current data is about 104 KB of flash.
