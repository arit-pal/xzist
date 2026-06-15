# AGENTS.md

xzist language interpreter — a statically typed, interpreted language built in C.

## Build & Run

- Compile: `clang -Wall -Wextra -o xz main.c`
- Run tests: `./xz` (without arguments)
- Execute xzist program: `./xz run` (must be in directory with `main.xz`)

## Architecture

- Single-file C implementation: `main.c` (~2300 lines)
- Components: Lexer → Parser → Evaluator
- Project imports: `.xz` files in subdirectories

## Supported Features

### Types
- `int` — 32-bit signed integer
- `float` — 64-bit double
- `string` — heap-allocated, deep-copied
- `bool` — `true` / `false`
- `char` — single character
- `void` — no value (for functions with no return)

### Variables & Expressions
- Variable declaration: `int x = 5`
- Assignment: `x = 10`
- Arithmetic: `+`, `-`, `*`, `/`, `%`
- Comparison: `==`, `!=`, `<`, `>`, `<=`, `>=`
- Logical: `&&`, `||`, `!`
- Unary negation: `-x`
- String concatenation: `"hello" + " " + "world"`
- Parenthesized expressions: `(a + b) * c`

### Control Flow
- If/else if/else: `if (cond) { ... } else if (cond) { ... } else { ... }`
- For loops: `for (int i = 0, i < 10, i = i + 1) { ... }`
- Return: `return expr`

### Functions
- Declaration: `function name(param: type, ...) -> (return_type) { ... }`
- Multiple parameters supported
- Recursive calls supported (up to 128 depth)
- `private` keyword (restricts function visibility)

### Imports
- `import [ std ]` — built-in, provides `log()`
- `import [ utils ]` — imports all `.xz` files from `utils/` directory
- `import [ utils/math ]` — imports `utils/math.xz` directly
- Imported files must have matching `file <dirname>` declaration

### Built-in Functions
- `log(expr)` — prints any value to stdout

### Error Reporting
- All errors include filename and line number
- Format: `[xzist] filename:LINE — message`
- Error types: syntax, type mismatch, undefined variable/function, division by zero, modulo by zero, integer overflow, recursion depth exceeded

### Syntax
- Comments: `//` only
- For loop separator: `,` not `;`
- Entry point: `main.xz` with `function main()`
- All `.xz` files must start with `file <name>` declaration

## Examples

- `examples/02_variables.xz` — variable types and expressions
- `examples/03_functions.xz` — function declarations and calls
- `examples/04_conditionals.xz` — if/else if/else
- `examples/05_loops.xz` — for loops and patterns
- `examples/06_imports.xz` — importing from project folders
- `examples/07_advanced.xz` — factorial, fibonacci, string building
- `examples/08_fizzbuzz.xz` — FizzBuzz
- `examples/09_math_utils.xz` — GCD, power, prime checker
- `examples/10_collatz.xz` — Collatz conjecture and number patterns

## Testing

- Run built-in test suite: `./xz`
- Run example: copy to `main.xz` and run `./xz run`
- Test all examples: `for f in examples/*.xz; do cp "$f" main.xz && ./xz run; done`
- Test imports: requires `utils/math.xz` and `utils/strings.xz` in project root

## Known Limitations

- No `while` loops (use `for` with a large bound)
- No `break` / `continue` in loops
- No arrays or data structures
- No user-defined types / structs
- No modules / namespaces
- No closures or lambda expressions
- No error handling / try-catch
- No string comparison operators
- No `+=`, `-=` compound assignment
- No `i++`, `i--` increment/decrement
- No multiple return values (grammar exists but not implemented)
- No user input (stdin)
- No file I/O
- No standard library beyond `log()`
