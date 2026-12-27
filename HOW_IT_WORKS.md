# How HingScript works

```
source -> lexer -> parser -> compiler -> VM
```

| File | Job |
|---|---|
| `lexer.h` | splits text into tokens |
| `parser.h` | builds a tree, handles `lao` |
| `compiler.h` | turns the tree into bytecode |
| `vm.h` | runs the bytecode |
| `builtins.h` | built-in functions |
| `value.h` | data types |
| `hing.cpp` | runs files and interactive mode |

## Example: `rakho x = 2 + 3`

Tokens: `rakho` `x` `=` `2` `+` `3`

Tree:

```
rakho x
  +
    2
    3
```

Bytecode:

```
PUSH 2
PUSH 3
ADD
STORE_GLOBAL x
```

The VM pushes 2 and 3 on a stack, `ADD` replaces them with 5,
and `STORE_GLOBAL` saves it.

## Other ideas

- Variables get a slot number at compile time, so no name search.
- `agar` and loops are jumps between instructions.
- Each function call gets a frame with its own local variables.
- `koshish` saves a recovery point. On an error, the VM returns
  to it and gives the message to `pakdo`.
- Every instruction remembers its file and line for errors.