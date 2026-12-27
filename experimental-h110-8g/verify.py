"""Build the experimental EFI and run the simulator in a temporary directory on Windows."""
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile


def main():
    if len(sys.argv) != 2 or sys.platform != "win32" or sys.maxsize < 2**32:
        sys.exit("Use 64-bit Windows Python: python verify.py path/to/zig.exe")
    zig = Path(sys.argv[1]).resolve(strict=True)
    src = Path(__file__).resolve().parent
    with tempfile.TemporaryDirectory() as tmp:
        def run(*cmd):
            subprocess.run(cmd, cwd=tmp, check=True)

        cc = [zig, "-cc1", "-triple", "x86_64-pc-windows-msvc", "-emit-obj",
              "-ffreestanding", "-O2", "-internal-isystem", zig.parent / "lib/include"]
        run(*cc, "-fno-builtin", "-Wall", "-Wextra", "-o", "base.obj", src / "src/h110.c")
        run(zig, "lld-link", "/subsystem:efi_application", "/entry:efi_main",
            "/nodefaultlib", "/machine:x64", "/timestamp:0", "/out:BOOTx64.efi", "base.obj")
        digest = hashlib.sha256((Path(tmp) / "BOOTx64.efi").read_bytes()).hexdigest()
        print("EFI SHA-256:", digest, flush=True)
        run(zig, "lld-link", "/lib", "/def:" + str(src / "msvcrt.def"),
            "/machine:x64", "/out:msvcrt.lib")
        run(*cc, "-fdeclspec", "-o", "test.obj", src / "tests/profile.c")
        run(zig, "lld-link", "/dll", "/noentry", "/machine:x64", "/nodefaultlib",
            "/out:sim.dll", "test.obj", "msvcrt.lib")
        for path in ["sim/usb/EFI/BOOT", "sim/esp/EFI/Microsoft/Boot"]:
            (Path(tmp) / path).mkdir(parents=True)
        run(sys.executable, "-I", "-c",
            "import ctypes, sys; sys.exit(ctypes.CDLL('./sim.dll').test())")
        if digest != "34da2d1278f2219f6fcc228ac8c2e07a7455aef6f5df16fd774af1b58b9d21bb":
            sys.exit("EFI differs from the hardware-tested build. Check Zig version and source.")


if __name__ == "__main__":
    main()
