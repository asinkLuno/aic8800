"""Collapse kernel-version conditionals that are already decided by the
minimum supported kernel.

A `#if` chain is rewritten only when every one of its conditions depends on
nothing but LINUX_VERSION_CODE / KERNEL_VERSION() and integer operators, and
evaluates the same at the minimum supported kernel and at a hypothetical
far-future kernel. Anything else (other macros, or a condition that still
varies across supported kernels) is left untouched.

Usage: uv run --no-project tools/strip-kernel-compat.py [--min X.Y.Z] [--with-macros] [--check]
  --with-macros  also resolve #ifdef/#ifndef/#if 0 and expressions that mention
                 macros, using the -D flags of a previous in-tree `make`
  --check        exit 1 if any file would change (for CI), write nothing
"""

import argparse
import pathlib
from pathlib import Path
import re
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCES = ("aic8800_fdrv", "aic_load_fw", "common")
FAR_FUTURE = (99, 0, 0)

DIRECTIVE = re.compile(r"^\s*#\s*(if|ifdef|ifndef|elif|else|endif)\b(.*)$")
KERNEL_VERSION = re.compile(r"\bKERNEL_VERSION\s*\(\s*(\d+)\s*,\s*(\d+)\s*,\s*(\d+)\s*\)")
COMMENT = re.compile(r"/\*.*?\*/|//.*$")
IDENTIFIER = re.compile(r"\b[A-Za-z_][A-Za-z0-9_]*\b")
DEFINED_CALL = re.compile(r"\bdefined\s*\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)|\bdefined\s+([A-Za-z_][A-Za-z0-9_]*)")


def _compiler_defines(module_dir):
    """All macros visible at the end of each translation unit, straight from
    the compiler: `gcc -E -dM` with the exact flags kbuild used (taken from
    the .cmd files of a previous in-tree `make`). Returns {source: {name: text}}
    covering -D flags, kernel autoconf.h, kernel headers and the module itself."""
    import subprocess
    result = {}
    for cmdfile in sorted(module_dir.glob(".*.o.cmd")):
        if cmdfile.name.endswith(".mod.o.cmd"):
            continue
        text = cmdfile.read_text()
        m = re.search(r"^(?:saved)?cmd_\S+\s*:=\s*(.*)$", text, re.M)
        if not m or " -c " not in m.group(1):
            continue
        cmd = re.sub(r"\s-(?:MD|MMD|MP)(?=\s|$)|\s-MF\s+\S+", "", m.group(1))
        cmd = re.sub(r"\s-c\s+-o\s+\S+", " -E -dM -o /dev/stdout", cmd, count=1)
        out = subprocess.run(cmd, shell=True, cwd=ROOT, capture_output=True, text=True)
        if out.returncode:
            sys.exit(f"error: compiler failed for {cmdfile.name}: {out.stderr[-300:]}")
        defines = {}
        for line in out.stdout.splitlines():  # line-wise: \s would swallow the next #define
            m = re.match(r"#define\s+([A-Za-z_][A-Za-z0-9_]*)( *)(.*)", line)
            if m and (m.group(2) or not m.group(3).startswith("(")):  # skip function-like macros
                defines[m.group(1)] = m.group(3).strip()
        src = re.search(r"\s-c\s+-o\s+\S+\s+(\S+)", m.group(1))
        result[src.group(1) if src else cmdfile.name] = defines
    if not result:
        sys.exit(f"error: no compiled objects under {module_dir}; run `make` first")
    return result


def _integer(text):
    """Plain C integer literal -> int, else None (octal on leading 0)."""
    text = text.strip()
    if re.fullmatch(r"-?0[0-7]+", text):
        return int(text, 8)
    if re.fullmatch(r"-?(0x[0-9a-fA-F]+|\d+)", text):
        return int(text, 0)
    return None


def macro_values(defines):
    """Macro name -> integer value, None when the value is not a plain integer
    expression. Aliases (HIGH_KERNEL_VERSION = KERNEL_VERSION(7, 0, 0),
    DBG_LEVEL = DEBUG_DEBUG_LEVEL, ...) are followed to a fixed point."""
    values = {name: 1 if not text else _integer(text) for name, text in defines.items()}
    for _ in range(16):  # bounded: macro graphs here are shallow
        progress = False
        for name, text in defines.items():
            if values[name] is not None or not text:
                continue
            expr = KERNEL_VERSION.sub(lambda m: str(version_code(tuple(int(g) for g in m.groups()))), text)
            expr = IDENTIFIER.sub(lambda m: str(values.get(m.group(0)) if values.get(m.group(0)) is not None else m.group(0)), expr)
            resolved = _integer(expr) if expr != text else None
            if resolved is not None:
                values[name], progress = resolved, True
        if not progress:
            break
    return values


def version_code(v):
    return (v[0] << 16) | (v[1] << 8) | v[2]


def evaluate(expr, kernel_version, macros):
    """Evaluate a #if expression with C preprocessor semantics, or return None
    if it is not a plain integer expression."""
    expr = COMMENT.sub(" ", expr)
    expr = KERNEL_VERSION.sub(lambda m: str(version_code(tuple(int(g) for g in m.groups()))), expr)
    expr = re.sub(r"\bLINUX_VERSION_CODE\b", str(version_code(kernel_version)), expr)
    if macros is None:
        if IDENTIFIER.search(expr):
            return None
    else:
        expr = DEFINED_CALL.sub(lambda m: str(int((m.group(1) or m.group(2)) in macros)), expr)

        def lookup(m):
            value = macros.get(m.group(0), 0)
            if value is None:
                raise ValueError  # defined, but not a plain integer: leave the chain alone
            return str(value)

        try:
            expr = IDENTIFIER.sub(lookup, expr)
        except ValueError:
            return None
    expr = expr.replace("&&", " and ").replace("||", " or ")
    expr = expr.replace("!=", "\0").replace("!", " not ").replace("\0", "!=")
    expr = expr.replace("/", "//")
    expr = re.sub(r"(?<![<>=!])=(?!=)", "==", expr)
    try:
        return bool(eval(expr, {"__builtins__": {}}, {}))  # integers and operators only
    except SyntaxError:
        return None


def decide(expr, minimum, macros):
    """True/False if the condition is fixed for all supported kernels, else None."""
    lo = evaluate(expr, minimum, macros)
    hi = evaluate(expr, FAR_FUTURE, macros)
    return lo if lo is not None and lo == hi else None


def parse_chain(lines, start, kind):
    """Return ([(kind, line, body_first, body_last_exclusive), ...], index_after_endif)
    for the block opening at `start` (kind: "if", "ifdef", "ifndef", "elif" or "else")."""
    branches = [(kind, start, start + 1, None)]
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
    """The C expression guarding a branch; #else is unconditional,
    #ifdef/#ifndef are defined()/!defined()."""
    kind, line, _, _ = branch
    if kind == "else":
        return "1"
    rest = COMMENT.sub("", DIRECTIVE.match(lines[line]).group(2)).strip()
    if kind == "ifdef":
        return f"defined({rest})"
    if kind == "ifndef":
        return f"!defined({rest})"
    return rest


def process(lines, minimum, stats, macros):
    out = []
    i = 0
    while i < len(lines):
        line = lines[i]
        m = DIRECTIVE.match(line)
        if not m or m.group(1) not in ("if", "ifdef", "ifndef"):
            out.append(line)
            i += 1
            continue
        branches, after = parse_chain(lines, i, m.group(1))
        # An include guard (#ifndef X / #define X ... / #endif, or the #if !defined(X)
        # spelling) must stay: evaluating it would delete the whole header.
        guard = re.match(r"!\s*defined\s*\(\s*([A-Za-z_][A-Za-z0-9_]*)\s*\)", m.group(2).strip()) if m.group(1) == "if" else None
        guard_name = guard.group(1) if guard else (m.group(2).strip() if m.group(1) != "if" else None)
        if m.group(1) != "ifdef" and guard_name and branches[0][3] is not None:
            first_body = lines[branches[0][2]]
            if re.match(rf"\s*#\s*define\s+{re.escape(guard_name)}\b", first_body):
                out.append(line)
                i += 1
                continue
        decidable = m.group(1) == "if" or macros is not None
        verdicts = [decide(cond_text(lines, b), minimum, macros) if decidable else None for b in branches]
        if all(v is not None for v in verdicts):
            chosen = next((k for k, v in enumerate(verdicts) if v), None)
            stats["chains"] += 1
            if chosen is not None:
                _, _, first, last = branches[chosen]
                out.extend(process(lines[first:last], minimum, stats, macros))
            i = after
            continue
        # keep the chain, but still simplify conditionals nested inside it
        for _, line_no, first, last in branches:
            out.append(lines[line_no])
            out.extend(process(lines[first:last], minimum, stats, macros))
        out.append(lines[after - 1])
        i = after
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--min", default="7.3.0", help="minimum supported kernel (default 7.3.0)")
    ap.add_argument("--with-macros", action="store_true",
                    help="also evaluate macro tests using the -D flags recorded by a previous in-tree `make`")
    ap.add_argument("--check", action="store_true")
    args = ap.parse_args()
    minimum = tuple(int(x) for x in args.min.split("."))

    # Per translation unit, exactly what the compiler sees. Headers are
    # processed with the union of their module's units (they are compiled as
    # part of aic8800_fdrv for common/).
    values = {}
    if args.with_macros:
        for d in SOURCES:
            module_dir = ROOT / (d if d != "common" else "aic8800_fdrv")
            per_src = _compiler_defines(module_dir)
            union = {}
            for defines in per_src.values():
                union.update(defines)
            module_values = macro_values(union)
            values[d] = (module_dir, {Path(src).name: macro_values(v) for src, v in per_src.items()}, module_values)

    def macros_for(path):
        if not values:
            return None
        module_dir, per_src, module_values = values[path.relative_to(ROOT).parts[0]]
        try:
            key = path.relative_to(module_dir).as_posix()
        except ValueError:  # common/ headers: no unit of their own
            return module_values
        return per_src.get(key, module_values)

    changed = []
    total = {"chains": 0}
    for d in SOURCES:
        for path in sorted((ROOT / d).rglob("*")):
            if path.suffix not in (".c", ".h"):
                continue
            text = path.read_text()
            lines = text.splitlines(keepends=True)
            stats = {"chains": 0}
            new = "".join(process(lines, minimum, stats, macros_for(path)))
            total["chains"] += stats["chains"]
            if new != text:
                changed.append((path.relative_to(ROOT), stats["chains"]))
                if not args.check:
                    path.write_text(new)
    for rel, n in changed:
        print(f"{rel}: {n} chain(s) collapsed")
    print(f"{len(changed)} file(s), {total['chains']} chain(s) collapsed "
          f"(min kernel {args.min}{', macros from build' if args.with_macros else ''})")
    return 1 if args.check and changed else 0


if __name__ == "__main__":
    sys.exit(main())
