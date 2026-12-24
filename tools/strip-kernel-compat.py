"""Collapse kernel-version conditionals that are already decided by the
minimum supported kernel.

A `#if` chain is rewritten only when every one of its conditions depends on
nothing but LINUX_VERSION_CODE / KERNEL_VERSION() and integer operators, and
evaluates the same at the minimum supported kernel and at a hypothetical
far-future kernel. Anything else (other macros, or a condition that still
varies across supported kernels) is left untouched.

Usage: uv run --no-project tools/strip-kernel-compat.py [--min X.Y.Z] [--check]
  --check  exit 1 if any file would change (for CI), write nothing
"""

import argparse
import pathlib
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCES = ("aic8800_fdrv", "aic_load_fw", "common")
FAR_FUTURE = (99, 0, 0)

DIRECTIVE = re.compile(r"^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$")
KERNEL_VERSION = re.compile(r"\bKERNEL_VERSION\s*\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)")
COMMENT = re.compile(r"/\*.*?\*/|//.*$")


def version_code(v):
    return (v[0] << 16) | (v[1] << 8) | v[2]


def evaluate(expr, kernel_version):
    """Python-evaluate a pure-integer C expression, or return None if it is not one."""
    expr = COMMENT.sub(" ", expr)
    expr = KERNEL_VERSION.sub(lambda m: str(version_code(tuple(int(g) for g in m.groups()))), expr)
    expr = re.sub(r"\bLINUX_VERSION_CODE\b", str(version_code(kernel_version)), expr)
    if re.search(r"[A-Za-z_]", expr):
        return None
    expr = expr.replace("&&", " and ").replace("||", " or ")
    expr = expr.replace("!=", "\0").replace("!", " not ").replace("\0", "!=")
    expr = expr.replace("/", "//")
    expr = re.sub(r"(?<![<>=!])=(?!=)", "==", expr)
    try:
        return bool(eval(expr, {"__builtins__": {}}, {}))  # integers and operators only
    except SyntaxError:
        return None


def decide(expr, minimum):
    """True/False if the condition is fixed for all supported kernels, else None."""
    lo = evaluate(expr, minimum)
    hi = evaluate(expr, FAR_FUTURE)
    return lo if lo is not None and lo == hi else None


def parse_chain(lines, start):
    """Return ([(kind, line, body_first, body_last_exclusive), ...], index_after_endif)
    for the #if block opening at `start` (kind: "if", "elif" or "else")."""
    branches = [("if", start, start + 1, None)]
    depth = 1
    i = start + 1
    while i < len(lines):
        m = DIRECTIVE.match(lines[i])
        if m:
            kind, rest = m.group(1), m.group(2).strip()
            if kind in ("if", "ifdef", "ifndef"):
                depth += 1
            elif kind == "endif":
                depth -= 1
                if depth == 0:
                    branches[-1] = branches[-1][:3] + (i,)
                    return branches, i + 1
            elif depth == 1 and kind in ("elif", "else"):
                branches[-1] = branches[-1][:3] + (i,)
                branches.append((kind, i, i + 1, None))
        i += 1
    raise SyntaxError(f"unterminated #if at line {start + 1}")


def cond_text(lines, branch):
    """The C expression guarding a branch; #else is unconditional."""
    kind, line, _, _ = branch
    return "1" if kind == "else" else DIRECTIVE.match(lines[line]).group(2).strip()


def process(lines, minimum, stats):
    out = []
    i = 0
    while i < len(lines):
        line = lines[i]
        m = DIRECTIVE.match(line)
        if not m or m.group(1) not in ("if", "ifdef", "ifndef"):
            out.append(line)
            i += 1
            continue
        branches, after = parse_chain(lines, i)
        is_if = m.group(1) == "if"
        verdicts = [decide(cond_text(lines, b), minimum) if is_if else None for b in branches]
        if is_if and all(v is not None for v in verdicts):
            chosen = next((k for k, v in enumerate(verdicts) if v), None)
            stats["chains"] += 1
            if chosen is not None:
                _, _, first, last = branches[chosen]
                out.extend(process(lines[first:last], minimum, stats))
            i = after
            continue
        # keep the chain, but still simplify conditionals nested inside it
        for _, line_no, first, last in branches:
            out.append(lines[line_no])
            out.extend(process(lines[first:last], minimum, stats))
        out.append(lines[after - 1])
        i = after
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--min", default="7.0.0", help="minimum supported kernel (default 7.0.0)")
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    minimum = tuple(int(x) for x in args.min.split("."))

    changed = []
    total = {"chains": 0}
    for d in SOURCES:
        for path in sorted((ROOT / d).rglob("*")):
            if path.suffix not in (".c", ".h"):
                continue
            text = path.read_text()
            lines = text.splitlines(keepends=True)
            stats = {"chains": 0}
            new = "".join(process(lines, minimum, stats))
            total["chains"] += stats["chains"]
            if new != text:
                changed.append((path.relative_to(ROOT), stats["chains"]))
                if not args.check:
                    path.write_text(new)
    for rel, n in changed:
        print(f"{rel}: {n} chain(s) collapsed")
    print(f"{len(changed)} file(s), {total['chains']} chain(s) collapsed (min kernel {args.min})")
    return 1 if args.check and changed else 0


if __name__ == "__main__":
    sys.exit(main())
