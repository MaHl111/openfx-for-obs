# SPDX-FileCopyrightText: 2026 OpenFX contributors
# SPDX-License-Identifier: GPL-2.0-or-later

"""Compile every technique of OBS .effect files with fxc to catch HLSL errors before loading OBS.

Usage: python build-aux/check-effects.py data/effects/*.effect   (Windows, needs the Windows SDK)
shortcut: approximates OBS's effect->HLSL translation (strips techniques, maps sampler_state/TARGET);
it does not check the GLSL (macOS/Linux) translation.
"""

import glob
import os
import re
import subprocess
import sys
import tempfile

FXC = max(glob.glob(r"C:\Program Files (x86)\Windows Kits\10\bin\10.*\x64\fxc.exe"), default=None)


def check(path, tmp):
    src = open(path, encoding="utf-8").read()
    techs = re.findall(r"technique\s+(\w+).*?vertex_shader\s*=\s*(\w+)\(.*?pixel_shader\s*=\s*(\w+)\(", src, re.S)
    body = re.sub(r"technique\s+\w+\s*\{.*?\n\}", "", src, flags=re.S)
    body = re.sub(r"sampler_state\s+(\w+)\s*\{.*?\};", r"SamplerState \1;", body, flags=re.S)
    body = body.replace("texture2d", "Texture2D").replace(": TARGET", ": SV_Target").replace(": POSITION", ": SV_Position")
    hlsl = os.path.join(tmp, "effect.hlsl")
    open(hlsl, "w", encoding="utf-8").write(body)
    ok = True
    for name, vs, ps in techs:
        for entry, profile in ((vs, "vs_4_0"), (ps, "ps_4_0")):
            r = subprocess.run([FXC, "/nologo", "/T", profile, "/E", entry, "/Fo", os.path.join(tmp, "out"), hlsl],
                               capture_output=True, text=True)
            if r.returncode:
                ok = False
                print(f"FAIL {path} {name}/{entry}\n{r.stderr.strip()}")
    if ok:
        print(f"ok   {path} ({len(techs)} techniques)")
    return ok


if not FXC:
    sys.exit("fxc.exe not found: install the Windows SDK")
with tempfile.TemporaryDirectory() as tmp:
    results = [check(p, tmp) for arg in sys.argv[1:] for p in glob.glob(arg)]
sys.exit(0 if results and all(results) else 1)
