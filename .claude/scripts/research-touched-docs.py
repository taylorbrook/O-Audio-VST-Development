#!/usr/bin/env python3
"""Print the research docs touched since the strict-lint baseline (33 D-07, D-08(a), PD-8).

Usage:
    python3 .claude/scripts/research-touched-docs.py ROOT GITDIR [BASELINE]

ROOT is a tree holding research/ (the repository itself, or a plain copy such
as the corpus self-test's). GITDIR is the git dir whose objects hold BASELINE
(default 8f348be1, the v1.6 milestone start). A doc is every *.md file under
ROOT/research/ not named README.md, at any depth. It is touched when its
`git hash-object --no-filters` blob differs from its blob in
`git ls-tree -r BASELINE -- research/`, or the baseline has no blob at its
path. Committed and uncommitted edits count alike, because the file on disk is
hashed; a doc whose bytes equal its baseline bytes is not touched, whatever
its history. A symlinked doc is always touched (its target is what the lint
reads, so its own blob proves nothing).

Output: the touched docs as ROOT-relative paths ('research/...'), one per
line, in LC_ALL=C (byte) order. Nothing at all for an empty set.

Exit codes:
    0  the set was computed (possibly empty)
    2  usage error, ROOT/research is not a directory, a doc path holds a
       newline, or a git call failed (unknown baseline, bad GITDIR)

Read-only: git ls-tree and git hash-object without -w write nothing. Every
GIT_* variable is removed from the children's environment, so an inherited
GIT_DIR / GIT_INDEX_FILE cannot redirect them. No shell, stdlib only.
"""

import os
import subprocess
import sys

DEFAULT_BASELINE = "8f348be1"
EXIT_OK = 0
EXIT_ERROR = 2


def die(msg):
    print(f"research-touched-docs: {msg}", file=sys.stderr)
    sys.exit(EXIT_ERROR)


def git(gitdir, args, stdin=None):
    env = {k: v for k, v in os.environ.items() if not k.startswith("GIT_")}
    proc = subprocess.run(["git", "--git-dir", gitdir] + args, input=stdin, capture_output=True,
                          text=True, env=env)
    if proc.returncode != 0:
        die(f"git {' '.join(args[:3])} exited {proc.returncode}: {proc.stderr.strip()[:300]}")
    return proc.stdout


def baseline_blobs(gitdir, baseline):
    """{repo-relative path: blob sha} for every blob under research/ at baseline."""
    out = git(gitdir, ["ls-tree", "-r", "-z", "--full-tree", baseline + "^{commit}", "--", "research/"])
    blobs = {}
    for entry in out.split("\0"):
        if not entry:
            continue
        meta, path = entry.split("\t", 1)
        mode, kind, sha = meta.split()
        if kind == "blob":
            blobs[path] = sha
    return blobs


def disk_docs(root):
    """ROOT-relative paths of every non-README .md file under ROOT/research."""
    research = os.path.join(root, "research")
    if not os.path.isdir(research):
        die(f"not a directory: {research}")
    docs = []
    for d, dirs, files in os.walk(research):
        dirs.sort()
        for n in files:
            if n.endswith(".md") and n != "README.md":
                rel = os.path.relpath(os.path.join(d, n), root).replace(os.sep, "/")
                if "\n" in rel or "\r" in rel:
                    die(f"doc path holds a line break: {rel!r}")
                docs.append(rel)
    return docs


def main(argv):
    if len(argv) not in (2, 3):
        die("usage: research-touched-docs.py ROOT GITDIR [BASELINE]")
    root, gitdir = argv[0], argv[1]
    baseline = argv[2] if len(argv) == 3 else DEFAULT_BASELINE
    if not baseline:
        die("empty baseline")
    blobs = baseline_blobs(gitdir, baseline)
    docs = disk_docs(root)
    links = {rel for rel in docs if os.path.islink(os.path.join(root, rel))}
    hashed = [rel for rel in docs if rel not in links]
    current = {}
    if hashed:
        paths = "".join(os.path.join(root, rel) + "\n" for rel in hashed)
        shas = git(gitdir, ["hash-object", "--no-filters", "--stdin-paths"], stdin=paths).split()
        if len(shas) != len(hashed):
            die(f"git hash-object printed {len(shas)} blob(s) for {len(hashed)} doc(s)")
        current = dict(zip(hashed, shas))
    touched = [rel for rel in docs if rel in links or blobs.get(rel) != current.get(rel)]
    for rel in sorted(touched, key=lambda s: s.encode("utf-8")):
        print(rel)
    return EXIT_OK


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
