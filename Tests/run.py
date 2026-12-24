"""Checks SignalLang from the outside. Python works out every formula too, as an independent judge."""
import math
import random
import re
import subprocess
import sys
import tempfile
from pathlib import Path

PROGRAM = sys.argv[1] if len(sys.argv) > 1 else "build/signallang"
EXAMPLE = (Path(__file__).resolve().parent.parent / "examples" / "example.signal").read_text()
failed = 0


def run(text, *options):
    with tempfile.TemporaryDirectory() as folder:
        file = Path(folder) / "program.signal"
        file.write_bytes(text.encode())
        return subprocess.run([PROGRAM, str(file), *options], capture_output=True, encoding="utf-8", timeout=20)


def check(name, is_right, detail=""):
    global failed
    print(("ok    " if is_right else "FAIL  ") + name)
    if not is_right:
        failed += 1
        print("      ", detail)


def steps(output, title):
    return re.findall(r"^  (.+)$", output.split(title + ":")[1].split("\n\n")[0], re.M)


def results(output):
    return {name: float(value) for name, value in re.findall(r"^  (\w+) = (\S+)$", output.split("Result\n")[1], re.M)}


out = run(EXAMPLE, "--run", "signal1=2", "temp=0.5").stdout
check("the example gives the same answer as Python", results(out) == {"output": 1.9321000000000004}, out)
check("the example goes from 14 steps to 5", len(steps(out, "Before")) == 14 and len(steps(out, "After")) == 5, out)
check("unused code is removed, and named", "deadVar" not in out.split("After:")[1].split("Inputs")[0] and "Warning: 'deadVar' on line 4 is never used." in out, out)
check("inputs and outputs are found", "Inputs: signal1, temp\nOutputs: output\n" in out, out)

# A variable that starts with t was once mistaken for a temporary name and overwritten
out = run("temp = 5; t0 = 7; output = 2.0 * 3.0 + temp + t0;", "--run").stdout
check("variables called temp and t0 keep their values", results(out) == {"output": 18}, out)

out = run("output = 2 + 3 * 4 - 6 / 4;").stdout
check("maths on plain numbers is done early", steps(out, "After") == ["output = 12.5"], out)
out = run("a = x; b = a; output = b + 1;").stdout
check("copies of copies are followed", steps(out, "After") == ["output = x + 1"], out)
out = run("a = x; x = 9; output = a;", "--run", "x=4").stdout
check("a copy keeps the old value when the original changes", results(out) == {"output": 4}, out)
out = run("x = 1; x = 2; output = x;").stdout
check("a value that is replaced before it is read is removed", steps(out, "After") == ["output = 2"], out)
out = run("a = 1; b = a + 1;").stdout
check("without an output, every variable is kept", "Note:" in out and len(steps(out, "After")) == 2, out)
out = run("output = 1 / 0; outputB = 0 - 5;", "--run").stdout
check("dividing by zero is not hidden", results(out) == {"output": math.inf, "outputB": -5}, out)
out = run("output = (1 + 2) * -(x - 4); # a note", "--run", "x=6").stdout
check("brackets, minus signs and comments work", results(out) == {"output": -6}, out)

ERRORS = {
    "missing semicolon": ("a = 1\nb = 2;", "line 2:1, expected ';', got 'b'"),
    "missing value": ("a = ;", "expected a variable, a number or '(', got ';'"),
    "missing bracket": ("a = (1 + 2;", "expected ')', got ';'"),
    "missing equals": ("a 5;", "expected '=', got '5'"),
    "starts with a number": ("5 = a;", "expected a variable name at the start of a statement, got '5'"),
    "file ends too early": ("a = 1 +", "got the end of the file"),
    "unknown character": ("a = 1 @ 2;", "got '@'"),
    "a letter outside English": ("é = 1;", "got 'é'"),
    "a huge number": ("a = " + "9" * 400 + ";", "this number is too large"),
    "too many brackets": ("a = " + "(" * 100000 + "1;", "too many brackets"),
}
for name, (text, message) in ERRORS.items():
    result = run(text)
    check("error: " + name, result.returncode == 1 and message in result.stderr and result.stdout == "", (result.returncode, result.stderr[:200]))
check("two mistakes are reported together", run("a = ;\nb = ;\nc = 1;").stderr.count("ERROR") == 2)
check("a missing input is named", "give a value for 'x'" in run("output = x;", "--run").stderr)
check("an unknown input is refused", "'y' is not an input" in run("output = x;", "--run", "x=1", "y=2").stderr)


# Random formulas, worked out by Python from the same text
def formula(depth, names):
    if depth == 0 or random.random() < 0.25:
        return random.choice(names) if random.random() < 0.6 else random.choice(["0", "1", "2.5", "0.1", "3", "10.25"])
    kind = random.random()
    if kind < 0.1:
        return "-" + formula(depth - 1, names) if random.random() < 0.5 else "-(" + formula(depth - 1, names) + ")"
    text = f"{formula(depth - 1, names)} {random.choice('+-*/')} {formula(depth - 1, names)}"
    return f"({text})" if kind < 0.5 else text


random.seed(24)
wrong, compared, removed = [], 0, 0
for _ in range(500):
    names = ["x", "temp", "t0", "a", "b"]
    lines = [(random.choice(["a", "b", "temp", "x", "output", "outputLeft"]), formula(3, names)) for _ in range(random.randint(1, 8))]
    text = "".join(f"{name} = {value};\n" for name, value in lines)
    values = {name: random.choice([-2.0, 0.0, 0.3, 1.0, 7.5]) for name in names}
    inputs = re.search(r"^Inputs: (.*)$", run(text).stdout, re.M)[1]
    inputs = [] if inputs == "none" else inputs.split(", ")
    try:
        after = dict(values)
        for name, value in lines:
            after[name] = eval(value, {}, after)
    except ZeroDivisionError:
        continue  # Python stops here, and the language gives inf
    result = run(text, "--run", *[f"{name}={values[name]}" for name in inputs])
    compared += 1
    if result.returncode != 0:
        wrong.append(text)
        continue
    removed += len(steps(result.stdout, "Before")) - len(steps(result.stdout, "After"))
    if any(value != float(after[name]) and not math.isnan(value) for name, value in results(result.stdout).items()):
        wrong.append(text)
check(f"{compared} random programs give exactly Python's answers", compared > 300 and not wrong, wrong[:1])
check("and the clean-up made them shorter", removed > 1000, removed)

pieces = ["a", "output", "=", ";", "+", "-", "*", "/", "(", ")", "1.5", ".5", ".", "é", "\n", "#", " ", "$0"]
codes = {run(" ".join(random.choices(pieces, k=random.randint(0, 25)))).returncode for _ in range(300)}
check("300 scrambled files never crash it", codes <= {0, 1}, codes)

print("\nAll checks passed." if not failed else f"\n{failed} check(s) failed.")
sys.exit(1 if failed else 0)
