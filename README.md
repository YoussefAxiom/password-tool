# Password Generator & Checker

A small console program in C++ that generates a random password from the character types you choose, and rates the strength of a password you type.

## What it does

- Generate: asks for a length (8-64), then which kinds of characters to use (lowercase, uppercase, digits, symbols). At least one kind is required.
- Check: reads a password, shows its length and which kinds of characters it contains, then gives a score out of 7 and a label (weak / medium / strong).
- The score gives points for length (8, 12, 16 characters), for each kind of character used, and takes points away for common weak patterns and for a password made of one repeated character.

## How to build and run

You need a C++ compiler. With g++:

```bash
g++ -std=c++17 main.cpp -o password
./password
```

## How the character types are stored

The four character types are bit flags, so they can be combined in one integer with `|` and tested with `&`:

```
USE_LOWER = 1   (0001)
USE_UPPER = 2   (0010)
USE_DIGITS = 4  (0100)
USE_SYMBOLS = 8 (1000)
```

Picking lowercase and digits gives `1 | 4 = 5` (0101), and `flags & USE_DIGITS` tells you whether digits are included.

## What I learned

- Using bit flags with `|` and `&` instead of four separate `bool`s.
- Generating random characters with `<random>` (`random_device` for the seed, `mt19937` and `uniform_int_distribution` for the picks).
- Analysing a string character by character with `islower`, `isupper`, `isdigit`, and looking for weak patterns with `find`.
- Turning a score into a clear label and a short tip, instead of only printing a number.

## Interview question

**Why is `std::random_device` the right source here, and `rand()` the wrong one?**

`rand()` is a deterministic sequence seeded from a predictable value, so two runs can produce the same password and an attacker who sees one output can narrow the next. `std::random_device` asks the operating system for entropy, which is what a password generator needs; it is slower, and that is the correct trade for something generated once per user action.

