# pycangui-ethercat

[![CI](https://github.com/davhodg/pycangui-ethercat/actions/workflows/ci.yml/badge.svg)](https://github.com/davhodg/pycangui-ethercat/actions/workflows/ci.yml)
[![release](https://img.shields.io/github/v/release/davhodg/pycangui-ethercat)](https://github.com/davhodg/pycangui-ethercat/releases)
![platform](https://img.shields.io/badge/platform-Windows%20%7C%20Linux-lightgrey)
![license](https://img.shields.io/badge/license-GPL--3.0--or--later-green)

EtherCAT for [pycangui](https://github.com/davhodg/pycangui): a plugin that scans an EtherCAT
ring, sets the slaves' states, reads and writes their objects by CoE (CANopen over EtherCAT), and
runs their process data.

A commissioning and diagnostic tool, not a motion controller. On Windows frames go out through
Npcap, which works with almost any network adapter, USB dongles included, but does not hold the
steady 1 ms cycle that cyclic synchronous modes and distributed clocks need.

**Early work.** What there is now: choose an adapter, scan, set states, read and write objects,
and run the process data -- mapped from the slaves' PDO assignments, sent every few milliseconds
by the helper's own thread, its values shown live and its outputs set by hand. Each slave a scan
finds is also a device in pycangui's device lists, its process data read and written through the
cycle and the rest of its objects by SDO, ready for the CiA 402 plugin to drive. The object
dictionary from the slave comes next.

## How it works

The plugin's pane talks to a helper, a small program of its own, which owns the network card.
pycangui starts it when the pane is first shown and stops it with the plugin or the window, so
nothing is left holding the adapter.

## Installing

In pycangui, *Manage plugins*, *Check for plugins*, or install the zip from the
[releases](https://github.com/davhodg/pycangui-ethercat/releases). One zip serves Windows and
Linux, on x86-64 and ARM64: it carries the helper for each, and runs the one for the computer's
own processor -- on Windows on ARM the ARM64 one, as Npcap there has no x64 DLLs, even where
pycangui itself runs as x64.

It needs pycangui with plugin API 3, which is in the release after 0.6.2; until then, pycangui
from master. On Windows, install [Npcap](https://npcap.com) as well; the pane says so if it is
missing. On Linux the helper needs root or `CAP_NET_RAW` to open an adapter, and glibc 2.35 or
later.

## Contributing

Setting up, the tests and making a release are in [CONTRIBUTING.md](CONTRIBUTING.md).

## Safety notice

This plugin puts slaves into Op and runs their process data, which sets outputs and drives
acting. pycangui's [safety notice](https://github.com/davhodg/pycangui#safety-notice) applies:
know what every slave on the ring will do before you start it, and keep a way to stop the
equipment within reach.

If you find the plugin doing something unsafe -- writing to a slave without being asked, or not
stopping what it says it stopped -- open an issue.

## Licence

GPL-3.0-or-later: see [LICENSE](LICENSE) and [NOTICE](NOTICE). The helper links SOEM, which is
GPLv3. pycangui itself is Apache-2.0 and never ships this plugin.

EtherCAT® is a registered trademark and patented technology, licensed by Beckhoff Automation
GmbH, Germany. This project is not affiliated with Beckhoff or the EtherCAT Technology Group.
