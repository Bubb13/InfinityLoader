"""Windows build prerequisites a fresh CI runner lacks. Run from a VS x64 developer shell, as admin.

1. lib/x64/zlibstatic.lib + minizip.lib, rebuilt with the MSVC on PATH. The committed libs hold /GL objects,
   which link only with the exact MSVC that built them (14.51.36231). Overwrites the tracked files.
   Same zlib 1.3.1 tarball as the Linux build (CMakeLists.txt).
2. The legacy D3DX9 headers, at the DirectX SDK (June 2010) path the vcxproj files include, from Microsoft's
   Microsoft.DXSDK.D3DX NuGet package (headers only; nothing links D3DX).
3. OpenCppCoverage, for the CI coverage step (installs to %ProgramFiles%/OpenCppCoverage).
"""
import hashlib
import io
import os
import subprocess
import sys
import tarfile
import tempfile
import urllib.request
import zipfile
from pathlib import Path

ZLIB_URL = "https://github.com/madler/zlib/releases/download/v1.3.1/zlib-1.3.1.tar.gz"
ZLIB_SHA256 = "9a93b2b7dfdac77ceba5a558a580e74667dd6fede4585b91eefb60f03b72df23"
ZLIB = ["adler32.c", "compress.c", "crc32.c", "deflate.c", "gzclose.c", "gzlib.c", "gzread.c", "gzwrite.c",
        "infback.c", "inffast.c", "inflate.c", "inftrees.c", "trees.c", "uncompr.c", "zutil.c"]
MINIZIP = ["contrib/minizip/unzip.c", "contrib/minizip/ioapi.c"]  # all InfinityLoaderDLL uses
LIB_DIR = Path(__file__).resolve().parent.parent / "lib" / "x64"

D3DX_URL = "https://www.nuget.org/api/v2/package/Microsoft.DXSDK.D3DX/9.29.952.8"
D3DX_SHA256 = "ead0906ae8a26c18a7525da7490127a2110f7c58f18293738283e30e97c6ea4b"
OCC_URL = "https://github.com/OpenCppCoverage/OpenCppCoverage/releases/download/release-0.9.9.0/OpenCppCoverageSetup-x64-0.9.9.0.exe"
OCC_SHA256 = "2295a733da39412c61e4f478677519dd0bb1893d88313ce56b468c9e50517888"
DXSDK_INCLUDE = Path(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)")) / "Microsoft DirectX SDK (June 2010)" / "Include"


def download(url: str, sha256: str) -> bytes:
    data = urllib.request.urlopen(url).read()
    if hashlib.sha256(data).hexdigest() != sha256:
        sys.exit(f"sha256 mismatch for {url}")
    return data


def rebuild_zlib(tmp: Path) -> None:
    with tarfile.open(fileobj=io.BytesIO(download(ZLIB_URL, ZLIB_SHA256))) as tf:
        tf.extractall(tmp, filter="data")
    src = tmp / "zlib-1.3.1"
    for name, files in (("zlibstatic", ZLIB), ("minizip", MINIZIP)):
        out = tmp / name
        out.mkdir()
        subprocess.run(["cl", "/nologo", "/c", "/O2", "/MD", "/D_CRT_SECURE_NO_WARNINGS", f"/I{src}",
                        f"/Fo{out}\\", *(str(src / f) for f in files)], check=True)
        subprocess.run(["lib", "/nologo", f"/OUT:{LIB_DIR / name}.lib", *map(str, out.glob("*.obj"))], check=True)
        print(f"rebuilt {LIB_DIR / name}.lib")


def install_d3dx_headers() -> None:
    DXSDK_INCLUDE.mkdir(parents=True, exist_ok=True)
    prefix = "build/native/include/"
    with zipfile.ZipFile(io.BytesIO(download(D3DX_URL, D3DX_SHA256))) as z:
        for name in z.namelist():
            if name.startswith(prefix) and not name.endswith("/"):
                (DXSDK_INCLUDE / name[len(prefix):]).write_bytes(z.read(name))
    print(f"installed D3DX headers into {DXSDK_INCLUDE}")


def install_opencppcoverage(tmp: Path) -> None:
    setup = tmp / "OpenCppCoverageSetup.exe"
    setup.write_bytes(download(OCC_URL, OCC_SHA256))
    subprocess.run([setup, "/VERYSILENT", "/SUPPRESSMSGBOXES", "/NORESTART"], check=True)  # Inno Setup


if __name__ == "__main__":  # tests/build_targets.py imports download()
    with tempfile.TemporaryDirectory() as tmp:
        rebuild_zlib(Path(tmp))
        install_opencppcoverage(Path(tmp))
    install_d3dx_headers()
