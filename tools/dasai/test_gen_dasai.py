import random
import gen_dasai as g

B = 1024


def frames_sample():
    r = random.Random(1)
    f = [bytes(B), bytes([0xFF]) * B]
    f.append(f[-1])
    for _ in range(5):
        f.append(bytes(r.choice([0, 0, 0, r.randrange(256)]) for _ in range(B)))
    return f


def test_roundtrip():
    f = frames_sample()
    assert g.decode_clip(g.encode_clip(f), len(f)) == f


def test_single_frame_clip():
    f = [bytes([7]) * B]
    assert g.decode_clip(g.encode_clip(f), 1) == f


def test_golden_vector():
    assert g.encode_clip([bytes(B)]) == bytes([0xFF] * 8)
    assert g.encode_clip([bytes([0xAA]) + bytes(B - 1)]) == bytes([0x00, 0xAA] + [0xFF] * 7 + [0xFE])


def mk(clips):
    return {"clips": clips}


def test_manifest_requires_one_idle():
    f = [bytes(B)] * 3
    for clips in ([{"name": "a", "role": "reaction", "frames": [0, 1]}],
                  [{"name": "a", "role": "idle", "frames": [0, 0]},
                   {"name": "b", "role": "idle", "frames": [1, 1]}]):
        try:
            g.build_header(f, mk(clips), 10**6)
        except ValueError:
            continue
        raise AssertionError("expected ValueError")


def test_zero_reactions_ok():
    h = g.build_header([bytes(B)], mk([{"name": "idle", "role": "idle", "frames": [0, 0]}]), 10**6)
    assert "#define DASAI_CLIP_COUNT 1" in h and "#define DASAI_IDLE_CLIP 0" in h


def test_budget_exceeded_exits():
    f = frames_sample()
    try:
        g.build_header(f, mk([{"name": "idle", "role": "idle", "frames": [0, len(f) - 1]}]), 10)
    except SystemExit as e:
        assert e.code not in (0, None)
        return
    raise AssertionError("expected SystemExit")


def test_suggest_finds_neutral_frames():
    n = bytes(B)
    noise = bytes([0xFF]) * B
    f = [n, noise, noise, n, noise, n, n]
    assert g.suggest(f, threshold=10) == [(0, 0), (3, 3), (5, 6)]


def test_check_boundaries_flags_far_jumps():
    n, far = bytes(B), bytes([0xFF]) * B
    f = [n, far, n, far, n]
    ok = mk([{"name": "idle", "role": "idle", "frames": [0, 0]},
             {"name": "good", "role": "reaction", "frames": [0, 2]}])
    bad = mk([{"name": "idle", "role": "idle", "frames": [0, 0]},
              {"name": "bad", "role": "reaction", "frames": [1, 3]}])
    assert g.check_boundaries(f, ok, max_jump=100) == []
    v = g.check_boundaries(f, bad, max_jump=100)
    assert [x[0] for x in v] == ["bad", "bad"], v  # both start and end jump


if __name__ == "__main__":
    for name, fn in list(globals().items()):
        if name.startswith("test_"):
            fn()
    print("all ok")
