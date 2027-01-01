# C Lexical Analyzer

A small C11 lexical analyzer that reads C source code and prints each token with its category and source position.

## Files

- `main.c` — reads a source file or standard input and prints the tokens.
- `lexer.c` — tokenization logic.
- `lexer.h` — token definitions and function declarations.
- `sample.c` — sample input.
- `Makefile` — build and clean commands.

## Features

Recognizes:
- C keywords (including C11 keywords)
- Identifiers
- Integer and basic decimal/exponent floating-point constants
- String and character literals, including escaped characters
- Operators, including common multi-character operators (`==`, `++`, `+=`, `&&`, `<<=`, etc.)
- Separators such as parentheses, braces, brackets, commas and semicolons
- Preprocessor `#` symbols
- Unknown characters

Whitespace and `//` and `/* ... */` comments are skipped. Each reported token includes its line and column.

## Build on macOS

Open Terminal and change to this project directory:

```bash
cd /path/to/c_lexical_analyzer
```

Compile with Clang:

```bash
clang -std=c11 -Wall -Wextra -pedantic main.c lexer.c -o lexer
```

Or use the Makefile:

```bash
make
```

## Run

Analyze the included sample:

```bash
./lexer sample.c
```

Analyze another C file:

```bash
./lexer your_program.c
```

Run interactively (finish input with Ctrl+D):

```bash
./lexer
```

Clean generated object files and executable:

```bash
make clean
```

## Example

Input (`sample.c`):

```c
int count = 25;
float price = 12.5f;
if (count >= 10 && price != 0) count++;
```

Representative output:

```text
LINE   COL    TOKEN TYPE       LEXEME
----------------------------------------------------
1      1      Keyword          int
1      5      Identifier       count
1      11     Operator         =
1      13     Integer          25
1      15     Separator        ;
2      1      Keyword          float
2      7      Identifier       price
2      13     Operator         =
2      15     Float            12.5f
2      20     Separator        ;
3      1      Keyword          if
3      4      Separator        (
3      5      Identifier       count
3      11     Operator         >=
3      14     Integer          10
3      17     Operator         &&
3      20     Identifier       price
3      26     Operator         !=
3      29     Integer          0
3      30     Separator        )
3      32     Identifier       count
3      37     Operator         ++
3      39     Separator        ;
```

The exact line and column values are based on the source file's spacing.
