# SPDX-FileCopyrightText: 2026 OpenFX contributors
# SPDX-License-Identifier: GPL-2.0-or-later

"""Check every translation in data/locale against en-US.ini (the template).

Usage: python build-aux/check-locales.py [locale dir]   (default: data/locale)
Errors (exit 1): bad file name, not UTF-8, malformed line (incl. an unescaped " inside a text),
duplicate key, key not in en-US.
Warnings: keys missing from a translation (OBS shows the English text for those).
"""

import pathlib
import re
import sys

# OBS ends a text at the first unescaped quote, so a stray " would silently cut the text short.
LINE = re.compile(r'^([A-Za-z0-9_.]+)="((?:[^"\\]|\\.)*)"$')
NAME = re.compile(r"^[a-z]{2,3}-([A-Z]{2}|[0-9]{3})\.ini$")  # OBS locale codes: sk-SK, pt-BR, zh-TW, es-419


def parse(path, errors):
    keys = {}
    try:
        text = path.read_text(encoding="utf-8-sig")
    except UnicodeDecodeError:
        errors.append(f"{path.name}: not UTF-8 encoded")
        return keys
    except OSError as e:  # missing file, a folder named *.ini, no permission
        errors.append(f"{path}: cannot read ({e.strerror})")
        return keys
    for n, raw in enumerate(text.splitlines(), 1):
        line = raw.strip()
        if not line or line.startswith("#"):
            continue
        m = LINE.match(line)
        if not m:
            hint = ' (a " inside the text must be written \\")' if line.count('"') > 2 else ""
            errors.append(f'{path.name}:{n}: expected Key="Value"{hint}, got: {raw}')
        elif m.group(1) in keys:
            errors.append(f"{path.name}:{n}: duplicate key {m.group(1)}")
        else:
            keys[m.group(1)] = n
    return keys


def main():
    folder = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else "data/locale")
    errors = []
    reference = parse(folder / "en-US.ini", errors)
    if not reference and not errors:
        errors.append(f"{folder / 'en-US.ini'}: no keys")
    # Without the template every key of every translation would show as unknown, so skip them.
    for path in sorted(folder.glob("*.ini")) if reference else []:
        if path.name == "en-US.ini":
            continue
        if not NAME.match(path.name):
            errors.append(f"{path.name}: name must be an OBS locale code, e.g. sk-SK.ini or pt-BR.ini")
        keys = parse(path, errors)
        for key, n in keys.items():
            if key not in reference:
                errors.append(f"{path.name}:{n}: unknown key {key} (not in en-US.ini)")
        missing = [k for k in reference if k not in keys]
        status = f"{len(reference) - len(missing)}/{len(reference)} translated"
        if missing:  # list names only when few are left, a fresh translation would print everything
            status += f"; {len(missing)} shown in English" + (f": {', '.join(missing)}" if len(missing) <= 10 else "")
        print(f"{path.name}: {status}")
    for e in errors:
        print(f"ERROR {e}")
    return 1 if errors else 0


if __name__ == "__main__":
    sys.exit(main())
