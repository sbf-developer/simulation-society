#!/usr/bin/env python3
"""Rebuilds the engine. You only need this if you change the C++ code.

  python build.py          this computer, with the C++ compiler you have (g++, clang++) or zig
  python build.py --all    every platform plus the browser build (needs: pip install ziglang)"""
import base64
import platform
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).parent
LIB = ROOT / "society" / "lib"
SRC = str(ROOT / "engine" / "capi.cpp")
FLAGS = ["-std=c++20", "-O2", "-ffp-contract=off", "-Wno-deprecated-enum-enum-conversion", "-Wno-deprecated-anon-enum-enum-conversion"]
TARGETS = {
    "society-linux-x64.so": "x86_64-linux-gnu.2.28", "society-linux-arm64.so": "aarch64-linux-gnu.2.28",
    "society-macos-x64.dylib": "x86_64-macos", "society-macos-arm64.dylib": "aarch64-macos",
    "society-windows-x64.dll": "x86_64-windows-gnu", "society-windows-arm64.dll": "aarch64-windows-gnu",
}
EXPORTS = ["soc_new", "soc_clone", "soc_free", "soc_step", "soc_set", "soc_unlock", "soc_event", "soc_act", "soc_reseed",
           "soc_json", "soc_buflen", "soc_bufptr", "soc_alloc", "soc_dealloc"]


def zig(*args):
    subprocess.run([sys.executable, "-m", "ziglang", "c++", *FLAGS, *args], check=True)


def native():
    arch = "arm64" if platform.machine().lower() in ("arm64", "aarch64") else "x64"
    name = {"Windows": f"society-windows-{arch}.dll", "Darwin": f"society-macos-{arch}.dylib"}.get(platform.system(), f"society-linux-{arch}.so")
    cxx = shutil.which("g++") or shutil.which("clang++")
    if cxx:
        subprocess.run([cxx, *FLAGS, "-fPIC", "-shared", SRC, "-o", str(LIB / name)], check=True)
    else:
        zig("-shared", "-s", "-target", TARGETS[name], SRC, "-o", str(LIB / name))
    print("built", name)


def everything():
    for name, target in TARGETS.items():
        zig("-shared", "-s", "-target", target, SRC, "-o", str(LIB / name))
        print("built", name)
    wasm = ROOT / "viewer" / "engine.wasm"
    zig("-target", "wasm32-wasi", "-mexec-model=reactor", "-fno-exceptions", "-s", *[f"-Wl,--export={e}" for e in EXPORTS],
        "-Wl,-z,stack-size=1048576", SRC, "-o", str(wasm))
    print("built engine.wasm", wasm.stat().st_size)
    for junk in list(LIB.glob("*.pdb")) + list(LIB.glob("*.lib")):
        junk.unlink()


if __name__ == "__main__":
    LIB.mkdir(parents=True, exist_ok=True)
    everything() if "--all" in sys.argv else native()
