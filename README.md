# SignalLang

A small language for signal formulas, and a compiler front end for it in C++17. It turns formulas into simple numbered steps, called three-address code.

> **Status: in progress.** All stages run. The last one, which should remove unused code, does not remove every unused line yet.

## Example

```
result = signal1 * 3.14 + temp;
temp = result / 2.0 - signal1;
output = temp * temp;
```

The first line becomes:

```
t0 = 3.14
t1 = signal1 * t0
t0 = t1 + temp
result = t0
```

## Stages

| Stage | Folder | What it does |
| --- | --- | --- |
| Lexer | `lexer/` | Splits the text into tokens |
| Parser | `parser/` | Checks the grammar |
| Symbol table | `symbolTable/` | Records each name, its type and its use |
| Code generator | `tac/tacGen.cpp` | Writes the three-address code |
| Unused code removal | `tac/dce.cpp` | Removes steps that are never used |
| Error handler | `errorHandler/` | Collects messages with line numbers |

The language supports names, numbers, `+ - * /`, `=` and `;`.

## Run it

You need CMake 3.10 or later and a C++17 compiler.

```bash
cmake -S . -B build
cmake --build build
./build/SensorLang examples/example.signal
```

The program is still named `SensorLang` in the build file. That will be corrected.

## Next

- Finish unused code removal
- Work out constant maths early
- Automatic tests

## Licence

See [LICENSE](LICENSE).
