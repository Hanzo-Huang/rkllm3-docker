"""Install pinned RK3572 userspace once in this container, then run the launcher."""
import hashlib
import os
from pathlib import Path
import shutil
import sys
import tempfile
import time
import urllib.request

ROOT = "https://raw.githubusercontent.com/airockchip/rknn3-toolkit/141883c8e11b05ef4cca4a69d8a7572c4d855191/rknn3-runtime/"
API = "rknn3-api/Linux/aarch64/"
FILES = (
    ("rkllm3-server/bin/linux-aarch64/rkllm3-server", "/usr/bin/rkllm3-server",
     "e1c8d61a1c9b1b238381e78afdde40b8d469290983129a463af7598c6caf0a67"),
    (API + "librknn3_api.so", "/usr/lib/librknn3_api.so",
     "048aca2732984c98b1d2d9c0b06430fed2eaad82f4592fdad1638f5b536298c6"),
    (API + "librknn3_api_native.so", "/usr/lib/librknn3_api_native.so",
     "571036f384a15fceccf142afed010fd5d18de588ed0d8622ed952d4ece776044"),
)


def verified(path, expected):
    if not path.is_file():
        return False
    with path.open("rb") as stream:
        return hashlib.file_digest(stream, "sha256").hexdigest() == expected


def install(source, destination, expected):
    path = Path(destination)
    if verified(path, expected):
        return
    if path.is_mount():
        raise RuntimeError(f"Unexpected mounted runtime checksum for {path}")
    print(f"Fetching RKNN3 1.2.0 {path.name} from Rockchip", flush=True)
    for attempt in range(4):
        with tempfile.TemporaryDirectory(dir=path.parent) as tmp:
            candidate = Path(tmp) / path.name
            try:
                with urllib.request.urlopen(ROOT + source, timeout=60) as response, candidate.open("wb") as out:
                    shutil.copyfileobj(response, out)
                if not verified(candidate, expected):
                    raise OSError(f"Checksum mismatch for {path.name}")
                candidate.chmod(0o755 if path.name == "rkllm3-server" else 0o644)
                candidate.replace(path)
                return
            except OSError:
                if attempt == 3:
                    raise
                time.sleep(2 ** attempt)


if __name__ == "__main__":
    args = sys.argv[1:] or ["serve"]
    if args[0] == "serve":
        for artifact in FILES:
            install(*artifact)
    launcher = "/app/host12.sh"
    os.execv(launcher, [launcher, *args])
