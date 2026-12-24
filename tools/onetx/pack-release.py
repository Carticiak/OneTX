#!/usr/bin/env python3
"""Zip the release firmware with readable names:  pack-release.py <folder> <tag> <out.zip>
<folder> holds one <radio>-<commit>.uf2|.bin per radio in fw.json. In the zip they are named
after the radio, e.g. RadioMaster-TX16S-MK3-OneTX-rc1.uf2, and fw.json gets the same names.
Keep the names short: the bootloader on .bin radios lists them in about 235 pixels in portrait."""
import glob, json, os, re, sys, zipfile

folder, tag, out = sys.argv[1:4]
m = re.fullmatch(r"v([\d.]+)-onetx(?:-(rc\d+))?", tag)
if not m: sys.exit(f"Unexpected tag: {tag}")
version = "OneTX-" + (m[2] or m[1])
fw = json.load(open("fw.json"))
files, targets = [], []
for name, prefix in fw["targets"]:
    found = [f for e in ("uf2", "bin") for f in glob.glob(f"{folder}/{prefix}*.{e}")]
    if len(found) != 1: sys.exit(f"{name}: expected one file, found {found}")
    start = re.sub(r"[^A-Za-z0-9]+", "-", name.replace("+", " Plus")) + "-OneTX-"
    files.append((found[0], start + version[6:] + os.path.splitext(found[0])[1]))
    targets.append([name, start])
if len({n.lower() for _, n in files}) != len(files): sys.exit("Two radios have the same file name")
rows = ",\n".join("        " + json.dumps(t) for t in targets)
text = '{\n    "targets": [\n' + rows + '\n    ],\n    "changelog": ' + json.dumps(fw["changelog"]) + "\n}\n"
json.loads(text)
with zipfile.ZipFile(out, "w", zipfile.ZIP_DEFLATED) as z:
    for path, name in files: z.write(path, name)
    z.writestr(zipfile.ZipInfo.from_file("fw.json"), text, zipfile.ZIP_DEFLATED)
    z.write("LICENSE", "LICENSE")
