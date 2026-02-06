---
description: How to manually compile and run a CLIC file
---

Follow these steps to build the compiler and run the test suite.

### 1. Build the CLIC Compiler
The compiler is written in C (`src/clic_v0.c`). You need to compile it first.

```bash
# -I./runtime is needed to find cli_rt.h
gcc -Wall -Wextra -I./runtime src/clic_v0.c -o build/clic
```

### 2. Transpile CLIC to C
Use the newly built `clic` binary to convert a `.cli` file into C source code.

```bash
# Example: Transpiling the all-features test
./build/clic tests/all_features.cli > build/all_features_out.c
```

### 3. Build the Final Binary
Compile the generated C code (`all_features_out.c`) and link it with the CLIC runtime (`runtime/cli_rt.c`).

```bash
gcc build/all_features_out.c runtime/cli_rt.c -I./runtime -o build/all_features_test
```

### 4. Run the Test
Finally, execute the binary. Note that `all_features.cli` expects one command-line argument.

```bash
./build/all_features_test "Your Name Here"
```
