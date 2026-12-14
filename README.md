# haversine

Generates random coordinate pairs and compares haversine distance
distributions for uniform vs clustered sampling.

## Build

    ./compile.sh build

or directly:

    clang -std=c11 -Wall -Wextra -Ibuild *.c build/cJSON.c -lm -o main

## Usage

    ./main [mode] [pair_count] [seed]

Modes:

- `uniform` (default) — pairs spread uniformly over the globe
- `cluster` — pairs drawn from 4 clusters generated from the seed
- `cluster_test` — prints each generated pair plus a distance summary

Examples:

    ./main uniform 100000 12345 > uniform.json
    ./main cluster 10000 12345 > cluster.json
    ./main cluster_test 10 12345

JSON goes to stdout, summary statistics to stderr, so `>` captures clean data:

    {"pairs" :[
    {"x0":...,"y0":...,"x1":...,"y1":...},
    {"x0":...,"y0":...,"x1":...,"y1":...}
    ]
    }

In addition, each mode writes the same `{"pairs":[...]}` structure to a file:

- `uniform` → `uniform_pairs.json`
- `cluster` → `cluster_pairs.json`

Output is deterministic for a given seed.

## Layout

- `haversine.c/h` — reference haversine distance
- `uniform.c/h` — xorshift32 RNG and uniform pair sampling
- `cluster.c/h` — cluster config generation and clustered pair sampling
- `generatejson.c/h` — JSON emission and distance statistics
- `build/` — vendored cJSON
