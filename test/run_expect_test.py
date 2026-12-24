#!/usr/bin/env python3
"""
Compiles and runs an .aw test file, then checks that the values named in
its `// expect: <value>` comments match the lines of its stdout, in order.

Usage: run_expect_test.py <awscriptc> <source.aw> <output-binary>
"""
import difflib
import re
import subprocess
import sys
from pathlib import Path

EXPECT_RE = re.compile(r"//\s*expect:\s*(.*)")


def main() -> int:
	if len(sys.argv) != 4:
		print("usage: run_expect_test.py <awscriptc> <source.aw> <output>", file=sys.stderr)
		return 1

	awscriptc, source, output = sys.argv[1:4]

	with open(source, encoding="utf-8") as f:
		text = f.read()

	expected = [m.group(1).rstrip() for m in EXPECT_RE.finditer(text)]

	if not expected:
		print(f"{source}: no '// expect:' comments found", file=sys.stderr)
		return 1

	# Never run a stale binary left over from a previous run
	Path(output).unlink(missing_ok=True)

	compiled = subprocess.run(
		[awscriptc, source, "-o", output],
		capture_output=True, text=True,
	)
	if compiled.returncode != 0:
		print(f"{source}: compile failed:", file=sys.stderr)
		print(compiled.stdout + compiled.stderr, file=sys.stderr)
		return 1

	ran = subprocess.run([output], capture_output=True, text=True)
	actual = [line.rstrip() for line in ran.stdout.splitlines()]

	if ran.returncode != 0:
		print(f"{source}: program exited with code {ran.returncode}", file=sys.stderr)
		print(f"--- actual output ---\n{ran.stdout}", file=sys.stderr)
		return 1

	if actual != expected:
		print(f"{source}: output doesn't match '// expect:' comments", file=sys.stderr)
		print("\n".join(difflib.unified_diff(expected, actual, "expected", "actual", lineterm="")), file=sys.stderr)
		return 1

	return 0


if __name__ == "__main__":
	sys.exit(main())
