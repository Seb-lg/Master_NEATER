# Master_NEATER
Master Project based on NEAT algorithm

## Build

Needs CMake 3.25+, Ninja and clang 20+ (on macOS: `brew install llvm cmake ninja`).
The presets look for Homebrew's clang first, then the `clang++` in your `PATH`.

```bash
cmake --preset clang-release
cmake --build --preset clang-release
./build/clang-release/Master_NEATER 100            # 100 epochs
```

| Preset           | What it builds                                                  |
|------------------|-----------------------------------------------------------------|
| `clang-debug`    | Debug build + unit tests (`ctest --preset clang-debug`)         |
| `clang-release`  | Optimised build, no window                                      |
| `clang-graphics` | Optimised build with the SFML 3 window (`Master_NEATER 100 graphics`) |
| `sanitize`       | ASan + UBSan, tests with `ctest --preset sanitize`              |
| `coverage`       | Runs the tests and writes `build/coverage/coverage/html/index.html` |

`clang-graphics` uses an installed SFML 3 (`brew install sfml`), or downloads and builds it.

On macOS, if linking fails with `tapi error: malformed file`, the active developer directory is an
Xcode older than the SDK: `sudo xcode-select -s /Library/Developer/CommandLineTools`.

## Tests and coverage

The tests use GoogleTest (downloaded by CMake) and live in `tests/`.

```bash
cmake --preset coverage
cmake --build --preset coverage      # runs the tests, prints the per-file summary
open build/coverage/coverage/html/index.html
```
