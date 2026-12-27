# HingScript

A Hinglish programming language with its own bytecode compiler
and VM, written from scratch in C++.

## Build and run

```
g++ -O2 src/hing.cpp -o hing
./hing examples/guessing_game.hn     # run a file
./hing                      # interactive mode
```

## Example

```
rakho naam = poocho("Naam? ")
dikhao "Namaste ", naam, "\n"
```

- [GUIDE.md](GUIDE.md): learn the language
- [HOW_IT_WORKS.md](HOW_IT_WORKS.md): the internals

## Features

- Numbers, text, booleans, lists, dictionaries, `khali`
- Conditions, loops, functions
- Error handling, imports, files
- Time, random, maths and text built-ins

## New in v1.2

- Real `sach` / `jhooth` and `khali`
- Many new built-ins
- Interactive mode
- Errors show the file name
- Fixed: `[1] == ["1"]` is now `jhooth`

## Current downsides

- No OOP
- Grammar still follows Python's word order
- Some built-in names are English
- Text works byte by byte, so Devanagari length is wrong
- Self-containing lists leak memory
- Call depth is limited to about 1000

## Credits

Built with assistance from Claude by Anthropic.