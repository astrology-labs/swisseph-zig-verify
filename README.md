# swisseph-zig-verify

Verification gate for [swisseph-zig](https://github.com/astrology-labs/swisseph-zig).

Holds the C oracle harnesses, corpus generators, and verification scripts
that prove bit-for-bit parity between the Zig port and the upstream C library.

## Setup

1. Clone both repos side by side:
```sh
git clone https://github.com/astrology-labs/swisseph
git clone https://github.com/astrology-labs/swisseph-zig
git clone https://github.com/astrology-labs/swisseph-zig-verify
```

2. Download ephemeris data files (see [swisseph-zig/docs/data-files.md]):
```sh
cd swisseph/ephe  # or any dir
wget https://www.astro.com/ftp/swisseph/ephe/sepl_18.se1
wget https://www.astro.com/ftp/swisseph/ephe/semo_18.se1
...
```

## Run verification

```sh
cd swisseph-zig-verify
make verify   # 22 corpora, 4.4M cases, 0 failures required
make abi      # 107 C-ABI symbols parity
make tools    # 4 CLI tools, byte-exact vs C oracles
make thread-safety  # concurrent swe_calc race test
```

Or with explicit paths:
```sh
./verify.sh --upstream=../swisseph --zig=../swisseph-zig --ephe=../swisseph/ephe
```

## Concurrency

The C library uses a global `swed` struct. On macOS, TLS is disabled
(`sweodef.h` excludes `__APPLE__`), making concurrent `swe_calc()` calls
race. On Linux, TLS helps for `swed` but non-TLS statics in `swehel.c`
and `swehouse.c` still race.

The Zig port fixes this by passing `*Swed`, `*DeltatCtx`, and `AstroModels`
explicitly. `verify/concurrent/thread_safety_test.zig` proves 0 races with
independent contexts per thread. The C-ABI layer (`swe_abi.zig`) uses
globals to match the C calling convention — it is single-threaded by
convention; use the Zig API for concurrent access.
