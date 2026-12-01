#!/usr/bin/env python3
"""Import the shared NXKit Switch shader bake and optionally verify app coverage."""

import argparse
from contextlib import contextmanager
from ftplib import Error as FTPError, FTP
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
from uuid import uuid4

sys.dont_write_bytecode = True
from bake_shaders import cache_checksum, validate_cache, validate_run

OUTPUT = Path("switch/NXKit/shader-bake")
CACHES = {"pipeline.cache": b"NXVKP001", "pipeline.keys": b"NXVKK001",
          "runtime.effects": b"NXVKE001"}


def build_abi(build):
    abi = (build / "switch-shader-abi.txt").read_text().strip()
    if not re.fullmatch(r"[0-9a-f]{64}", abi):
        raise ValueError("Invalid Switch shader ABI")
    return abi


def digest(path):
    checksum = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            checksum.update(chunk)
    return checksum.hexdigest()


def stage(args, abi, counts):
    build = args.build_dir
    output = build / "shader-verify"
    output.mkdir(exist_ok=True)
    name = args.app_target
    nro = output / (name + ".nro")
    request = output / (name + ".shader-bake")
    shutil.copy2(build / nro.name, nro)
    request.write_text(f"verify {abi} {uuid4().hex}\n")
    manifest = {"shader_abi": abi, "nro_sha256": digest(nro), **counts}
    (output / "candidate.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"Copy {nro} and {request} to /switch/ and launch that NRO to measure coverage.")


@contextmanager
def reader(args, relative):
    if args.sd_root and args.address:
        raise ValueError("Configure either NXKIT_SWITCH_SD_ROOT or NXKIT_SWITCH_ADDRESS")
    if args.sd_root:
        root = Path(args.sd_root) / relative

        def read(name, limit):
            with (root / name).open("rb") as stream:
                data = stream.read(limit + 1)
            if len(data) > limit:
                raise ValueError(f"{name} exceeds the capture size limit")
            return data

        yield read
    elif args.address:
        with FTP() as ftp:
            ftp.connect(args.address, args.ftp_port, timeout=10)
            ftp.login(os.getenv("NXKIT_SWITCH_FTP_USER", "anonymous"),
                      os.getenv("NXKIT_SWITCH_FTP_PASSWORD", ""))

            def read(name, limit):
                data = bytearray()

                def collect(chunk):
                    if len(data) + len(chunk) > limit:
                        raise ValueError(f"{name} exceeds the capture size limit")
                    data.extend(chunk)

                ftp.retrbinary(f"RETR /{relative.as_posix()}/{name}", collect)
                return data

            yield read
    else:
        raise ValueError("Configure NXKIT_SWITCH_SD_ROOT or NXKIT_SWITCH_ADDRESS")


def import_shared(args, abi):
    with reader(args, OUTPUT / abi / "shared") as read:
        log_bytes = read("run.log", 4 * 1024 * 1024)
        log_path = args.build_dir / "shared-shader-bake.log"
        log_path.write_bytes(log_bytes)
        log = log_bytes.decode(errors="replace").splitlines()
        if (not log or log[0] != f"NXKIT_SHARED_SHADER_BAKE {abi}" or
                "NXKIT_SHADER_BAKE_COMPLETE" not in log or
                not any(line.startswith("Switch Vulkan saved ") for line in log) or
                not any(line.startswith("Switch Graphite saved ") for line in log) or
                any("NXKIT_SHARED_SHADER_BAKE_FAILED" in line or
                    "Shader compilation error" in line or "Failed to create GraphicsPipeline" in line
                    or "could not be saved" in line for line in log)):
            raise ValueError(f"Shared bake did not export complete caches. Inspect {log_path}")
        data = {name: bytes(read(name, 32 * 1024 * 1024 + 88)) for name in CACHES}
        if read("run.log", 4 * 1024 * 1024) != log_bytes:
            raise ValueError("A new shared bake started during transfer. Import the completed bake.")
    counts = validate_seeds(data, abi)
    destination = Path((args.build_dir / "switch-shader-cache-dir.txt").read_text().strip())
    destination.mkdir(parents=True, exist_ok=True)
    for name, content in data.items():
        temporary = destination / (name + ".tmp")
        temporary.write_bytes(content)
        temporary.replace(destination / name)
    print(f"Imported {counts['pipeline_key_count']} Graphite keys and "
          f"{counts['runtime_effect_count']} runtime effects into {destination}")
    return counts


def validate_seeds(data, abi):
    for name, magic in CACHES.items():
        validate_cache(data[name], abi, magic)
    if struct.unpack_from("<II", data["pipeline.cache"], 88) != (32, 1):
        raise ValueError("Invalid Vulkan pipeline cache header")

    catalog_payload = data["runtime.effects"][88:]
    if not 8 <= len(catalog_payload) <= 4 * 1024 * 1024 + 8:
        raise ValueError("Invalid runtime effect catalog payload size")
    expected_effects, = struct.unpack_from("<Q", catalog_payload)
    catalog = catalog_payload[8:]
    offset, effects = 0, 0
    while offset < len(catalog):
        if len(catalog) - offset < 16 or effects >= 100:
            raise ValueError("Invalid runtime effect framing")
        kind, size = struct.unpack_from("<QQ", catalog, offset)
        offset += 16
        if kind > 1 or not 0 < size <= min(1024 * 1024, len(catalog) - offset):
            raise ValueError("Invalid runtime effect")
        offset += size
        effects += 1
    if expected_effects != effects:
        raise ValueError("Runtime effect count does not match the catalog")

    keys = data["pipeline.keys"][88:]
    if len(keys) <= 16 or len(keys) > 4 * 1024 * 1024 + 4096 * 8 + 16:
        raise ValueError("Invalid Graphite pipeline key payload size")
    if struct.unpack_from("<QQ", keys) != (effects, cache_checksum(catalog)):
        raise ValueError("Graphite pipeline keys refer to a different runtime effect catalog")
    offset, count, key_bytes = 16, 0, 0
    while offset < len(keys):
        if len(keys) - offset < 8 or count >= 4096:
            raise ValueError("Invalid Graphite pipeline key framing")
        size, = struct.unpack_from("<Q", keys, offset)
        offset += 8
        if not 0 < size <= min(1024 * 1024, len(keys) - offset):
            raise ValueError("Invalid Graphite pipeline key size")
        offset += size
        count += 1
        key_bytes += size
    if key_bytes > 4 * 1024 * 1024:
        raise ValueError("Graphite pipeline keys exceed the capture limit")
    return {"pipeline_key_count": count, "runtime_effect_count": effects,
            **{name + "_bytes": len(content) for name, content in data.items()}}


def bundle(args, abi):
    build = args.build_dir
    seed = Path((build / "switch-shader-cache-dir.txt").read_text().strip())
    counts = validate_seeds({name: (seed / name).read_bytes() for name in CACHES}, abi)
    subprocess.run([args.cmake, "--build", str(build), "--target", args.app_target + ".nro",
                    "--parallel", "8"], check=True)
    if build_abi(build) != abi:
        raise ValueError("Shader inputs changed during bundle. Rebuild and run the standalone baker.")
    stage(args, abi, counts)


def verify(args, abi):
    candidate = args.build_dir / "shader-verify"
    manifest = json.loads((candidate / "candidate.json").read_text())
    nro = candidate / (args.app_target + ".nro")
    if manifest["shader_abi"] != abi or manifest["nro_sha256"] != digest(nro):
        raise ValueError("The verification candidate changed. Bundle the bake again.")
    request = (candidate / (args.app_target + ".shader-bake")).read_text().strip()
    if not re.fullmatch(rf"verify {abi} [0-9a-f]{{32}}", request):
        raise ValueError("The coverage request is stale. Bundle the bake again.")
    with reader(args, OUTPUT / abi / request.split()[-1]) as read:
        log_path = candidate / "run.log"
        log_path.write_bytes(read("run.log", 4 * 1024 * 1024))

    validate_run(log_path, require_bundled=True)
    log = log_path.read_text(errors="replace")
    replayed = re.search(r"Switch Vulkan verified all bundled pipeline keys: ([1-9]\d*)\.", log)
    coverage = re.search(r"NXKit shader coverage: runtime=(\d+) unkeyed=(\d+)\.", log)
    if (f"NXKIT_SHADER_COVERAGE {request}\n" not in log or
            "NXKIT_SHADER_COVERAGE_EXIT 0\n" not in log or
            "REMANGA_SHADER_BAKE_FAILED" in log or re.search(r"Switch Vulkan .* failed:", log) or
            not replayed or int(replayed[1]) != manifest["pipeline_key_count"] or not coverage):
        raise ValueError(f"Coverage run or bundled pipeline replay was incomplete. Inspect {log_path}")

    package = args.build_dir / "switch-package"
    package.mkdir(exist_ok=True)
    shutil.copy2(nro, package / nro.name)
    manifest["bundled_cache_validation"] = True
    manifest["runtime_pipeline_misses"] = int(coverage[1])
    manifest["unkeyed_runtime_pipeline_misses"] = int(coverage[2])
    (package / "shader-manifest.json").write_text(json.dumps(manifest, indent=2) + "\n")
    print(f"Verified {replayed[1]} bundled keys. App compiled {coverage[1]} additional "
          f"pipelines ({coverage[2]} unkeyed). Report: {log_path}")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("action", choices=("import", "bundle", "verify"))
    parser.add_argument("--build-dir", type=Path, required=True)
    parser.add_argument("--app-target")
    parser.add_argument("--cmake", default="cmake")
    parser.add_argument("--address")
    parser.add_argument("--ftp-port", type=int, default=5000)
    parser.add_argument("--sd-root")
    args = parser.parse_args()
    args.build_dir = args.build_dir.resolve()
    if args.action != "import" and (not args.app_target or not re.fullmatch(r"[a-zA-Z0-9_-]+", args.app_target)):
        parser.error("Provide the application name with --app-target")
    try:
        abi = build_abi(args.build_dir)
        if args.action == "import":
            import_shared(args, abi)
        elif args.action == "bundle":
            bundle(args, abi)
        else:
            verify(args, abi)
    except (ValueError, RuntimeError, OSError, subprocess.CalledProcessError, FTPError, EOFError) as error:
        parser.exit(1, f"NXKit Switch shader baker: {error}\n")


if __name__ == "__main__":
    main()
