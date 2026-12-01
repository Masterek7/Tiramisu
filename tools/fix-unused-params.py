#!/usr/bin/env python3
"""Turn clang's -Wunused-parameter reports into unnamed parameters.

A guest-ABI thunk must keep its signature: the dispatcher pushes the arguments
the PE expects, so the parameter has to exist. The name is what is unused, and
dropping it (`void* /*config*/`) silences the warning while keeping the arity
and the documentation.

Reads clang's stderr on stdin:

    clang++ ... 2>&1 | python3 tools/fix-unused-params.py

Prints one line per change and refuses (leaving the file untouched) when the
reported column does not land on the name it expected.
"""
import re
import sys

WARN = re.compile(
    r"^(?P<file>[^:\n]+):(?P<line>\d+):(?P<col>\d+): warning: "
    r"unused parameter '(?P<name>[A-Za-z_]\w*)' \[-Wunused-parameter\]")


def main() -> int:
    edits: dict[str, list[tuple[int, int, str]]] = {}
    for raw in sys.stdin:
        m = WARN.match(raw.strip())
        if not m:
            continue
        edits.setdefault(m["file"], []).append(
            (int(m["line"]), int(m["col"]), m["name"]))

    changed = 0
    for path, spots in sorted(edits.items()):
        try:
            with open(path, "r", encoding="utf-8") as fh:
                lines = fh.read().split("\n")
        except OSError as err:
            print(f"skip {path}: {err}", file=sys.stderr)
            continue

        ok = True
        # Right-to-left per line so earlier columns on the same line stay valid.
        for line_no, col, name in sorted(spots, reverse=True):
            idx = line_no - 1
            if idx < 0 or idx >= len(lines):
                ok = False
                break
            start = col - 1
            got = lines[idx][start:start + len(name)]
            if got != name:
                print(f"skip {path}:{line_no}:{col}: expected '{name}', "
                      f"found '{got}'", file=sys.stderr)
                ok = False
                break
            lines[idx] = lines[idx][:start] + f"/*{name}*/" + lines[idx][start + len(name):]

        if not ok:
            continue
        with open(path, "w", encoding="utf-8") as fh:
            fh.write("\n".join(lines))
        print(f"{path}: {len(spots)} unnamed parameter(s)")
        changed += len(spots)

    print(f"total: {changed}")
    return 0 if changed else 1


if __name__ == "__main__":
    sys.exit(main())
