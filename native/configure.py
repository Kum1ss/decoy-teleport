"""
configure.py for DecoyTeleport — Metamod:Source CS2 plugin.

Usage (mirrors Pisex/cs2-vip):
  mkdir build && cd build
  python3 ../configure.py -s cs2 --targets x86_64 --enable-optimize \
      --hl2sdk-root   <path>  \
      --mms-path      <path>  \
      --hl2sdk-manifests <path>

The MMS loader (metamod-source/loader/) registers --sdks / --hl2sdk-root /
--mms-path / --hl2sdk-manifests / --targets automatically via run.PrepareBuild.
"""

import sys, os

sys.path.insert(0, os.path.join(os.path.dirname(os.path.realpath(__file__)),
                                '..', 'metamod-source', 'loader'))

from ambuild2 import run
run.PrepareBuild(sourcePath=os.path.dirname(os.path.realpath(__file__)))
