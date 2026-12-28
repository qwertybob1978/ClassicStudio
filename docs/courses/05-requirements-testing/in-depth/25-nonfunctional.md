# 25. Performance, compatibility and hardware testing: in depth

[Back to the chapter](../25-nonfunctional.md) | [Course index](../README.md)

Welcome. "It should be fast" is a wish; you can turn it into something you can measure. This page shows you how for
speed, ease of use, many machines and safety against bad input.

## A checklist of qualities

A list helps because the quality you never thought about is the one nobody tested.

ISO/IEC 25010:2023 lists nine product quality characteristics: functional suitability, performance efficiency,
compatibility, interaction capability, reliability, security, maintainability, flexibility and safety. Pick those that
carry risk for your product and write a measurable target for each.

## Performance

State the **workload**, the **machine**, the **measure** and the **limit**. Measure several times; report the typical
value and the worst. Averages hide the pauses that users notice, so response times are often given as percentiles.

Profile before optimising. Amdahl's law bounds the gain: if a part takes a fraction `p` of the time and you make it `s`
times faster, the whole becomes `1 / ((1 - p) + p / s)` times faster. With p = 0.3, even infinitely fast code gives
only 1.43.

This repository's Panels measurements on an emulated IBM XT (PCem, Hercules) are a good model of reporting, with the
machine, method and both values. From `docs/dos-multitasking.md`, key press to finished screen:

| Step | before the new rasteriser | after |
|---|---|---|
| Start menu opens | 21.1 s | 14.4 s |
| Menu selection moves | 8.9 s | 2.4 s |

Drawing became much faster; the totals improved less, because other work remained. That is Amdahl's law in practice.

For small machines also measure **memory**: program size from the linker map, free memory at run time, and stack high
water mark (fill the stack with a pattern, run, see how much was overwritten).

For users, Jakob Nielsen's rough limits, drawing on earlier work, are useful on modern systems: about 0.1 second feels
instant, about 1 second keeps the train of thought, about 10 seconds is the edge of attention.

## Usability

**Nielsen's ten heuristics** (1994) support an expert review: visibility of system status; match with the real world;
user control and freedom; consistency and standards; error prevention; recognition rather than recall; flexibility and
efficiency; minimalist design; help with recognising and repairing errors; help and documentation.

A **usability test** watches real users attempt tasks, ideally thinking aloud. Small rounds repeated after fixes are
worth more than one large one. The often-repeated "five users find most problems" comes from a model by Nielsen and
Landauer and depends on how likely each problem is to show; do not treat it as a law. The **System Usability Scale**
(John Brooke, 1986) is a ten-question score.

**Accessibility**: WCAG is written for web content, but contrast, keyboard operation and not relying on colour alone
apply to a 1-bit or four-colour screen just as well.

## Compatibility and portability

Choose configurations by risk and use. Start with the smallest, the largest, the most common, and one of each family
that differs in kind (each video system). Combine with pairwise selection (chapter 17). Record emulator or hardware in
every cell, with versions.

## Security

Even a small program reads files made by others. Test with damaged and hostile input (fuzzing), check every length
before copying, and on modern systems use sanitizers on the host build. **Threat modelling**, for example with the
STRIDE categories used at Microsoft, asks what an attacker could do with each input and each boundary of trust. DOS has
no protection between programs, so an overflow there can damage anything in memory, including the file system's
buffers.

## Reliability

Some faults only show after hours of use or at the worst moment, so you have to create those moments yourself.

Run long sessions; repeat open and close many times to expose leaks and fragmentation; pull the plug in the middle of a
save and see what remains. A safe save writes a new file, then renames it.

## Further reading

- Raj Jain, *The Art of Computer Systems Performance Analysis*.
- Jakob Nielsen, *Usability Engineering*.
- Steve Krug, *Rocket Surgery Made Easy*.
- Michael Howard and David LeBlanc, *Writing Secure Code*.

## Your next step

Time one action in your program on your smallest target and write down the number with the machine. From now on you can
say whether a change made it better or worse.

[Previous in depth](24-system-testing.md) | [Back to the chapter](../25-nonfunctional.md) | [Course index](../README.md) | [Next in depth](26-acceptance.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
