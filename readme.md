## Overview

This lexer and parser started as my compiler course project for a V-like language in C/C++.  
I later extended it further by adding a cleaner AST-based frontend design and a semantic analysis phase on top of the original parsing work.

The project is now a practical V-like subset parser rather than just a syntax-only classroom prototype.

## Build

```bash
bison -d parser.y
flex lexer.l
g++ -std=c++17 lex.yy.c parser.tab.c frontend.cpp -o compiler -lfl
```

## Run

```bash
./compiler < test/valid.v
./compiler < test/valid2.v
./compiler < test/invalid.v
./compiler < test/error.v
```

## What It Supports

- lexical analysis using Flex
- parsing using Bison
- AST construction for expressions, statements, functions, blocks, arrays, and structs
- semantic analysis after parsing
- `module` and `import`
- function declarations with typed parameters and optional return types
- methods with receivers like `fn (u User) score() int`
- function calls
- variable declarations with `:=`
- typed declarations with `=`
- mutable declarations using `mut`
- assignment to variables, indexed array elements, and struct members
- arithmetic, comparison, logical, and unary expressions
- `if / else if / else`
- conditional loops like `for (x < y) {}` and infinite `for {}`
- `return`, `break`, and `continue`
- struct declarations
- struct literals like `User{name: 'sam', points: 10}`
- struct member access like `box.width`
- array types like `[]int`
- array literals like `[1, 2, 3]`
- arrays of structs like `[User{...}, User{...}]`
- indexed expressions like `arr[i]`
- C-style loops like `for mut i := 0; i < n; i = i + 1 {}`
- newline-based statement separation, so semicolons are optional

## Semantic Checks

- undeclared variables
- undeclared functions
- duplicate declarations in the same scope
- duplicate struct fields
- wrong number of function arguments
- argument type mismatches
- return type mismatches
- invalid reassignment of immutable variables
- invalid `if` and `for` condition types
- invalid field access
- invalid array indexing
- unknown declared types in variables, parameters, returns, and struct fields

## Limitations

- this is still a practical V-like subset, not the full V language specification
- full V type system support is not implemented
- no enums, interfaces, generics, sum types, maps, or pattern matching
- no module resolution beyond basic parsing
- no standard library integration beyond basic builtin checks like `print`, `println`, and `len`
- semantic analysis is limited to frontend checks and does not include full type inference or backend code generation

## Notes

- conditional `if` and `for` forms currently require parentheses around the condition
- C-style `for` loops use the form `for init; condition; update {}`
- the project currently focuses on correctness of parsing and semantic validation for a core subset of V
