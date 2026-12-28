# Open Watcom optimisation ideas for NEC V20 + Intel 8087

## Goal and assumptions

Optimise 16-bit DOS C/C++ programs for an NEC V20 CPU, optionally paired with a physical Intel 8087 coprocessor. The ideas below are **proposals to test**, not established speed improvements. Hardware and memory wait states matter.

## Baseline builds

```sh
# V20, software floating point
wcl -bt=dos -1 -fpc -ox -ms program.c

# V20, x87 with software emulation fallback
wcl -bt=dos -1 -fpi -ox -ms program.c

# V20 with a working physical 8087
wcl -bt=dos -1 -fpi87 -ox -ms program.c

# Conservative CPU baseline
wcl -bt=dos -0 -fpi87 -ox -ms program.c
```

- `-0`: 8086/8088 instruction selection.
- `-1`: 80186/80188 instruction selection, a useful baseline for V20.
- `-ox`: extensive compiler optimisation.
- `-ms`: small memory model; change if code or data size requires it.
- `-fpc`: floating-point library calls rather than inline x87.
- `-fpi`: inline x87 with emulator support.
- `-fpi87` (or `-7`): inline x87 without emulator; requires a working coprocessor.

The V20 does **not** have a dedicated Open Watcom CPU target. `-1` is not a V20 timing model. Do not assume `-2` is safe merely because the V20 supports some later real-mode instructions.

## CPU-specific optimisation ideas

| Idea | Why it may help | How to validate |
|---|---|---|
| Build a V20 timing cost table | Intel 8088/80186 cycle costs are not necessarily V20 costs | Extract exact opcode/addressing-mode timings from NEC manuals; benchmark representative sequences |
| Prefer compact encodings when flags permit | V20 has an 8-bit external bus and a four-byte prefetch queue | Compare equal-function loops with different code sizes |
| Tune register allocation | Avoid loads/stores and pressure on the external bus | Disassemble and count memory references; measure runtime |
| Re-evaluate memory read-modify-write forms | A short encoding is not always faster than register operations | Compare memory forms against explicit load/operate/store |
| Tune loop and branch selection | Taken branches affect prefetch availability | Compare `LOOP` with `DEC`/`JNZ`, preserving flags semantics |
| Exploit V20-only bit/BCD instructions selectively | Specialised opcodes might replace longer sequences | Hand-code isolated routines and benchmark before proposing compiler patterns |
| Compare `-0` and `-1` outputs | The instruction mix and encodings can change | Benchmark on the same physical machine |

### Important correctness constraints

- `INC` and `ADD reg,1` differ in carry-flag behaviour.
- `LOOP` and `DEC`/`JNZ` differ in flag behaviour.
- `-1` permits 80186-style instructions; binaries may not run on a stock 8088.
- Never assign precise V20 cycles using an Intel 8088 timing table.
- Prefetch stalls, branches, DMA refresh, wait states and surrounding code can dominate isolated instruction costs.

## 8087-specific optimisation ideas

1. **Use hardware x87 code** with `-fpi87` if the machine has a verified functioning 8087. Keep `-fpi` as a portable fallback build.
2. **Inspect emitted x87 sequences** for redundant `FLD`/`FSTP` operations and unnecessary spills to memory.
3. **Reduce x87 stack traffic** by keeping intermediate results on the eight-entry x87 register stack when safe.
4. **Investigate CPU/FPU overlap**: the 8087 is a separate coprocessor, but opportunities to overlap independent V20 work with floating-point operations must be measured and must preserve synchronisation and exceptions.
5. **Avoid needless floating-point conversions** between integers and floating-point values in hot loops.
6. **Benchmark maths-library calls** (`sqrt`, trigonometric functions, division) against appropriate alternatives, including fixed-point only where numerical precision permits.
7. **Check waiting/synchronisation instructions** and exception behaviour; removing waits blindly is unsafe.
8. **Preserve ABI consistency** across separately compiled modules: x87 and non-x87 calling conventions and libraries may differ.

## Proposed Open Watcom code-generator work

### Phase 1: Measure before modifying

- Freeze a compiler revision and record all build flags.
- Build representative integer, memory, branch, string, floating-point and mixed workloads.
- Capture generated assembly and executable size.
- Time repeated runs on the actual V20, with and without 8087, controlling clock rate and wait states.
- Compare `-0` versus `-1`, `-ox` versus size-oriented builds, and `-fpc`/`-fpi`/`-fpi87`.

### Phase 2: Targeted improvements

- Introduce a V20-specific instruction-cost table for the 16-bit backend.
- Adjust instruction selection using measured V20 timings and encoded instruction length.
- Reassess register-allocation and loop transformations using full-loop benchmarks.
- Add optional, explicitly V20-only peephole transformations with flag-correctness tests.
- Investigate x87 stack scheduling, spill reduction and conservative CPU/FPU overlap.

### Phase 3: Regression testing

- Validate arithmetic results, flags, stack state, floating-point exceptions and calling conventions.
- Test with and without the 8087; confirm that hardware-only builds fail gracefully or are clearly labelled.
- Benchmark on physical hardware rather than relying solely on emulator timing.
- Keep the standard `-0`/`-1` behaviour unchanged unless a new explicit V20 target is selected.

## Suggested benchmark matrix

| CPU | FPU | Compiler flags | Purpose |
|---|---|---|---|
| V20 | None | `-1 -fpc -ox` | Software floating-point baseline |
| V20 | 8087 | `-1 -fpi -ox` | Hardware plus emulation-capable build |
| V20 | 8087 | `-1 -fpi87 -ox` | Hardware-only floating point |
| V20 | 8087 | `-0 -fpi87 -ox` | Compare 8086-compatible instruction selection |
| 8088 | 8087 | `-0 -fpi87 -ox` | Stock-compatible reference, if available |

For each run, record machine, CPU stepping, clock, RAM wait states, compiler revision, binary size, elapsed time and numerical correctness. Do not interpret an isolated cycle count as end-to-end application performance.

## References

1. [Open Watcom V2 C/C++ User's Guide](https://open-watcom.github.io/open-watcom-v2-wikidocs/cguide.html) — compiler and 16-bit ABI documentation.
2. [Watcom compiler options](https://users.pja.edu.pl/~jms/qnx/help/watcom/compiler-tools/cpopts.html) — CPU and floating-point options.
3. [Watcom 16-bit assembly language considerations](https://users.pja.edu.pl/~jms/qnx/help/watcom/compiler16/ccall16.html) — `fpc`, `fpi`, `fpi87` behaviour and calling conventions.
4. [NEC V20/V30 User's Manual (October 1986)](https://archive.org/details/bitsavers_necV20V30U_11351331) — original architecture and instruction reference.
5. [NEC V-Series Instruction Manual](https://www.ardent-tool.com/CPU/docs/NEC/V20-V30/v_series.pdf) — expanded instruction reference.
6. [NEC µPD70108 datasheet](https://www.dosdays.co.uk/media/nec/V20_V30/NEC_uPD70108.pdf) — V20 hardware characteristics.
7. [Hardware-generated V20 CPU tests](https://github.com/SingleStepTests/v20) — cycle-by-cycle test data and prefetch conditions.
8. [Open Watcom V2 source](https://github.com/open-watcom/open-watcom-v2) — compiler implementation.
