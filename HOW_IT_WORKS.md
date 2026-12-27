# How Hing works

```
source -> lexer -> parser -> compiler -> VM
```

| File | Job |
|---|---|
| `lexer.h` | splits text into tokens |
| `parser.h` | builds a tree, handles `lao` |
| `compiler.h` | turns the tree into bytecode |
| `vm.h` | runs bytecode, has built-ins |
| `value.h` | defines Hing's data types |
| `hing.cpp` | connects everything |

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
MATH +
STORE x
```

The VM keeps a stack. It pushes 2 and 3, replaces them with 5,
then stores 5 in `x`.

## Other ideas

- `agar` and loops are jumps between instructions.
- Each function call gets a frame with its own variables.
- `koshish` saves a recovery point. On an error, the VM returns
  to it and gives the message to `pakdo`.