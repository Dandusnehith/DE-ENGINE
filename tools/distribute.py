"""Stage the x64 runtime allow-list, audit PE imports, then verify the ZIP."""
from pathlib import Path
import argparse
import hashlib
import os
import re
import shutil
import struct
import subprocess
import zipfile

parser = argparse.ArgumentParser()
parser.add_argument("--objdump", default=r"C:\Qt\Tools\mingw1510_64\bin\objdump.exe")
parser.add_argument("--output", default="BUILD")
args = parser.parse_args()
root = Path(__file__).resolve().parents[1]
src = root / "DOT_ENGINE_RELEASE/Applications"
output = root / args.output
app = output / "DE ENGINE"
version = re.search(r"project\(DotEngine VERSION ([\d.]+)", (root / "CMakeLists.txt").read_text())[1]
archive = output / f"DE-ENGINE-Windows-x64-v{version}.zip"
if archive.exists() or app.exists():
    raise SystemExit("Distribution already exists. Choose a fresh --output directory.")

files = ["DOT ENGINE HUB.exe", "DOT ENGINE EDITOR.exe", "Player/Player.exe",
         "libgcc_s_seh-1.dll", "libstdc++-6.dll", "libwinpthread-1.dll",
         "SDL3.dll", "Qt6Core.dll", "Qt6Gui.dll", "Qt6Sql.dll", "Qt6Widgets.dll",
         "platforms/qwindows.dll", "sqldrivers/qsqlite.dll", "imageformats/qjpeg.dll",
         "qt.conf", "README.txt", "Resources/Manual.html", "Resources/dot.png"]
for folder in ("Resources/Templates", "Licenses"):
    files.extend(p.relative_to(src).as_posix() for p in (src / folder).rglob("*") if p.is_file())
files.sort()
bundled = {Path(f).name.lower() for f in files}
system = Path(os.environ["SystemRoot"]) / "System32"
imports = {}
def sha(data):
    return hashlib.sha256(data).hexdigest()

for name in files:
    path = src / name
    data = path.read_bytes()
    if path.suffix.lower() in {".log", ".obj", ".pdb", ".key", ".pem", ".tmp", ".zip", ".ps1", ".py", ".cpp", ".env"}:
        raise SystemExit(f"Unexpected file: {name}")
    if re.search(rb"(?:gh[pousr]_[0-9a-zA-Z]{30,}|github_pat_[a-zA-Z0-9_]{50,}|-----BEGIN .{0,8}PRIVATE KEY-----|C:[\\/]Users[\\/]dandu[\\/])", data.replace(b"\0", b""), re.I):
        raise SystemExit(f"Credential or local path in {name}")
    if path.suffix.lower() in {".exe", ".dll"}:
        pe = struct.unpack_from("<I", data, 0x3c)[0]
        if data[pe:pe+4] != b"PE\0\0" or struct.unpack_from("<H", data, pe+4)[0] != 0x8664:
            raise SystemExit(f"Not x64: {name}")
        detail = subprocess.check_output([args.objdump, "-p", path], text=True, errors="replace")
        imports[name] = re.findall(r"DLL Name:\s*(\S+)", detail)
        for dep in imports[name]:
            if dep.lower() not in bundled and not dep.lower().startswith("api-ms-win-") and not (system / dep).is_file():
                raise SystemExit(f"Unresolved dependency {name}: {dep}")

for name in files:
    path = app / name
    path.parent.mkdir(parents=True, exist_ok=True)
    shutil.copy2(src / name, path)
with zipfile.ZipFile(archive, "x", zipfile.ZIP_DEFLATED, compresslevel=9) as package:
    for name in files:
        package.write(app / name, "DE ENGINE/" + name)
rows = []
with zipfile.ZipFile(archive) as package:
    if package.testzip() or len(package.namelist()) != len(files):
        raise SystemExit("ZIP integrity error")
    for name in files:
        data = package.read("DE ENGINE/" + name)
        if data != (app / name).read_bytes():
            raise SystemExit("ZIP payload differs: " + name)
        rows.append(f"| `{name}` | {len(data):,} | `{sha(data)}` |")
summary = (f"# DE ENGINE {version} · Windows x64\n\n`{archive.name}`  \n"
           f"{archive.stat().st_size:,} bytes · {len(files)} files · {len(imports)} AMD64 binaries  \n"
           f"SHA-256: `{sha(archive.read_bytes())}`\n")
(output / "RELEASE-MANIFEST.md").write_text(summary + "\n| Path in DE ENGINE | Bytes | SHA-256 |\n"
    "|---|---:|---|\n" + "\n".join(rows) + "\n", encoding="utf-8")
(output / "BUILD-REPORT.md").write_text(summary + "\n## Packaging checks\n\n"
    "Read PE headers and import tables using GNU objdump. Every imported DLL resolved in the distribution, Windows System32 or the Windows API-set namespace. Qt plugins are included explicitly. ZIP CRC and byte comparisons passed for every member.\n\n"
    "## Direct imports\n\n" + "\n".join(f"- **{name}**: {', '.join(deps)}" for name,deps in imports.items()) + "\n", encoding="utf-8")
print(summary)
