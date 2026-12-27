# HingScript Guide

Files end in `.hn`. Comments start with `#`.

## Print and input

```
dikhao "Umar: ", 20, "\n"     # no automatic new line
rakho n = poocho("Number? ")
```

## Variables and types

```
rakho x = 5
rakho naam = "Ravi"
rakho ok = sach               # sach = 1, jhooth = 0
```

## Operators

`+ - * / %`  `== != < > <= >=`  `aur` `ya` `nahi`

`+` also joins text. Use `text(5)` or `number("5")` to convert.

## Conditions

```
agar x > 10 {
    dikhao "bada\n"
} warna agar x > 3 {
    dikhao "theek\n"
} warna {
    dikhao "chhota\n"
}
```

## Loops

```
rakho i = 0
jabtak i < 5 {
    rakho i = i + 1
    agar i == 2 { agla }      # skip
    agar i == 4 { roko }      # stop
}

har item mein [1, 2, 3] { dikhao item, "\n" }
```

## Lists and dictionaries

```
rakho l = [1, 2]
jodo(l, 3)
rakho l[0] = 10
dikhao l, lambai(l), nikalo(l), "\n"

rakho d = {"naam": "Ravi"}
rakho d["umar"] = 20
har k mein d { dikhao k, ": ", d[k], "\n" }
dikhao hai(d, "umar"), chabi(d), "\n"
```

## Functions

```
rakho total = 0

kaam jod(a) {
    bahar total               # change the global
    rakho total = total + a
    wapas total
}
dikhao jod(5), "\n"
```

Without `bahar`, `rakho` inside a function makes a local variable.

## Errors

```
koshish {
    phenko "kuch gadbad"
} pakdo e {
    dikhao e, "\n"
}
```

## Files and imports

```
likho("a.txt", "hello")
dikhao padho("a.txt"), "\n"
lao "lib.hn"                  # looks beside the current script
```