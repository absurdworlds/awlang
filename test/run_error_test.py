#!/usr/bin/env python3
"""
Compiles an .aw file, and checks that the errors match its
`// error:<column>: <message>` comments. The comment must be
on the same line as the error.

Usage: run_error_test.py <awscriptc> <source.aw>
"""
import difflib
import re
import subprocess
import sys

ERROR_RE = re.compile(r"//\s*error:(\d+):\s*(.*)")


def main() -> int:
	if len(sys.argv) != 3:
		print("usage: run_error_test.py <awscriptc> <source.aw>", file=sys.stderr)
		return 1

	awscriptc, source = sys.argv[1:3]

	expected = []
	with open(source, encoding="utf-8") as f:
		for number, line in enumerate(f, 1):
			if m := ERROR_RE.search(line):
				expected.append(f"{source}:{number}:{m.group(1)}: error: {m.group(2).rstrip()}")

	if not expected:
		print(f"{source}: no '// error:' comments found", file=sys.stderr)
		return 1

	compiled = subprocess.run([awscriptc, "-n", source], capture_output=True, encoding="utf-8")

	# Errors can come from different stages, so they aren't always in order
	actual = sorted(compiled.stderr.splitlines())
	expected.sort()

	if actual != expected:
		print(f"{source}: errors don't match '// error:' comments", file=sys.stderr)
		print("\n".join(difflib.unified_diff(expected, actual, "expected", "actual", lineterm="")), file=sys.stderr)
		return 1

	if compiled.returncode != 1:
		print(f"{source}: expected exit code 1, got {compiled.returncode}", file=sys.stderr)
		return 1

	return 0


if __name__ == "__main__":
	sys.exit(main())
