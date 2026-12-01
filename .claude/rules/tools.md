---
paths:
  - "tools/**"
---

# Tools and host tests (`tools/`)

- **Python:** standard library only (3.x). Run tests as scripts: `python3 tools/dasai/test_gen_dasai.py`. Tests are plain `assert` functions named `test_*`, with an `if __name__ == "__main__"` runner that prints `all ok`.
- **C++ host tests:** pure logic headers in `code/` (`dasai_codec.h`, `buzzer_seq.h`, `nav_beep.h`) must stay free of Arduino includes so they compile on the host. Tests are assert-based, e.g. `g++ -std=c++17 -Wall -o /tmp/t tools/test_beep_logic.cpp && /tmp/t`, and print an `... ok` line.
- **Test first:** new pure logic gets a failing test before the implementation.
- **Generated files** (`code/dasai_frames.h`) are never edited by hand. Change `tools/dasai/clips.json` and rerun `gen_dasai.py`; commit both.
- **Shared formats:** the dasai frame wire format lives in `dasai_codec.h` and `gen_dasai.py` together; change both and keep their golden-vector tests in sync.
