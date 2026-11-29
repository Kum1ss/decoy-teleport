"""
configure.py for DecoyTeleport — Metamod:Source CS2 plugin.

Usage:
  cd native
  mkdir build && cd build
  python3 ../configure.py --sdks cs2 \
      --hl2sdk-root      /path/to/sdks-parent \
      --mms-path         /path/to/metamod-source \
      --hl2sdk-manifests /path/to/hl2sdk-manifests

The --sdks / --hl2sdk-root / --mms-path / --hl2sdk-manifests options are
registered by the MMS loader, not here.  Do NOT add them manually.
"""

import sys, os

# MMS loader must live at ../metamod-source relative to this file
# (the standard checkout layout used in GitHub Actions).
sys.path.insert(0, os.path.join(os.path.dirname(os.path.realpath(__file__)),
                                '..', 'metamod-source', 'loader'))

from ambuild2 import run
run.PrepareBuild(sourcePath=os.path.dirname(os.path.realpath(__file__)))
