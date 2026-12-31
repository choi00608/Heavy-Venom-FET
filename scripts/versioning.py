"""One source revision, version and build time shared by every Heavy Venom FET format."""
import datetime
import fcntl
import hashlib
import json
import os
import re
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent


def fingerprint(root):
    files = [root / name for name in ("CMakeLists.txt", "LICENSE", "scripts/versioning.py", "scripts/package.py")]
    for sdk in (root / "vendor").glob("JUCE-*"):
        files.extend([sdk / "CMakeLists.txt", sdk / "LICENSE.md"])
        for folder in ("modules", "extras/Build"):
            files.extend(p for p in (sdk / folder).rglob("*")
                         if p.is_file() and p.name != ".DS_Store" and p.suffix.lower() != ".md")
    for folder in ("Source", "cmake", "assets", "packaging/resources"):
        files.extend(p for p in (root / folder).rglob("*")
                     if p.is_file() and p.name != ".DS_Store" and "__pycache__" not in p.parts)
    digest = hashlib.sha256()
    for path in sorted(set(files)):
        name = path.relative_to(root).as_posix().encode()
        content = path.read_bytes()
        digest.update(len(name).to_bytes(8, "big") + name)
        digest.update(len(content).to_bytes(8, "big") + content)
    return digest.hexdigest()


def next_version(version):
    if not isinstance(version, str) or not re.fullmatch(r"\d+\.\d+\.\d+", version):
        raise ValueError("Invalid shared version; refusing to reset the version counter")
    major, minor, patch = map(int, version.split("."))
    if any(value > 255 for value in (major, minor, patch)):
        raise ValueError("Version exceeds JUCE/AU's three-byte version range")
    patch += 1
    if patch == 256:
        patch = 0
        minor += 1
    if minor == 256:
        minor = 0
        major += 1
    if major > 255:
        raise ValueError("Version counter exhausted")
    return f"{major}.{minor}.{patch}"


def read_state(root=ROOT):
    state = json.loads((root / "version.json").read_text())
    next_version(state["version"])  # Validate even when this is a no-op build.
    datetime.datetime.strptime(state["built_at_utc"], "%Y-%m-%dT%H:%M:%SZ")
    value = state["fingerprint"]
    if value is not None and not re.fullmatch(r"[0-9a-f]{64}", value):
        raise ValueError("Invalid source fingerprint")
    return state


def prepare(root=ROOT):
    # Concurrent builds must reserve the same version for identical inputs.
    with (root / ".fet1176-version.lock").open("a") as lock:
        fcntl.flock(lock, fcntl.LOCK_EX)
        state = read_state(root)
        current = fingerprint(root)
        if current != state["fingerprint"]:
            state = {
                "version": next_version(state["version"]),
                "fingerprint": current,
                "built_at_utc": datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ"),
            }
            # A failed build keeps this reservation. Retrying the same inputs does not bump again.
            temporary = None
            try:
                with tempfile.NamedTemporaryFile(mode="w", dir=root, prefix=".version-", delete=False) as output:
                    temporary = Path(output.name)
                    json.dump(state, output, indent=2)
                    output.write("\n")
                    output.flush()
                    os.fsync(output.fileno())
                temporary.replace(root / "version.json")
            finally:
                if temporary is not None:
                    temporary.unlink(missing_ok=True)
        return state


def check_current(state, root=ROOT):
    if read_state(root) != state or fingerprint(root) != state["fingerprint"]:
        raise RuntimeError("Sources or version changed. Reconfigure and rebuild all formats.")


def verify_bundle(info, state):
    expected = {
        "CFBundleShortVersionString": state["version"],
        "CFBundleVersion": state["version"],
        "FET1176BuildUTC": state["built_at_utc"],
        "FET1176SourceFingerprint": state["fingerprint"],
    }
    for key, value in expected.items():
        if info.get(key) != value:
            raise RuntimeError(f"Stale or mismatched bundle: {key}={info.get(key)!r}, expected {value!r}")


if __name__ == "__main__":
    print(json.dumps(prepare()))
