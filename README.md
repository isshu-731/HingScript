# HingScript

A Hinglish programming language with its own bytecode compiler
and VM, written from scratch in C++.

## Build and run

```
g++ -O2 src/hing.cpp -o hing
./hing examples/test.hn
```

## Example

```
rakho naam = poocho("Naam? ")
dikhao "Namaste ", naam, "\n"
```

See [GUIDE.md](GUIDE.md) to learn the language and
[HOW_IT_WORKS.md](HOW_IT_WORKS.md) for the internals.

## Features

- Numbers, text, lists, dictionaries
- Conditions, loops, functions
- Error handling, imports, file read and write
- `bahar` to change global variables from a function

## New in v1.1

- Faster: numbered variable slots and separate operator instructions
- Added `bahar`

## Current downsides

- No OOP, null or real Boolean type
- No interactive mode or standard library
- Text works byte by byte, so Devanagari length is wrong
- `[1] == ["1"]` is true
- Errors don't show the file name
- Self-containing lists leak memory
- Call depth is limited to about 1000

## Credits

Built with assistance from Claude by Anthropic.