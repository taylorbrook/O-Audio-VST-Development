#!/usr/bin/env python3
"""PostToolUse hook: regenerate resource-index.json when a <root>/research/ doc is written or edited.

Fires only for non-README .md files under <root>/research/ (never for
.planning/research/ or plugins/*/.planning/research/). Generator stderr lines
that name the edited doc (for example its skip reason) are forwarded to stderr.
Always exits 0: the hook never blocks an edit.
"""

import json
import os
import subprocess
import sys
from pathlib import Path


def main():
    """Run generate-resource-index.py when a research markdown file is written or edited."""
    try:
        project_root = Path(__file__).resolve().parent.parent.parent
        scripts_dir = project_root / ".claude" / "scripts"
        generator = scripts_dir / "generate-resource-index.py"
        sys.path.insert(0, str(scripts_dir))
        import research_frontmatter

        # Read file path from stdin JSON (PostToolUse hook mode) or env var fallback
        file_path = ""
        if not sys.stdin.isatty():
            try:
                raw_input = sys.stdin.read()
                data = json.loads(raw_input)
                tool_input = data.get("tool_input", {})
                file_path = tool_input.get("file_path", "")
            except (json.JSONDecodeError, ValueError, AttributeError):
                file_path = ""

        # Fall back to env var (backward compatibility)
        if not file_path:
            file_path = os.environ.get("FILE_PATH", "")

        if not file_path:
            sys.exit(0)

        # Only <root>/research/**/*.md, README.md excluded
        if not research_frontmatter.is_research_doc_path(file_path, project_root):
            sys.exit(0)

        if not generator.is_file():
            sys.exit(0)

        proc = subprocess.run(
            [sys.executable, str(generator)],
            cwd=str(project_root),
            capture_output=True,
            text=True,
        )

        # Forward the generator's lines about the edited doc (skip reason etc.)
        rel_path = Path(file_path).resolve().relative_to(project_root.resolve()).as_posix()
        for line in proc.stderr.splitlines():
            if rel_path in line:
                sys.stderr.write(line + "\n")

    except Exception as e:
        sys.stderr.write(f"Warning: regenerate-manifest failed: {type(e).__name__}: {e}\n")

    sys.exit(0)


if __name__ == "__main__":
    main()
