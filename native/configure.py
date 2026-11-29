"""
configure.py for DecoyTeleport — Metamod:Source CS2 plugin.

Must be invoked from inside the build directory:
  mkdir build && cd build
  python3 ../configure.py --sdks cs2 --enable-optimize \
      --hl2sdk-root   <path containing hl2sdk-cs2/> \
      --mms_path      <path to metamod-source/>      \
      --hl2sdk-manifests <path to hl2sdk-manifests/>
"""

import sys, os

# Parse --mms_path from argv before anything else so we can load the MMS
# loader, which is the only source of MMSPlugin injected into AMBuildScript.
mms_path = None
for i, arg in enumerate(sys.argv):
    if arg == '--mms_path' and i + 1 < len(sys.argv):
        mms_path = sys.argv[i + 1]
    elif arg.startswith('--mms_path='):
        mms_path = arg[len('--mms_path='):]

if not mms_path:
    sys.exit('configure.py: --mms_path is required (path to metamod-source/)')

loader_path = os.path.join(mms_path, 'loader')
if not os.path.isdir(loader_path):
    sys.exit('configure.py: MMS loader not found at %s' % loader_path)

sys.path.insert(0, loader_path)

# Import run from the MMS loader — this version registers --sdks, --hl2sdk-root,
# --mms_path, --hl2sdk-manifests and injects MMSPlugin into AMBuildScript.
from ambuild2 import run
run.PrepareBuild(sourcePath=os.path.dirname(os.path.realpath(__file__)))
