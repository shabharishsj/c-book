# parking

Calculates parking fees. A library in C17 without dependencies, and a small program.

## Start

    cmake -B build
    cmake --build build
    ./build/parking 90 monday       # prints: 240 cents

## Where is what?

- `src/parking.c`: the rules and prices. Changes every year.
- `src/main.c`: only reads the arguments.
- `test/`: run `ctest --test-dir build`.

## Good to know

- All prices are in cents, never in `double`.
- One day at most. Longer parking is divided by the caller.
