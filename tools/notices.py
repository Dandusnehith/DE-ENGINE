"""Resolve attribution from the exact Qt kit's binary SBOM and source release."""
import hashlib
import json
import posixpath
import re
import sys
import tarfile
from pathlib import Path

sbom, source, output = map(Path, sys.argv[1:])
expected = "70407e008298e9c5f2be993bc380ee7753774ed206aab31cf727d0e3c6dbe380"
if hashlib.sha256(source.read_bytes()).hexdigest() != expected:
    raise SystemExit("Unexpected Qt Base source; check tag and hash")
data = json.loads(sbom.read_text(encoding="utf-8"))
prefixes = ("Core_", "Gui_", "Widgets_", "Sql_", "Bundled", "QJpegPlugin_",
            "QWindowsIntegrationPlugin_", "QSQLiteDriverPlugin_")
licenses = {}
needed = {}
for package in data["packages"]:
    if not package["name"].startswith(prefixes):
        continue
    comment = package.get("comment", "")
    path = re.search(r"/qtbase/(.+?qt_attribution.json)", comment)
    key = re.search(r"^\s*Id: (.+)$", comment, re.M)
    if path and key:
        needed[key[1]] = (path[1], package)

with tarfile.open(source) as src:
    files = {m.name.split("/", 1)[1]: m for m in src if m.isfile() and "/" in m.name}
    def read(name):
        return src.extractfile(files[name]).read().decode("utf-8-sig", "replace")
    for key, (name, package) in sorted(needed.items()):
        meta = json.loads(read(name), strict=False)
        entries = meta if isinstance(meta, list) else [meta]
        entry = next(e for e in entries if e["Id"] == key)
        paths = entry.get("LicenseFiles", [entry.get("LicenseFile")])
        texts = []
        for relative in filter(None, paths):
            path = posixpath.normpath(posixpath.join(posixpath.dirname(name), relative))
            texts.append(read(path))
        if not texts:
            codes = re.split(r" (?:OR|AND) ", package["licenseConcluded"])
            texts = [read("LICENSES/" + code + ".txt") for code in codes if "LICENSES/" + code + ".txt" in files]
        if not texts:
            print("SBOM notice only:", key, package["licenseConcluded"])
        licenses[key] = "\n".join([entry["Name"], package["licenseConcluded"],
                                  package.get("copyrightText", ""), *texts])
if len(licenses) < 30:
    raise SystemExit("Expected Qt third-party attribution records")
output.write_text("\n\n".join(licenses.values()), encoding="utf-8")
print(f"{len(licenses)} Qt third-party attribution records")
