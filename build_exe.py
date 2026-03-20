"""Build ESP32LayoutSync.exe from detect_layout.py"""

import PyInstaller.__main__
import os
import shutil

SCRIPT = "detect_layout.py"
NAME = "ESP32LayoutSync"
DIST = "dist"

if __name__ == "__main__":
    # Clean previous build
    for d in ("build", DIST, f"{NAME}.spec"):
        if os.path.isdir(d):
            shutil.rmtree(d)
        elif os.path.isfile(d):
            os.remove(d)

    PyInstaller.__main__.run([
        SCRIPT,
        "--onefile",
        "--noconsole",
        "--name", NAME,
        "--hidden-import", "pystray._win32",
    ])

    exe = os.path.join(DIST, f"{NAME}.exe")
    if os.path.exists(exe):
        size_mb = os.path.getsize(exe) / (1024 * 1024)
        print(f"\nDone: {exe} ({size_mb:.1f} MB)")
    else:
        print("\nBuild failed!")
