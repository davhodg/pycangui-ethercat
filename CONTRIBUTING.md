# Contributing to pycangui-ethercat

Bug reports, fixes and features are welcome. The plugin follows
[pycangui's policy](https://github.com/davhodg/pycangui/blob/master/CONTRIBUTING.md#policy):
open an issue before a large change, one change per pull request, a test with every change, and
nothing that can disturb equipment without asking first -- which here means a ring and its
slaves. Security problems go through [SECURITY.md](SECURITY.md), not a public issue.

Where it differs from pycangui:

- **No changelog.** A release's notes are made from what was merged since the last one.
- **Licensing.** The helper links SOEM, which is GPLv3, so the plugin is GPL-3.0-or-later and
  contributions are made under that licence. Every source file starts with its SPDX licence line.
- **C.** The helper follows the project's C coding standard: fixed-width types, state in a
  context, no allocation, MISRA C:2023 deviations noted where they are made.

## How it is made

```
pycangui  <-- plugin API -->  plugin (Python: the pane)
                                  |
                                  |  local socket, 127.0.0.1 only  (docs/PROTOCOL.md)
                                  v
                              helper (C, its own program)  -- SOEM --> Npcap / raw socket --> NIC
```

- `helper/`: the helper in C. `ecat_helper.c` is the protocol, a line in and an answer out, with
  no socket. `ecat_port.h` is everything the helper asks of the ring, with
  `ecat_port_soem.c` and `ecat_port_fake.c` behind it.
- `tests_c/`: the protocol against the scripted ring.
- `ethercat/`: the plugin, as pycangui loads it: `pane.py` the pane, `ring.py` the helper and
  what its answers said about the ring, `devices.py` each slave as a pycangui device.
- `tests/`: the helper as a running program, and the plugin in a pycangui window, both over
  the scripted ring.
  `test_with_cia402.py` drives the scripted drive from the CiA 402 plugin, which it takes
  from a [pycangui-cia402](https://github.com/davhodg/pycangui-cia402) checkout beside this
  one (or `PYCANGUI_CIA402`), and skips without one.

## Setting up

```
git clone --recurse-submodules https://github.com/davhodg/pycangui-ethercat
python -m venv .venv
.venv/Scripts/python -m pip install -r requirements-dev.txt
.venv/Scripts/python build/build.py
.venv/Scripts/python -m pytest -n auto
.venv/Scripts/python -m ruff check .
.venv/Scripts/python -m ruff format .
```

On Linux the folder is `.venv/bin` rather than `.venv/Scripts`. pycangui, a test dependency, is
taken from its master branch.

`build/build.py` builds two helpers and runs the C tests:

- `ecat_helper`, over SOEM, which the plugin ships, named for the processor it is built for:
  `ecat_helper-x86_64.exe`, `ecat_helper-arm64` and so on;
- `ecat_helper_fake`, over a scripted ring of two slaves, which the tests use.

Both go into `ethercat/bin`, built for the computer's own processor. On Windows it uses MSVC,
found with vswhere; on Linux, gcc. Both treat warnings as errors. SOEM carries Npcap's import
libraries for x86 and x64 only, so on Windows on ARM they are made from `helper/npcap/*.def`.

## Continuous integration

`.github/workflows/ci.yml` builds the helpers, runs the C tests, the lint and the Python tests
on every push: the latest Python on Windows and Linux, Windows on ARM included, and the oldest
Linux runners, x86-64 and ARM64, whose helpers are the ones a release ships, so that they run on
any glibc from 2.35 on. On Windows on ARM a failing Python test run is let through, as PySide6
misbehaves there; the C tests still have to pass.

## Releasing

1. Set `VERSION` in `ethercat/plugin.py`, commit and push.
2. Push a tag `v<VERSION>`. The CI builds and tests the helpers on Windows and Linux and makes
   the release with the zip (`build/pack.py`).
3. Write `plugins.json` from that zip, and commit it:

   ```
   gh release download v<VERSION> --pattern "*.zip" --dir dist
   .venv/Scripts/python build/pack.py --list dist/ethercat-<VERSION>.zip
   ```
