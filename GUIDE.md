# HingScript 2.1 Guide

## The one rule

The action goes at the end.

```hn
x mein 5 rakho          # put 5 in x
x, "\n" dikhao          # show x
```

`#` starts a comment. Put one statement on each line.

## Values

| Kind | Example |
|---|---|
| number | `10`, `3.5` |
| text | `"namaste"` |
| boolean | `sach`, `jhooth` |
| nothing | `khali` |
| list | `[1, 2, 3]` |
| dictionary | `{"naam": "Ravi", "umar": 16}` |

## Printing and input

`dikhao` adds no new line by itself. Write `"\n"` for one, `"\t"` for a tab. Separate many values with commas.

```hn
naam mein poocho("Tumhara naam? ") rakho
"Hello ", naam, "\n" dikhao
```

`poocho` always gives text. Use `ank()` to make it a number.

```hn
umar mein ank(poocho("Umar? ")) rakho
"Agle saal: ", umar + 1, "\n" dikhao
```

## Operators

- Maths: `+ - * / %`
- Compare: `== != < > <= >=`
- Logic: `aur`, `ya`, `nahi`

`+` also joins two texts. To join text and a number, use `shabd()`.

```hn
"Score: " + shabd(10) + "\n" dikhao
```

## Conditions

```hn
n mein 7 rakho
agar n > 10 toh
    "bada\n" dikhao
warna agar n > 5 toh
    "theek\n" dikhao
warna
    "chhota\n" dikhao
khatam
```

The whole chain needs only one `khatam`.

## Loops

```hn
3 baar karo
    "hi " dikhao
khatam

i mein 0 rakho
jabtak i < 10 tabtak karo
    i mein i + 1 rakho
    agar i == 2 toh aage_badho khatam    # skip
    agar i > 4 toh roko khatam     # stop
    i, " " dikhao
khatam

["aam", "kela"] mein har fal ke liye
    fal, " " dikhao
khatam
```

`har` also works on text (each character) and dictionaries (each key).

## Functions

```hn
kaam jod(a, b)
    a + b wapas do
khatam

jod(2, 3), "\n" dikhao
```

`wapas do` alone returns `khali`.

Variables made inside a `kaam` stay inside it. It can read outside variables. To change one, say `bahar_wala` first.

```hn
ginti mein 0 rakho

kaam badhao()
    bahar_wala ginti
    ginti mein ginti + 1 rakho
khatam

badhao()
ginti, "\n" dikhao
```
Without `bahar_wala`, assigning to that name makes a new variable inside the `kaam`. The outside one stays unchanged and there is no error.

## Lists and dictionaries

Counting starts at 0.

```hn
l mein [10, 20] rakho
jodo(l, 30)              # add at the end
l[0] mein 99 rakho
l, " ", lambai(l), "\n" dikhao
nikalo(l), "\n" dikhao   # remove the last one

d mein {"naam": "Ravi"} rakho
d["umar"] mein 16 rakho
d mein har k ke liye
    k, ": ", d[k], "\n" dikhao
khatam
hai(d, "naam"), "\n" dikhao
```

## Special variables

Add these words before `rakho`. You can combine them.

### yaad: remembers

```hn
score mein 10 yaad rakho
score mein 25 rakho
pichla(score), "\n" dikhao    # 10
score pehle_jaisa karo          # undo
score, "\n" dikhao              # 10
```

`pichla` gives `khali` if there is no old value yet. Writing `yaad rakho` again starts a fresh memory, so declare it once, outside loops.

### pakka: never changes

```hn
pi mein 3.14 pakka rakho
koshish karo
    pi mein 3 rakho
pakdo e
    e, "\n" dikhao
khatam
```

### nazar: tells every change

```hn
coins mein 0 nazar rakho
coins mein 10 rakho      # prints [nazar] coins: 0 -> 10
```

### had: limits

```hn
health mein 100 had(0, 100) rakho
health mein health + 50 rakho
health, "\n" dikhao      # 100
health mein -5 rakho
health, "\n" dikhao      # 0
```

### Together

```hn
hp mein 100 yaad nazar had(0, 100) rakho
hp mein hp - 30 rakho
hp pehle_jaisa karo
```

## Errors

```hn
koshish karo
    "kuch galat hua" phenko
pakdo e
    "Pakda: ", e, "\n" dikhao
khatam
```

A spelling mistake gets a suggestion:

```text
'scor' nahi mila. Kya aap 'score' likhna chahte the?
```

## Using other files

`lao` runs another file and makes its functions usable. The path starts from the current file's folder.

```text
"helper.hn" lao
```

## Built-in functions

| Kaam | What it does |
|---|---|
| `poocho(sawaal)` | read a line |
| `ank(x)` | make a number |
| `shabd(x)` | make text |
| `kism(x)` | name of the kind |
| `lambai(x)` | length |
| `jodo(list, x)` | add to the end |
| `nikalo(list)` | remove and give the last item |
| `kram(list)` | sorted copy |
| `milao(list, sep)` | list to text |
| `todo(text, sep)` | text to list |
| `chabi(dict)` | all keys |
| `hai(dict, key)` | is the key there? |
| `bade(t)`, `chhote(t)` | capital or small letters |
| `saaf(t)` | trim spaces |
| `dhundo(t, part)` | position, or -1 |
| `badlo(t, old, new)` | replace |
| `hissa(t, start, length)` | part of a text |
| `jad(n)`, `ghaat(a, b)` | square root, power |
| `gol(n)`, `neeche(n)`, `upar(n)` | round, floor, ceil |
| `abs(n)` | remove the minus sign |
| `sabse_chhota(a, b)`, `sabse_bada(a, b)` | smaller, bigger |
| `koi_bhi(a, b)` | random whole number from a to b |
| `padho(file)`, `likho(file, x)` | read, write a file |
| `samay()`, `tareekh()` | seconds since 1970, date and time |
| `ruko(seconds)` | wait |

## Special words

`rakho dikhao mein agar toh warna khatam jabtak tabtak karo baar har ke liye roko aage_badho kaam wapas do pehle_jaisa bahar_wala aur ya nahi sach jhooth khali koshish pakdo phenko lao yaad pakka nazar had`

These cannot be variable names. The old words `agla`, `bahar` and `wapas_lo` are reserved too, so errors can show the new spelling.

## Example: guessing game

```hn
jawab mein koi_bhi(1, 100) pakka rakho
koshishein mein 0 rakho

jabtak sach tabtak karo
    andaza mein ank(poocho("1 se 100: ")) rakho
    koshishein mein koshishein + 1 rakho
    agar andaza == jawab toh
        "Sahi! Koshishein: ", koshishein, "\n" dikhao
        roko
    warna agar andaza < jawab toh
        "Bada socho\n" dikhao
    warna
        "Chhota socho\n" dikhao
    khatam
khatam
```
