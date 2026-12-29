"""Package the verified portable files from a release checkout."""
import hashlib
from pathlib import Path
import shutil
import zipfile

root = Path(__file__).resolve().parents[1]
output = root / "dist"
output.mkdir(exist_ok=True)
names = ["Pulse.exe", "PulseSetup.exe", "PulseCheck.exe"]
items = {}
for name in names:
    source = root / name if name == names[0] else root / "release" / name
    items[name] = source.read_bytes()
    shutil.copyfile(source, output / name)

def digest(data):
    return hashlib.sha256(data).hexdigest()

sums = "".join(f"{digest(data)}  {name}\n" for name, data in items.items())
if sums != (root / "release/SHA256SUMS.txt").read_text("ascii"):
    raise SystemExit("Packaged executable differs from release manifest")
if (root / "SHA256SUMS.txt").read_text("ascii") != sums.splitlines(True)[0]:
    raise SystemExit("Root manifest differs from release manifest")
items["SHA256SUMS.txt"] = sums.encode("ascii")
archive = output / "Pulse-10.0.0-x64.zip"
with zipfile.ZipFile(archive, "w") as z:
    for name, data in items.items():
        z.writestr(zipfile.ZipInfo(name), data)
with zipfile.ZipFile(archive) as z:
    if z.testzip() or any(z.read(name) != data for name, data in items.items()):
        raise SystemExit("Archive check failed")
sums += f"{digest(archive.read_bytes())}  {archive.name}\n"
(output / "SHA256SUMS.txt").write_bytes(sums.encode("ascii"))
print(sums)
