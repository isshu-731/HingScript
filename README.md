# HingScript

A Hinglish programming language, written from scratch in C++.
Files end in `.hn`.

## Build and run

```
g++ src/hing.cpp -o hing
./hing examples/hello.hn
```

## Example

```
rakho naam = poocho("Naam? ")
dikhao "Namaste ", naam, "\n"
```

## Features

- Types: numbers (with decimals), text, lists, dictionaries
- `rakho` variable, `dikhao` print (no automatic new line)
- `sach` (1), `jhooth` (0)
- `agar` / `warna agar` / `warna`
- `jabtak` (while), `har x mein list` (for)
- `roko` (break), `agla` (continue)
- `kaam` (function), `wapas` (return)
- `koshish` / `pakdo e` (try/catch), `phenko` (throw)
- `lao "file.hn"` (import)
- Operators: `+ - * / %`, `== != < > <= >=`, `aur`, `ya`, `nahi`
- Escapes: `\n \t \" \\`
- Comments: `#`

## Built-ins

| Name | Use |
|---|---|
| `poocho(msg)` | take input |
| `lambai(x)` | length |
| `jodo(list, x)` | add to list |
| `nikalo(list)` | remove last item |
| `number(x)`, `text(x)` | convert |
| `chabi(d)` | dictionary keys |
| `hai(d, key)` | is the key there? |
| `padho(file)` | read a file |
| `likho(file, text)` | write a file |

## Current downsides

- Slow: variables are looked up by name
- No real Boolean type, no null, no OOP
- A function cannot reassign a global variable
- Lists and dictionaries compare by printed form, so `[1] == ["1"]` is true
- Text works byte by byte, so Devanagari indexing and length are wrong
- Dictionary keys become text and are sorted
- Large whole numbers lose precision
- Errors show a line number but not the file name
- Self-containing lists leak memory
- Call depth is limited to about 1000
- No interactive mode and no standard library

## Credits

Built with assistance from Claude by Anthropic.