# How HingScript Works

Your code goes through four steps:

```text
text -> lexer -> tokens -> parser -> tree -> compiler -> bytecode -> VM
```

| File | Job |
|---|---|
| `src/lexer.h` | cuts text into tokens |
| `src/parser.h` | builds a tree |
| `src/compiler.h` | turns the tree into bytecode |
| `src/vm.h` | runs the bytecode |
| `src/value.h` | the kinds of values |
| `src/builtins.h` | built-in functions |
| `src/hing.cpp` | runs files and the live prompt |

We follow one line: `x mein 2 + 3 rakho`

## 1. Lexer

It splits the text into small pieces and notes the line of each:

```text
NAME x | KEYWORD mein | NUMBER 2 | SYMBOL + | NUMBER 3 | KEYWORD rakho
```

## 2. Parser

It builds a tree that shows what belongs to what:

```text
rakho x
  +
    2
    3
```

Because the verb comes last, the parser first reads a value, then looks at the next word (`sentence()`). `mein` means store, `dikhao` means print, `wapas do` means return.

`expression()` handles priority, so `*` binds before `+`. An operator must be on the same line as the value before it, which is how the parser knows where a statement ends. `body()` reads statements until `khatam`.

## 3. Compiler

It walks the tree and writes simple instructions:

```text
PUSH 2
PUSH 3
ADD
STORE_GLOBAL x
```

Each variable name gets a slot number, so the VM never searches by name while running. Loops and `agar` become jumps. `3 baar karo` becomes a loop with a hidden counter.

## 4. VM

The VM keeps a **stack**. `PUSH` puts a value on it, `ADD` takes two and puts back the answer, `STORE` takes one and saves it.

Each function call gets a **frame**: its own place in the code and its own variables. A limit of 1000 frames stops endless recursion.

## Special variables

A normal variable is just a value. A special one also carries `Powers`: its flags, its limits and its history.

Every ordinary store goes through `write()`:

1. `pakka`: stop with an error
2. `had`: squeeze the number inside the limits
3. `yaad`: save the old value
4. `nazar`: print the change

`pehle_jaisa karo` takes the last value back out of the history.

## Errors

Every instruction remembers its file and line. Errors are thrown as text. `koshish` records where to continue, and the VM jumps there when something fails.

For an unknown name, `distance()` counts how many letters must change to turn it into each known name, and the closest one is suggested.

## Safety

- Code nested too deeply is rejected instead of crashing
- Lists and dictionaries are shared, not copied
- Very deep lists are freed one at a time (`share()`)

A list that contains itself is never freed until the program ends.
