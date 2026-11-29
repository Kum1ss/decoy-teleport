"""
configure.py for DecoyTeleport — Metamod:Source CS2 plugin.
Mirrors the pattern used by Pisex/cs2-vip and CS2Fixes.

Usage (from inside the build directory):
  mkdir build && cd build
  python3 ../configure.py --sdks cs2 --enable-optimize \
      --hl2sdk-root   <path>  \
      --mms_path      <path>  \
      --hl2sdk-manifests <path>
"""

import sys, os

try:
    from ambuild2 import run
except ImportError:
    raise Exception("AMBuild 2 is not installed. Run: pip install ambuild2")

if hasattr(run, 'api') and run.api < '2.2':
    raise Exception("AMBuild 2.2 or higher is required; please update.")

parser = run.BuildParser(sourcePath=os.path.dirname(os.path.realpath(__file__)), api='2.2')

parser.options.add_option('--hl2sdk-root',      dest='hl2sdk_root',      default=None,
    help='Path to folder containing hl2sdk-cs2')
parser.options.add_option('--mms_path',          dest='mms_path',         default=None,
    help='Path to Metamod:Source source tree')
parser.options.add_option('--hl2sdk-manifests',  dest='hl2sdk_manifests', default=None,
    help='Path to hl2sdk-manifests')
parser.options.add_option('--sdks',              dest='sdks',             default='cs2',
    help='Comma-separated list of SDKs to build against (default: cs2)')
parser.options.add_option('--enable-optimize',   dest='optimize',         action='store_true', default=False,
    help='Enable compiler optimizations')
parser.options.add_option('--enable-debug',      dest='debug',            action='store_true', default=False,
    help='Enable debug symbols')

parser.Configure()
