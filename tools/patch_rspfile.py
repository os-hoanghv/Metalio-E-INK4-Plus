#!/usr/bin/env python3
"""Patch CMake-generated rules.ninja so the project_elf compile rule uses
   an @response file for $INCLUDES (instead of inlining every -I flag).

   Without this patch, the Windows 32 kB command-line limit is exceeded when
   building ESP-IDF projects that live in a directory whose absolute path
   contains spaces (e.g. `...\\Default Project\\Metalio-E-INK4-Plus`).
   The patch is idempotent: running it twice is safe.
"""
import re
import sys
from pathlib import Path


def patch(rules_path: Path) -> int:
    if not rules_path.exists():
        print(f"patch_rspfile: {rules_path} not found, skipping", file=sys.stderr)
        return 1
    text = rules_path.read_text(encoding="utf-8")
    patched = 0
    # Patch every C/CXX_COMPILER rule whose command expands $INCLUDES directly.
    # Insert `rspfile = $out.rsp` / `rspfile_content = $INCLUDES` and replace
    # plain `$INCLUDES` in the command with `@$out.rsp`.

    rule_header_re = re.compile(
        r"^(rule [^\n]*\n(?:  [^\n]*\n)*  command = [^\n]*\$INCLUDES[^\n]*\n(?:  [^\n]*\n)*)",
        re.MULTILINE,
    )

    def rewrite(match: "re.Match[str]") -> str:
        block = match.group(1)
        if "rspfile = $out.rsp" in block:
            return block  # already patched
        # Replace $INCLUDES with @$out.rsp in the command line.
        new_block = block.replace("$INCLUDES", "@$out.rsp")
        # Append rspfile fields after the command line, before description.
        # They must precede any `description = ...` line.
        new_block = new_block.replace(
            "  description =",
            "  rspfile = $out.rsp\n"
            "  rspfile_content = $INCLUDES\n"
            "  description =",
            1,
        )
        return new_block

    new_text, n = rule_header_re.subn(rewrite, text)
    if n > 0 and new_text != text:
        rules_path.write_text(new_text, encoding="utf-8")
        patched = n
    print(f"patch_rspfile: patched {patched} rule(s) in {rules_path}")
    return 0


if __name__ == "__main__":
    sys.exit(patch(Path(sys.argv[1] if len(sys.argv) > 1 else "build/CMakeFiles/rules.ninja")))
