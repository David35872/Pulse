"""Build the complete, flat Windows distribution and check its contents."""
import hashlib
from pathlib import Path
import zipfile

root = Path(__file__).resolve().parents[1]
output = root / "dist"
output.mkdir(exist_ok=True)
release = root / "release" if (root / "release").is_dir() else output
names = ["Pulse.exe", "PulseSetup.exe", "PulseCheck.exe"]
items = {}
for name in names:
    source = root / name if name == names[0] else release / name
    items[name] = source.read_bytes()

def digest(data):
    return hashlib.sha256(data).hexdigest()

sums = "".join(f"{digest(data)}  {name}\n" for name, data in items.items())
if sums != (release / "SHA256SUMS.txt").read_text("ascii"):
    raise SystemExit("Packaged executable differs from release manifest")
if (root / "SHA256SUMS.txt").exists() and (root / "SHA256SUMS.txt").read_text("ascii") != sums.splitlines(True)[0]:
    raise SystemExit("Root manifest differs from release manifest")
files = {"Pulse.exe": items["Pulse.exe"], "dist/SHA256SUMS.txt": sums.encode("ascii")}
for name, data in items.items():
    files["dist/" + name] = data
    if release != output:
        (output / name).write_bytes(data)
for name in ("README.md", "TESTARE.md", "ERORI.md", "build.cmd"):
    files[name] = (root / name).read_bytes()
for name in ("LICENSE", "CHANGELOG.md"):
    files["dist/" + name] = (root / name if (root / name).exists() else output / name).read_bytes()
for name in (root / "tools/package-files.txt").read_text("ascii").splitlines():
    path = root / name
    if not path.is_file() or path.is_symlink() or path.parent.name not in ("src", "tests", "assets", "tools") or path.parent.parent != root:
        raise SystemExit(f"Unexpected package path {name}")
    files[name] = path.read_bytes()
archive = output / "Pulse-11.0.1-x64.zip"
with zipfile.ZipFile(archive, "w") as z:
    for name, data in sorted(files.items()):
        z.writestr(zipfile.ZipInfo(name, (2026, 12, 29, 0, 0, 0)), data, compress_type=zipfile.ZIP_DEFLATED, compresslevel=9)
with zipfile.ZipFile(archive) as z:
    assert {name.split("/")[0] for name in z.namelist()} == {
        "assets","src","dist","tests","tools","build.cmd","Pulse.exe","README.md","TESTARE.md","ERORI.md"}
    if z.testzip() or any(z.read(name) != data for name, data in files.items()):
        raise SystemExit("Archive check failed")
sums += f"{digest(archive.read_bytes())}  {archive.name}\n"
(root / "build").mkdir(exist_ok=True)
(output / "SHA256SUMS.txt" if release != output else root / "build/release-sums.txt").write_bytes(sums.encode("ascii"))
print(sums)
