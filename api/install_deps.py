#!/usr/bin/env python3
"""Read a pyproject.toml and pip install its dependencies."""

from __future__ import annotations

import argparse
import subprocess
import sys
import tomllib
from pathlib import Path


def load_pyproject(path: Path) -> dict:
    try:
        with path.open("rb") as f:
            return tomllib.load(f)
    except FileNotFoundError:
        sys.exit(f"error: {path} not found")
    except tomllib.TOMLDecodeError as exc:
        sys.exit(f"error: could not parse {path}: {exc}")


def resolve_group(groups: dict, name: str, _seen: tuple[str, ...] = ()) -> list[str]:
    """Resolve a PEP 735 dependency group, following include-group entries."""
    if name in _seen:
        sys.exit(f"error: circular include-group: {' -> '.join((*_seen, name))}")
    if name not in groups:
        sys.exit(f"error: dependency group {name!r} not found")

    reqs: list[str] = []
    for item in groups[name]:
        if isinstance(item, str):
            reqs.append(item)
        elif isinstance(item, dict) and "include-group" in item:
            reqs.extend(resolve_group(groups, item["include-group"], (*_seen, name)))
        else:
            sys.exit(f"error: invalid entry in group {name!r}: {item!r}")
    return reqs


def collect(data: dict, extras: list[str], groups: list[str], build_system: bool) -> list[str]:
    project = data.get("project", {})
    reqs: list[str] = []

    if "dependencies" in project.get("dynamic", []):
        print(
            "warning: 'dependencies' is dynamic; it cannot be read statically "
            "and will be skipped.",
            file=sys.stderr,
        )
    reqs.extend(project.get("dependencies", []))

    optional = project.get("optional-dependencies", {})
    for extra in extras:
        if extra not in optional:
            sys.exit(
                f"error: extra {extra!r} not found "
                f"(available: {', '.join(optional) or 'none'})"
            )
        reqs.extend(optional[extra])

    dep_groups = data.get("dependency-groups", {})
    for group in groups:
        reqs.extend(resolve_group(dep_groups, group))

    if build_system:
        reqs.extend(data.get("build-system", {}).get("requires", []))

    # De-duplicate while preserving order.
    return list(dict.fromkeys(reqs))


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__.split("\n")[0])
    parser.add_argument("pyproject", nargs="?", default="pyproject.toml", type=Path)
    parser.add_argument("-e", "--extra", action="append", default=[],
                        help="optional-dependencies extra to include (repeatable)")
    parser.add_argument("-g", "--group", action="append", default=[],
                        help="[dependency-groups] group to include (repeatable)")
    parser.add_argument("--build-system", action="store_true",
                        help="also install [build-system].requires")
    parser.add_argument("--dry-run", action="store_true",
                        help="print the pip command without running it")

    args = parser.parse_args()

    data = load_pyproject(args.pyproject)
    reqs = collect(data, args.extra, args.group, args.build_system)

    if not reqs:
        print("No dependencies found; nothing to install.")
        return 0

    cmd = [sys.executable, "-m", "pip", "install", *reqs]

    print("Installing:")
    for r in reqs:
        print(f"  {r}")

    if args.dry_run:
        print("\nDry run:", subprocess.list2cmdline(cmd))
        return 0

    return subprocess.run(cmd, check=False).returncode


if __name__ == "__main__":
    raise SystemExit(main())