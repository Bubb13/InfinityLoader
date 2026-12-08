#!/usr/bin/env python3
"""Releases, versioned by [workspace] version in pixi.toml: X.Y.Z, or X.Y.Z-suffix for a prerelease.

usage: release.py check     fail unless the version is higher than every published v* release (PRs into master)
       release.py publish   release dist/* as v<version> at $GITHUB_SHA, unless already released (pushes to master)
       release.py selftest
"""
import glob
import json
import os
import re
import subprocess
import sys
import tomllib
from pathlib import Path


def key(version):
    """Sort key of a version, or None if it isn't one. A prerelease sorts below its release."""
    m = re.fullmatch(r"(\d+)\.(\d+)\.(\d+)(?:-([0-9A-Za-z.-]+))?", version)
    if not m:
        return None
    x, y, z, suffix = m.groups()
    # shortcut: suffixes compare as text (beta.10 < beta.2), use semver rules if numbered prereleases appear
    return int(x), int(y), int(z), suffix is None, suffix or ""


def gh(*args):
    return subprocess.run(["gh", *args], check=True, stdout=subprocess.PIPE, text=True).stdout


def pixi_version():
    return tomllib.loads((Path(__file__).parent.parent / "pixi.toml").read_text())["workspace"]["version"]


def selftest():
    ordered = ["1.3.1", "1.4.0-beta", "1.4.0-test", "1.4.0", "1.4.1", "1.10.0", "2.0.0"]
    assert sorted(reversed(ordered), key=key) == ordered
    assert key("1.4") is None and key("v1.4.0") is None

    # check and publish against a fake gh and git, recording the gh commands that would change something
    releases, remote_tag, writes = [], "", []

    def run(args, **_):
        if args[0] == "git":
            return subprocess.CompletedProcess(args, 0, remote_tag)
        if args[1:3] == ["release", "list"]:
            return subprocess.CompletedProcess(args, 0, json.dumps(releases))
        writes.append(args[2])
        return subprocess.CompletedProcess(args, 0, "")

    def attempt(command):
        writes.clear()
        try:
            main(command)
        except SystemExit:
            return "refused"
        return writes[:]

    subprocess.run, glob.glob = run, lambda _: ["asset"]
    os.environ["GITHUB_SHA"] = "abc"
    tag = f"v{pixi_version()}"
    assert attempt("publish") == ["create"]
    assert attempt("check") == []
    releases = [{"tagName": tag, "isDraft": False}]
    assert attempt("publish") == []
    assert attempt("check") == "refused"
    releases = [{"tagName": tag, "isDraft": True}]
    assert attempt("publish") == ["upload", "edit"]
    releases, remote_tag = [], f"ffff\trefs/tags/{tag}\n"
    assert attempt("publish") == "refused" and not writes


def main(command):
    if command == "selftest":
        return selftest()
    if command not in ("check", "publish"):
        sys.exit(__doc__)

    version = pixi_version()
    if key(version) is None:
        sys.exit(f"pixi.toml version {version!r} is not X.Y.Z or X.Y.Z-suffix")
    tag = f"v{version}"
    releases = json.loads(gh("release", "list", "-L", "1000", "--json", "tagName,isDraft"))
    published = [r["tagName"] for r in releases if not r["isDraft"]]

    if command == "check":
        versions = [t[1:] for t in published if t.startswith("v") and key(t[1:])]
        latest = max(versions, key=key, default=None)
        if latest and key(version) <= key(latest):
            sys.exit(f"pixi.toml version {version} is not higher than release v{latest}: bump it")
        print(f"{version} is new (latest release: {latest or 'none'})")
        return

    if tag in published:
        print(f"{tag} is already released: nothing to do")
        return
    assets = sorted(glob.glob("dist/*"))
    if not assets:
        sys.exit("dist/ is empty: nothing to release")
    sha = os.environ["GITHUB_SHA"]
    # GitHub ignores --target for an existing tag, which would put these binaries on the old commit
    remote = subprocess.run(["git", "ls-remote", "origin", f"refs/tags/{tag}"], check=True, stdout=subprocess.PIPE, text=True)
    if remote.stdout and not remote.stdout.startswith(sha):
        sys.exit(f"tag {tag} already exists on another commit: delete it or bump the version")
    if any(r["tagName"] == tag for r in releases):  # the draft a failed upload left behind
        gh("release", "upload", tag, *assets, "--clobber")
        gh("release", "edit", tag, "--draft=false", "--target", sha)
    else:
        prerelease = ["--prerelease"] if "-" in version else []
        gh("release", "create", tag, *assets, "--target", sha, "--generate-notes", *prerelease)
    print(f"released {tag}")


if __name__ == "__main__":
    main(sys.argv[1] if len(sys.argv) == 2 else "")
