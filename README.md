# SignalLang

A small language for signal formulas, and a compiler front end for it in C++17. It turns formulas into simple steps, called three-address code, and then makes them shorter without changing the result.

## Example

```
result = signal1 * 3.14 + temp;
temp = result / 2.0 - signal1;
output = temp * temp;
deadVar = 1.0 * 2.0;
```

The first version has 14 steps. After the clean-up, 5 are left:

```
$1 = signal1 * 3.14
result = $1 + temp
$1 = result / 2.0
temp = $1 - signal1
output = temp * temp

Inputs: signal1, temp
Outputs: output
Warning: 'deadVar' on line 4 is never used.
```

Names that start with `$` are temporary. Variables that start with `output` are the results of a program. If there are none, every variable is kept.

## Run it

You need CMake 3.10 or later and a C++17 compiler. The tests also need Python 3.

```bash
cmake -S . -B build
cmake --build build
./build/signallang examples/example.signal
./build/signallang examples/example.signal --run signal1=2 temp=0.5
ctest --test-dir build
```

`--run` works out the outputs with the steps from before and after the clean-up, and says whether they agree. `--tokens` and `--symbols` show what the lexer and the symbol table hold.

## Stages

| Stage | Folder | What it does |
| --- | --- | --- |
| Lexer | `lexer/` | Splits the text into tokens |
| Parser | `parser/` | Checks the grammar and reports every mistake with its line and column |
| Symbol table | `symbolTable/` | Records each name, its type and its use |
| Code generator | `tac/tacGen.cpp` | Writes the three-address code |
| Known values | `tac/optimizer.cpp` | Works out maths on plain numbers early and follows copies |
| Unused code removal | `tac/dce.cpp` | Walks from the last step to the first and keeps only what is needed later |
| Error handler | `errorHandler/` | Collects messages with line numbers |

The language has names, numbers, `+ - * /`, brackets, `=`, `;` and comments that start with `#`.

## Tests

Python works out 302 random programs as an independent judge, and every result must match exactly. Other tests cover each kind of mistake, the symbol table and the error handler. The build and tests also run on Linux, macOS and Windows after every push.

## Limits

- It stops at three-address code. It does not write machine code.
- There are no conditions, loops or functions.

## Licence

See [LICENSE](LICENSE).
