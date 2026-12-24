"""Prove a refactor changed structure only: the preprocessed output of every
translation unit must equal that of a baseline tree, apart from __LINE__
values baked into printk tracepoints.

Usage: uv run --no-project tools/test-refactor-equivalence.py [<git-ref>]
  Needs an in-tree `make` beforehand (it reuses the exact compiler commands
  kbuild recorded in the .cmd files). Exit 1 on any real difference.
"""

import difflib
import pathlib
import re
import subprocess
import sys
import tempfile

ROOT = pathlib.Path(__file__).resolve().parent.parent
SOURCES = ("aic8800_fdrv", "aic_load_fw")
# __LINE__ as the compiler emits it: tracepoint .line=, printk __func__, N,
# fortify's "file.c" ":" "N", the bug table's [line] "i" (N) dyndbg's .lineno and printk's "file.c", N.
LINE_FIELD = re.compile(r'\.(?:line|lineno) = \d+|__func__, \d+|\.[ch]", \d+\)|\.[ch]"\s*"\s*:\s*"\s*"\d+"|\[line\] "i" \(\d+\)')


def compiler_commands():
    """(object .cmd file, gcc command) for every compiled object."""
    for d in SOURCES:
        for cf in sorted((ROOT / d).glob(".*.o.cmd")):
            text = cf.read_text()
            if cf.name.endswith(".mod.o.cmd"):
                continue
            m = re.search(r"^(?:saved)?cmd_\S+\s*:=\s*(.*)$", text, re.M)
            if m and " -c " in m.group(1):
                yield cf, m.group(1)


def preprocess(cmd, root):
    cmd = cmd.replace(str(ROOT), str(root))
    cmd = re.sub(r"\s-(?:MD|MMD|MP)(?=\s|$)|\s-MF\s+\S+", "", cmd)
    cmd = re.sub(r"\s-c\s+-o\s+\S+", " -E -P -o /dev/stdout", cmd, count=1)
    out = subprocess.run(cmd, shell=True, cwd=root, capture_output=True, text=True)
    if out.returncode:
        sys.exit(f"preprocess failed in {root}: {out.stderr[-300:]}")
    return [LINE_FIELD.sub(".line = N", line.replace(str(root), "<ROOT>")) for line in out.stdout.splitlines()]


def main():
    ref = sys.argv[1] if len(sys.argv) > 1 else "HEAD"
    with tempfile.TemporaryDirectory() as tmp:
        base = pathlib.Path(tmp)
        archive = subprocess.run(["git", "archive", ref, *SOURCES, "common", "Makefile"], cwd=ROOT, check=True, stdout=subprocess.PIPE).stdout
        subprocess.run(["tar", "-x", "-C", str(base)], input=archive, check=True)
        same = real = 0
        for cf, cmd in compiler_commands():
            old, new = preprocess(cmd, base), preprocess(cmd, ROOT)
            if old == new:
                same += 1
                continue
            real += 1
            print(f"DIFF {cf.relative_to(ROOT)}")
            shown = 0
            for tag, i1, i2, j1, j2 in difflib.SequenceMatcher(None, old, new, autojunk=False).get_opcodes():
                if tag == "equal":
                    continue
                for line in old[i1:i2][:3]:
                    print(f"  - {line.strip()[:120]}")
                for line in new[j1:j2][:3]:
                    print(f"  + {line.strip()[:120]}")
                shown += 1
                if shown >= 3:
                    print("  ...")
                    break
        print(f"objects identical={same} different={real} (baseline {ref})")
        return 1 if real else 0


if __name__ == "__main__":
    sys.exit(main())
