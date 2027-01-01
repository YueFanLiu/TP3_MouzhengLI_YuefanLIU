# TP3: Bison Parser and Intermediate Representation

Mouzheng LI and Yuefan LIU

This C++17 project uses Flex and GNU Bison to parse a small C-like language,
build an AST, and print the AST and intermediate code.

The language supports integer declarations, assignments, arithmetic expressions,
printing, blocks, if/else, while, for, and switch.

## Build on Ubuntu or WSL

Install the build tools, including GNU Bison 3.6 or newer:

```bash
sudo apt update
sudo apt install build-essential cmake flex bison
mkdir -p build
cd build
cmake ..
cmake --build .
./compiler
```

By default, the compiler reads `read.txt` from the current directory or its parent.
From the build directory, these commands also accept an explicit input file:

```bash
./compiler ../read.txt
./compiler --check ../read.txt
./compiler --dot ast.dot ../read.txt
```

`--check` enables the optional declaration and duplicate case checks.
`--dot` writes the AST in Graphviz DOT format. The compiler prints the AST and IR
and returns status 1 when it encounters an error.
