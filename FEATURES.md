# xzist Language — Feature Reference & Test Guide

## Complete Feature List

### Types

| Type | Size | Example |
|------|------|---------|
| `int` | 32-bit signed | `int x = 42` |
| `float` | 64-bit double | `float pi = 3.14` |
| `string` | heap-allocated | `string s = "hello"` |
| `bool` | true/false | `bool flag = true` |
| `char` | single character | `char c = 'A'` |
| `void` | no value | for functions with no return |

### Operators

**Arithmetic:** `+` `-` `*` `/` `%`

**Comparison:** `==` `!=` `<` `>` `<=` `>=`

**Logical:** `&&` `||` `!`

**Unary:** `-` (negation)

**String:** `+` (concatenation)

### Control Flow

**If/else:**
```
if (condition) {
    ...
} else if (other) {
    ...
} else {
    ...
}
```

**For loops:**
```
for (int i = 0, i < 10, i = i + 1) {
    ...
}
```

**Return:**
```
return expression
```

### Functions

```
function add(a: int, b: int) -> (int) {
    return a + b
}
```

- Multi-parameter with type annotations
- Return type declarations
- Recursion supported (up to 128 depth)
- `private` keyword restricts visibility

### Imports

```
import [
    std,
    utils,
    utils/math
]
```

- `std` — built-in, provides `log()`
- `utils` — imports all `.xz` files from `utils/` directory
- `utils/math` — imports `utils/math.xz` directly
- Imported files must have matching `file <dirname>` declaration
- Path traversal (`..`) is blocked

### Built-in Functions

- `log(expr)` — prints any value to stdout

### String Escape Sequences

| Sequence | Result |
|----------|--------|
| `\n` | newline |
| `\t` | tab |
| `\\` | backslash |
| `\"` | double quote |
| `\0` | null character |

### Error Reporting

All errors include filename and line number:
```
[xzist] main.xz:42 — division by zero
```

Error types:
- Syntax errors (unexpected token, missing bracket)
- Type mismatches
- Undefined variable or function
- Division by zero
- Modulo by zero
- Integer overflow
- Recursion depth exceeded (128 calls)
- Return type validation

---

## Syntax Quick Reference

```xz
file main

import [ std ]

// Comments use //

function main() {
    // Variable declarations
    int x = 10
    float y = 3.14
    string name = "xzist"
    bool flag = true
    char letter = 'A'
    
    // Arithmetic
    int sum = x + 5
    int product = x * 2
    int remainder = x % 3
    
    // String concatenation
    string greeting = "Hello, " + name + "!"
    
    // Comparison and logical
    bool check = x > 5 && flag
    
    // If/else
    if (x > 5) {
        log("big\n")
    } else {
        log("small\n")
    }
    
    // For loop
    for (int i = 0, i < 10, i = i + 1) {
        log(i)
        log(" ")
    }
    log("\n")
    
    // Function call
    int result = add(3, 4)
    
    // Function with return
    log(result)
}
```

---

## Test Guide

### Quick Start

```bash
# Compile
clang -Wall -Wextra -o xz main.c

# Run test suite
./xz

# Run a program
./xz run
```

### Manual Testing

Create a test file:
```bash
cat > main.xz << 'EOF'
file main
import [ std ]

function main() {
    log("Hello, xzist!\n")
    int x = 42
    log("Answer: ")
    log(x)
    log("\n")
}
EOF

./xz run
```

### Automated Test Script

```bash
#!/bin/bash
# test_xzist.sh

PASS=0
FAIL=0

run_test() {
    local name="$1"
    local expected="$2"
    local file="$3"
    
    cp "$file" main.xz
    actual=$(./xz run 2>&1)
    
    if [ "$actual" = "$expected" ]; then
        echo "PASS: $name"
        PASS=$((PASS + 1))
    else
        echo "FAIL: $name"
        echo "  Expected: $expected"
        echo "  Got:      $actual"
        FAIL=$((FAIL + 1))
    fi
}

run_test "hello" "Hello!" <(echo 'file main
import [ std ]
function main() {
    log("Hello!")
}')

run_test "arithmetic" "8" <(echo 'file main
import [ std ]
function main() {
    log(3 + 5)
}')

run_test "fibonacci" "55" <(echo 'file main
import [ std ]
function fib(n: int) -> (int) {
    if (n <= 1) { return n }
    int a = fib(n - 1)
    int b = fib(n - 2)
    return a + b
}
function main() {
    log(fib(10))
}')

run_test "factorial" "120" <(echo 'file main
import [ std ]
function fact(n: int) -> (int) {
    if (n <= 1) { return 1 }
    return n * fact(n - 1)
}
function main() {
    log(fact(5))
}')

run_test "modulo" "1" <(echo 'file main
import [ std ]
function main() {
    log(7 % 3)
}')

run_test "string_concat" "hello world" <(echo 'file main
import [ std ]
function main() {
    log("hello" + " " + "world")
}')

echo ""
echo "Results: $PASS passed, $FAIL failed"
[ $FAIL -eq 0 ] && echo "All tests passed!" || exit 1
```

### Run All Examples

```bash
for f in examples/*.xz; do
    name=$(basename "$f" .xz)
    cp "$f" main.xz
    echo "=== $name ==="
    ./xz run
    echo ""
done
```

### Error Testing

```bash
# Test type error
echo 'file main
function main() {
    int x = "hello"
}' > main.xz

if ./xz run 2>&1 | grep -q "type mismatch"; then
    echo "PASS: type error caught"
fi

# Test division by zero
echo 'file main
function main() {
    int x = 10 / 0
}' > main.xz

if ./xz run 2>&1 | grep -q "division by zero"; then
    echo "PASS: division by zero caught"
fi

# Test undefined variable
echo 'file main
function main() {
    log(x)
}' > main.xz

if ./xz run 2>&1 | grep -q "undefined variable"; then
    echo "PASS: undefined variable caught"
fi

# Test undefined function
echo 'file main
function main() {
    nonexistent()
}' > main.xz

if ./xz run 2>&1 | grep -q "undefined function"; then
    echo "PASS: undefined function caught"
fi

# Test recursion depth
echo 'file main
function loop() {
    loop()
}
function main() {
    loop()
}' > main.xz

if ./xz run 2>&1 | grep -q "maximum call depth"; then
    echo "PASS: recursion depth caught"
fi
```

### Install Globally

```bash
# Option 1: Copy to /usr/local/bin
sudo cp xz /usr/local/bin/

# Option 2: Add project to PATH
echo 'export PATH="$PATH:/Users/aritpal/Code/Practice/xzist"' >> ~/.zshrc
source ~/.zshrc

# Now run from anywhere
mkdir ~/myproject && cd ~/myproject
# create main.xz here
xz run
```

### Performance Benchmarking

```bash
# Time execution with a compute-heavy program
cat > main.xz << 'EOF'
file main
import [ std ]

function fib(n: int) -> (int) {
    if (n <= 1) { return n }
    int a = fib(n - 1)
    int b = fib(n - 2)
    return a + b
}

function main() {
    log("fib(30) = ")
    log(fib(30))
    log("\n")
}
EOF

time ./xz run
```

### Compare with Other Languages

```bash
# Same fibonacci program in different languages

# xzist
time ./xz run

# Python
time python3 -c "
def fib(n):
    if n <= 1: return n
    return fib(n-1) + fib(n-2)
print(fib(30))
"

# Lua
time lua -e "
function fib(n)
    if n <= 1 then return n end
    return fib(n-1) + fib(n-2)
end
print(fib(30))
"
```

---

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

---

## Future Roadmap

| Feature | Complexity | Impact |
|---------|-----------|--------|
| `while` loops | Low | High |
| `break` / `continue` | Medium | High |
| Arrays / Lists | High | Very High |
| Structs / User types | High | Very High |
| `+=`, `-=` compound assignment | Low | Medium |
| `i++`, `i--` increment/decrement | Low | Medium |
| String comparison (`==`, `<`) | Low | Medium |
| `input()` — stdin reading | Medium | High |
| File I/O (`read()`, `write()`) | Medium | High |
| Closures / Lambda expressions | High | High |
| Multiple return values | Medium | Medium |
| Standard library (math, string utils) | Medium | High |
| Modules / Namespaces | High | Medium |
| Error handling (`try`/`catch`) | High | High |
| Compile-to-bytecode (JIT) | Very High | Very High |
