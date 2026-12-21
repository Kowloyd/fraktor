#!/usr/bin/env python3
"""FRAKTOR (c) fiftONE3 — checks FactoryPresetData.cpp against ParamTable.h
(unknown ids, unknown choice texts, unknown mod-target names, out-of-range values)."""
import re, os, sys
here = os.path.dirname(os.path.abspath(__file__)); root = os.path.join(here, "..")
tbl = open(os.path.join(root, "Source/Parameters/ParamTable.h")).read()
divs = re.search(r'#define FRAKTOR_DIVISIONS "([^"]*)"', tbl).group(1)
specs = {}
# expand the per-channel / per-band macros textually for the ids we need
def add(i, name, kind, mn, mx, choices, mod):
    specs[i] = dict(name=name, kind=kind, min=float(mn.rstrip('f')), max=float(mx.rstrip('f')), choices=choices, mod=mod)
xre = re.compile(r'X\((\w+),\s*("(?:[^"\\]|\\.)*"(?:\s*\w+\s*"[^"]*")*)\s*,\s*("(?:[^"]*)"(?:\s*#?\w+\s*"[^"]*")*)\s*,\s*(\w)\s*,\s*([-\d.f]+)\s*,\s*([-\d.f]+)\s*,\s*([-\w.f]+)\s*,\s*([-\w.f]+)\s*,\s*(FRAKTOR_DIVISIONS|FRAKTOR_MODTARGETS|"[^"]*")\s*,\s*(\d)\)')
def strcat(s, subs):
    for k, v in subs.items(): s = s.replace(k, v)
    return "".join(re.findall(r'"([^"]*)"', s))
for m in xre.finditer(tbl):
    e, ids, nm, kind, mn, mx, de, ce, ch, mod = m.groups()
    ch = divs if ch == "FRAKTOR_DIVISIONS" else ("@MODTARGETS" if ch == "FRAKTOR_MODTARGETS" else ch.strip('"'))
    if '" ch "' in ids or '" bn "' in ids or "#N" in ids or '" ch' in ids:
        continue
    add(strcat(ids, {}), strcat(nm, {}), kind, mn, mx, ch, mod == "1")
# motion + band expansions
mot = re.search(r'#define FRAKTOR_MOTION_CHANNEL\(X, CH, ch, ON\)(.*?)FRAKTOR_MOTION_DEST\(X, CH, ch, 1\)', tbl, re.S).group(1)
for L, l in zip("ABCD", "abcd"):
    for m in xre.finditer(mot.replace('Motion##CH##', 'Motion' + L)):
        e, ids, nm, kind, mn, mx, de, ce, ch, mod = m.groups()
        ch = divs if ch == "FRAKTOR_DIVISIONS" else ch.strip('"')
        add(strcat(ids.replace('" ch "', l), {}), strcat(nm.replace('" #CH "', ' ' + L + ' '), {}), kind, mn, mx, ch, False)
    for n in range(1, 9):
        specs[f"motion_{l}_d{n}_target"] = dict(kind="C", choices="@MODTARGETS", min=0, max=255, mod=False, name="")
        specs[f"motion_{l}_d{n}_depth"] = dict(kind="F", choices="", min=-100, max=100, mod=False, name="")
band = re.search(r'#define FRAKTOR_BAND_PARAMS\(X, BN, bn\)(.*?)#define FRAKTOR_MB_PARAMS', tbl, re.S).group(1)
for B, b in (("Low","low"),("Mid","mid"),("High","high")):
    for m in xre.finditer(band.replace('Band##BN##', 'Band' + B)):
        e, ids, nm, kind, mn, mx, de, ce, ch, mod = m.groups()
        add(strcat(ids.replace('" bn "', b), {}), strcat(nm.replace('" #BN "', ' ' + B + ' '), {}), kind, mn, mx, ch.strip('"'), mod == "1")
modnames = {v["name"] for v in specs.values() if v["mod"] and v["kind"] == "F"}
data = open(os.path.join(root, "Source/Presets/FactoryPresetData.cpp")).read()
errors = 0; count = 0
for m in re.finditer(r'\{ "([^"]+)", "([^"]+)", "([^"]*)", (-?\d+) \}', data):
    count += 1
    for kv in m.group(3).split(";"):
        k, v = kv.split("=", 1)
        s = specs.get(k)
        if s is None: print("unknown id", k, "in", m.group(1)); errors += 1; continue
        if v.startswith("@"):
            t = v[1:]
            ok = (t in modnames) if s["choices"] == "@MODTARGETS" else (t in s["choices"].split("|"))
            if not ok: print("bad choice", k, t, "in", m.group(1)); errors += 1
        else:
            x = float(v)
            if not (s["min"] <= x <= s["max"]): print("out of range", k, x, "in", m.group(1)); errors += 1
print(f"{count} presets, {len(specs)} params parsed, {errors} errors")
sys.exit(1 if errors else 0)
