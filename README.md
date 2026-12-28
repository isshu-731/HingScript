# HingScript

A programming language in Hinglish, written from scratch in C++. Code reads like a Hindi sentence: the value comes first and the action comes last.

```hn
naam mein "Duniya" rakho
"Namaste ", naam, "\n" dikhao
```

Files end in `.hn`.

## Features

- Hinglish grammar with `khatam` to close blocks
- `yaad`: variables that remember old values, with undo
- `pakka`: constants
- `nazar`: watch a variable change
- `had`: keep a number inside limits
- Friendly errors with spelling suggestions
- Functions, loops, lists, dictionaries, error handling, imports, files
- Own lexer, parser, bytecode compiler and stack VM

## Build

You need `g++` with C++17.

```sh
g++ -O2 src/hing.cpp -o hing
```

## Run

```sh
./hing examples/test_v2.hn   # run a file
./hing                       # live mode, 'band' cancels a block or exits
```

## A taste

```hn
score mein 10 yaad rakho
score mein 25 rakho
"Pehle: ", pichla(score), "\n" dikhao
score pehle_jaisa karo
"Ab: ", score, "\n" dikhao
```

Output:

```text
Pehle: 10
Ab: 10
```

## Upgrading from 2.0

| 2.0 | 2.1 |
|---|---|
| `jabtak x karo` | `jabtak x tabtak karo` |
| `list mein har x` | `list mein har x ke liye` |
| `koshish` | `koshish karo` |
| `lao "file.hn"` | `"file.hn" lao` |
| `bahar x` | `bahar_wala x` |
| `pehle_ka(x)` | `pichla(x)` |
| `x wapas_lo` | `x pehle_jaisa karo` |
| `agla` | `aage_badho` |

## Upgrading from 1.x

Version 2 is **not** backward compatible. Old programs need rewriting.

| 1.x | 2.x |
|---|---|
| `rakho x = 5` | `x mein 5 rakho` |
| `dikhao x` | `x dikhao` |
| `{ ... }` blocks | `... khatam` |
| `number()` | `ank()` |
| `text()` | `shabd()` |
| `random()` | `koi_bhi()` |
| `min()` | `sabse_chhota()` |
| `max()` | `sabse_bada()` |

## Current limits

- No classes or objects (on purpose)
- No packages or package manager
- A `pakka` list cannot be reassigned, but its items can still change
- `yaad` and `nazar` see reassignment, not changes inside a list or dictionary
- `yaad` keeps the last 100 values
- `lambai`, `hissa`, `bade` and `chhote` work on bytes, so they suit English letters, not Devanagari or emoji
- Up to about 1000 nested function calls

## Docs

- [GUIDE.md](GUIDE.md): how to write HingScript
- [HOW_IT_WORKS.md](HOW_IT_WORKS.md): how the interpreter works

## License

MIT. See [LICENSE](LICENSE).

Built with assistance from Anthropic's Claude.
