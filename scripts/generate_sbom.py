#!/usr/bin/env python3
"""
Build-derived CycloneDX 1.5 SBOM, NOTICE.txt, and SHA256SUMS.txt generator
for PeripheralLink-Contract release builds.
"""
import argparse
import datetime
import hashlib
import json
import os
import sys
import uuid


def sha256_file(path: str) -> str:
    h = hashlib.sha256()
    with open(path, "rb") as f:
        for chunk in iter(lambda: f.read(65536), b""):
            h.update(chunk)
    return h.hexdigest()


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--repo-root", required=True)
    parser.add_argument("--dist-dir", required=True)
    parser.add_argument("--tag", required=True)
    parser.add_argument("--commit", required=True)
    parser.add_argument("--ci-run-url", default="")
    args = parser.parse_args()

    dist = os.path.abspath(args.dist_dir)
    root = os.path.abspath(args.repo_root)
    ver = args.tag.lstrip("v")

    lock_path = os.path.join(root, "siblings.lock")
    with open(lock_path, "r", encoding="utf-8") as f:
        siblings = json.load(f).get("siblings", [])

    archives = sorted(
        f for f in os.listdir(dist)
        if os.path.isfile(os.path.join(dist, f)) and (f.endswith(".zip") or f.endswith(".tar.gz"))
    )
    if not archives:
        print("ERROR: no archives found in dist dir", file=sys.stderr)
        return 1

    components = [
        {
            "type": "file",
            "name": name,
            "version": ver,
            "hashes": [{"alg": "SHA-256", "content": sha256_file(os.path.join(dist, name))}],
            "properties": [
                {"name": "peripherallink:artifact_bytes", "value": str(os.path.getsize(os.path.join(dist, name)))}
            ],
        }
        for name in archives
    ]
    for s in siblings:
        components.append({
            "type": "library",
            "name": s["repo"],
            "version": s.get("tag", "").lstrip("v"),
            "properties": [{"name": "peripherallink:pinned_sha", "value": s.get("sha", "")}],
        })

    ts = datetime.datetime.now(datetime.timezone.utc).strftime("%Y-%m-%dT%H:%M:%SZ")
    sbom = {
        "bomFormat": "CycloneDX",
        "specVersion": "1.5",
        "serialNumber": f"urn:uuid:{uuid.uuid5(uuid.NAMESPACE_DNS, f'PeripheralLink-Contract-{ver}-{args.commit}')}",
        "version": 1,
        "metadata": {
            "timestamp": ts,
            "tools": [{"vendor": "PeripheralLink", "name": "scripts/generate_sbom.py", "version": ver}],
            "component": {
                "type": "library",
                "name": "PeripheralLink-Contract",
                "version": ver,
                "description": "Freestanding C11 binary wire contract (PLK1, zero third-party or libc dependencies).",
                "licenses": [{"license": {"id": "MIT"}}],
                "properties": [
                    {"name": "peripherallink:commit", "value": args.commit},
                    {"name": "peripherallink:ci_run_url", "value": args.ci_run_url},
                    {"name": "peripherallink:external_deps", "value": "none (freestanding C11)"},
                ],
            },
        },
        "components": components,
    }

    sbom_path = os.path.join(dist, "sbom-contract.cdx.json")
    with open(sbom_path, "w", encoding="utf-8", newline="\n") as f:
        json.dump(sbom, f, indent=2)
        f.write("\n")

    notice_path = os.path.join(dist, "NOTICE.txt")
    with open(notice_path, "w", encoding="utf-8", newline="\n") as f:
        f.write(
            f"PeripheralLink-Contract ({args.tag}) — License & Build Notice\n"
            "=============================================================\n\n"
            "License: MIT License (SPDX: MIT), Copyright (c) 2026 Michael Duncan.\n"
            f"Commit:  {args.commit}\n"
            f"CI Run:  {args.ci_run_url}\n\n"
            "Runtime Dependencies:\n"
            "  Zero third-party libraries and zero hosted C library calls\n"
            "  (freestanding C99/C11 headers <stdint.h>, <stddef.h>, <stdbool.h> only).\n\n"
            "Pre-1.0 Unsigned Pre-Release:\n"
            "  Built and packaged by GitHub Actions with SLSA build-provenance attestations.\n"
        )

    sums_path = os.path.join(dist, "SHA256SUMS.txt")
    all_files = sorted(f for f in os.listdir(dist) if f != "SHA256SUMS.txt" and os.path.isfile(os.path.join(dist, f)))
    with open(sums_path, "w", encoding="utf-8", newline="\n") as f:
        for fname in all_files:
            f.write(f"{sha256_file(os.path.join(dist, fname))}  {fname}\n")

    print(f"CONTRACT_SBOM_OK: {len(all_files)} assets hashed in {sums_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
