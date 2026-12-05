# SPDX-License-Identifier: GPL-3.0-or-later
# SPDX-FileCopyrightText: 2026 davhodg
"""Which helper is run: the one named for this computer's processor."""

import sys
from types import SimpleNamespace

from ethercat import ring

EXE = ".exe" if sys.platform == "win32" else ""


def test_this_computers_processor_is_one_the_helpers_are_named_for():
    assert ring.native_machine() in {"x86_64", "arm64"}


def test_pycangui_picks_it_where_it_can():
    """Plugin API 4: app.program is there, and app.helper finds the helper by itself."""
    with_program = SimpleNamespace(program=lambda name: name, helper=None)
    assert ring.helper_name(with_program) == ring.HELPER


def test_an_older_pycangui_is_given_the_one_for_this_processor(tmp_path):
    older = SimpleNamespace(helper=None)
    (tmp_path / "bin").mkdir()
    assert ring.helper_name(older, tmp_path) == ring.HELPER, "none named: the bare name"
    named = f"{ring.HELPER}-{ring.native_machine()}"
    (tmp_path / f"{named}{EXE}").write_bytes(b"")
    assert ring.helper_name(older, tmp_path) == named
