# HingScript Guide (v1.2)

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
rakho ok = sach               # or jhooth
rakho kuch = khali            # empty
dikhao kism(x), "\n"          # number
```

## Operators

`+ - * / %`  `== != < > <= >=`  `aur` `ya` `nahi`

`+` also joins text. Convert with `text(5)` or `number("5")`.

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
rakho l = [3, 1, 2]
jodo(l, 4)                    # add
rakho l[0] = 10
dikhao kram(l), lambai(l), nikalo(l), "\n"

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

## Built-ins

| Use | Names |
|---|---|
| Time | `ruko(sec)` `samay()` `tareekh()` |
| Random | `random(low, high)` |
| Maths | `jad(x)` `ghaat(x, y)` `gol(x)` `neeche(x)` `upar(x)` `abs(x)` `min(a, b)` `max(a, b)` |
| Split, join | `todo(text, sep)` `milao(list, sep)` |
| Text | `bade(t)` `chhote(t)` `saaf(t)` `dhundo(t, part)` `badlo(t, old, new)` `hissa(t, start, len)` |

## Interactive mode

Run `./hing`, type code, and `band` to exit.
Keep `} warna {` on one line there.