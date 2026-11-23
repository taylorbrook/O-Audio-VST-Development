#!/usr/bin/env python3
"""PostToolUse hook: run research-lint.py --strict on a <root>/research/ doc after it is written or edited.

33 D-08(b), PD-10, LINT-04. Fires only for paths research_frontmatter.is_research_doc_path
accepts: a non-README .md file under <root>/research/, resolved first, so `..` segments and
symlinks cannot reach .planning/research/ or plugins/*/.planning/research/. Any other path
exits 0 silently, before the lint is started.

Exit codes and what Claude sees:
    2  strict failed (the lint exited 2): its finding lines and strict summary go to stderr.
       Or the lint could not run (it exited 1, a config error such as a broken rules file):
       a 'lint could not run' warning and the lint's last stderr lines go to stderr.
    0  strict passed, the path is not a research doc, or the hook itself failed (a warning
       on stderr; a broken hook must not wedge every write).

PostToolUse exit 2 reports to Claude: Claude Code shows the hook's stderr only on exit 2.
It does not undo the write. The tool has already run and the file is already on disk, so
nothing is blocked; the finding is there to be fixed in the next edit. The corpus gate's
CHECK 15 (check-research-corpus.sh) catches the same failure if it is not fixed.
"""

import json
import os
import subprocess
import sys
from pathlib import Path

EXIT_STRICT = 2
EXIT_CONFIG = 1


def main():
    """Lint the written research doc in strict mode and report a failure to Claude."""
    try:
        project_root = Path(__file__).resolve().parent.parent.parent
        scripts_dir = project_root / ".claude" / "scripts"
        lint = scripts_dir / "research-lint.py"

        # Read file path from stdin JSON (PostToolUse hook mode) or env var fallback
        file_path = ""
        if not sys.stdin.isatty():
            try:
                data = json.loads(sys.stdin.read())
                file_path = data.get("tool_input", {}).get("file_path", "")
            except (json.JSONDecodeError, ValueError, AttributeError):
                file_path = ""
        if not file_path:
            file_path = os.environ.get("FILE_PATH", "")
        if not file_path or not str(file_path).endswith(".md"):
            sys.exit(0)

        # Only <root>/research/**/*.md, README.md excluded (26 SC4: silent out of root)
        sys.path.insert(0, str(scripts_dir))
        import research_frontmatter

        if not research_frontmatter.is_research_doc_path(file_path, project_root):
            sys.exit(0)

        proc = subprocess.run(
            [sys.executable, str(lint), "--root", str(project_root), "--strict", str(file_path)],
            cwd=str(project_root),
            capture_output=True,
            text=True,
        )

        if proc.returncode == EXIT_STRICT:
            out = (proc.stdout or "").splitlines()
            keep = [l for l in out if not l.startswith("  rule ")]
            sys.stderr.write(
                "research-lint-strict: strict lint failed for this research doc. The write is on disk; "
                "fix the finding(s) below (or suppress one with a reason):\n"
            )
            for line in keep:
                sys.stderr.write(line + "\n")
            sys.exit(2)

        if proc.returncode == EXIT_CONFIG:
            sys.stderr.write("research-lint-strict: lint could not run (exit 1); strict not checked\n")
            for line in (proc.stderr or "").splitlines()[-5:]:
                sys.stderr.write(line + "\n")
            sys.exit(2)

        if proc.returncode != 0:
            sys.stderr.write(
                f"research-lint-strict: lint exited {proc.returncode} (expected 0, 1 or 2); strict not checked\n"
            )
            for line in (proc.stderr or "").splitlines()[-5:]:
                sys.stderr.write(line + "\n")
            sys.exit(2)

    except SystemExit:
        raise
    except Exception as e:
        sys.stderr.write(f"Warning: research-lint-strict failed: {type(e).__name__}: {e}\n")

    sys.exit(0)


if __name__ == "__main__":
    main()
