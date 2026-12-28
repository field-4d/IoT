# Host test of the BER decoder (packing A)

Run from this folder with the host C compiler (`cc`, any C99 compiler) and GNU make:

```shell
make all        # make test, make controls, make golden-check
```

- `make test`: the checks. They must pass.
- `make controls`: the negative controls. Each one is a planted fault or the old code, and each must FAIL. The target passes only
  when every control failed.
- `make golden-check`: regenerates the golden files from 7fe581df's own `ber.c` (extracted by `git show`) and compares them with
  the committed ones.

## How ber.c runs on the host

`harness.c` includes a `ber.c` (this branch's, or 7fe581df's) against `stubs/`, which hold just enough of Contiki-NG for `ber.c`
to compile: the process macros, `uip_ipaddr_t`, `simple_udp`, and `LOG_INFO` as `printf`. Every `printf` of `ber.c` is captured.
So the JSON the test reads is printed by the BER's own `udp_rx_callback`, with the same stubs for both versions. The stubs are a
RECONSTRUCTION: no host stub set for these headers was found in Contiki-NG or in the field-4d repositories (see the PR).
`ber-packed.c` needs no stub: it is pure C99 and the test compiles the same file the BER builds.

## Files

| file | what |
|---|---|
| `test_packed.c` | the decoder checks: round trips, rejects, the JSON of every packed frame against case 76 and case 16 of the same ber.c, the OPT3001 word sweep, the formatter |
| `pack_host.c` | a host packer written to the plan's section 2 tables (stands in for the SP's packer, PR 3) |
| `feed_main.c` | `feed_new` / `feed_ref`: print what ber.c prints for each frame of a vectors file |
| `vectors/legacy.txt`, `vectors/packed.txt` | the frames (emitted by `test_packed --emit-legacy` / `--emit-packed`; `make test` checks they are unchanged) |
| `vectors/literal.txt`, `vectors/make_literal.py` | two frames computed from the tables alone with Python's `struct`, an anchor independent of the C packer |
| `golden/legacy-7fe581df.txt` | what the 2.0.2 BER (7fe581df) prints for the legacy frames |
| `golden/packed-7fe581df.txt` | what the 2.0.2 BER prints for the packed frames: `Unexpected data length received.` for each (the control) |
| `vectors/sign.txt`, `sign_check.sh` | the frost-sign frames (case 76, 44 B, 56 B) holding -1, -50, -99, 0, 50, 12345 and -12345, and the strings each must print; the 7fe581df BER fails them (prints -50 as 0.50) |
| `golden_diff.sh` | compares a branch output with a golden; with no option byte-equal, each option allows one named change |
| `json_of.sh`, `rejects.sh`, `ref_lacks_packed.sh` | small awk checks over the feed outputs |

The recorded vectors hit1 and hit2 are the debugger reads of `payloadBaseBuffer` on Idan's board (field-4d/imf4d e1cae636,
`docs/bench/run-2026-12-26-main-bench/reads/decode-read-1.txt:5,7`); the 76 bytes on air are those ints in little-endian.
