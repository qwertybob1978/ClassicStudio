# In depth: AI, programming and the case for understanding it yourself

The advanced companion to [AI and programming](ai-and-programming.md), shared by all six courses.

The evidence is young. Tools change within months, studies are mostly small, and several of those cited below are
preprints or about early tools. Read every figure with its sample and its date.

## 1. What is being argued

Two claims are often mixed up:

- **A claim about output:** with an assistant, people produce working software faster.
- **A claim about the person:** with an assistant, people learn less, or lose what they knew.

Either can be true without the other. A tool may raise output and lower learning, raise both, or, as one study below
found for experienced developers, lower speed while feeling faster.

## 2. The warning: effort and the brain

Erik Scherder, a Dutch neuropsychologist, has argued this publicly and repeatedly. The quotations are verbatim from the
published Dutch; the translations are ours.

| Quotation | Translation | Source |
|---|---|---|
| "Ik noem AI *afnemende* intelligentie, met een reden" | "I call AI *declining* intelligence, for a reason" (a pun on the initials) | [1] |
| "Maar hoe meer je op AI leunt, hoe meer de kwaliteit van die verbindingen achteruitgaat." | "But the more you lean on AI, the more the quality of those connections declines." | [1] |
| „Doordat AI het werk doet, gaan de hersenen structureel onderpresteren – dat wordt ”underuse” genoemd.” | "Because AI does the work, the brain structurally underperforms: that is called underuse." | [3] |
| "Ga na of je eerst moeite hebt gedaan om zelf iets op te lossen." | "Check whether you first made the effort to solve something yourself." | [2] |

He does not reject the technology. In the same interview [3] he allows that letting AI carry out jobs is fine if it
leaves you challenged ("Dat is prima als je daardoor wordt uitgedaagd"), says he has no concern about the cognitive
effort of people who program AI, and adds that in practice most people choose convenience.

**How to weigh it.** These are an expert's warnings in interviews, drawing on the general principle that unused
capacities weaken. They are not the result of a long-term trial of programmers using assistants, and he words some of
them cautiously himself: of the link between technology and average IQ he says "Dit verband is niet keihard" ("this
link is not rock solid").

## 3. Studies

| Study | Who and what | Finding | Limits |
|---|---|---|---|
| Kosmyna and others, 2025 [4] | 54 students writing essays with a language model, a search engine or neither; brain activity recorded (EEG); 18 in a last crossover session | weakest connectivity and poorest recall of their own text in the model group | small, one kind of task, not peer reviewed when published; does not show lasting harm |
| Shen and Tamkin, 2026 [5] | 52 mostly junior developers learning an unfamiliar Python library, with or without AI | AI group scored about 50 % on a later test against about 65 %; no significant time saving; some ways of using AI kept learning intact | one library, short term; the authors' affiliation is with a maker of AI tools |
| Becker and others (METR), 2025 [6] | 16 experienced open-source developers, 246 real tasks, randomly with or without AI | 19 % **slower** with AI, although they expected to be 24 % faster and afterwards believed they had been 20 % faster | small, expert users of their own large code bases, early-2025 tools; the authors now mark the result out of date [7] |
| Peng and others, 2023 [8] | developers writing a small web server, with or without GitHub Copilot | the Copilot group finished about 55 % faster; less experienced developers gained more | one short, well-defined task; says nothing about learning or maintenance |

Three things follow with some confidence:

1. **Speed and learning are different measures.** A study that measures one says little about the other.
2. **How you use the tool matters.** In [5], asking for explanations and concepts went with keeping the skill; handing
   over the whole task did not.
3. **Feeling productive is not evidence.** The gap between belief and measurement in [6] should make anyone careful.

```mermaid
flowchart TD
    Q[A problem] --> T[Try it yourself]
    T --> S[Stuck]
    S --> H[Ask for a hint or an explanation]
    H --> E[Explain it back and test it]
    E --> K[You keep the skill]
    S --> W[Ask for the whole answer]
    W --> C[Copy it]
    C --> L[It runs, you learn little]
```

In words: asking for understanding after trying tends to keep the skill; asking for the finished answer tends not to.
This simplifies the patterns reported in [5].

## 4. The case for using AI

Balance requires stating it at full strength.

- **Access.** A beginner without a teacher, or who reads English with difficulty, can ask in their own words.
- **Motivation.** A game on the screen in an evening can be the reason somebody starts to learn.
- **Tedium.** Repetitive code, format conversions and first drafts of documentation are poor uses of attention.
- **Breadth.** An assistant can point at an unfamiliar API, processor or tool and give you somewhere to start.
- **Review.** A second reader finds some mistakes that the author cannot see.
- **History.** Higher abstraction has been feared before: compilers, libraries, garbage collection and search engines
  each moved effort elsewhere rather than ending thought. The open question is whether a tool that can produce the
  reasoning itself is the same kind of step. Nobody knows yet.
- **Freedom to make.** Somebody who wants a game, not a craft, is entitled to want that.

## 5. The case against depending on it

- **Verification needs the skill you did not build.** Plausible wrong code is worst for those least able to see it.
- **Debugging and maintenance** are where the cost arrives, after the demonstration is over.
- **Retro machines punish guessing.** A register, a timing or a memory limit that is nearly right is wrong. Assistants
  have less material about rare machines than about popular languages, and can state details with unwarranted
  confidence. Check them in the manual and on an emulator. (This is experience, not a finding of the studies above.)
- **Ownership and licences.** You should be able to say where code came from and that you may use it.
- **Privacy.** What you send to an online service leaves your machine.
- **Dependence.** Prices, terms and tools change; understanding stays.

## 6. The money videos

A recognisable kind of video announces that an AI made a game that "nobody thought possible" on an old computer. Its
maker may not program at all, and may earn from views. That is not dishonest in itself. A viewer should still ask what
was shown and what was not: how many attempts failed, how much was repaired by hand or by someone else, whether the
program survives ten minutes of play, whose code and art it resembles, and whether the machine was really doing it for
the first time. Old computers were pushed very far by people who understood them, and that history is the best test of
a "first".

## 7. The position of these courses

> **Program yourself to get smarter. Use AI to make AI tools smarter.**

- **Your learning is yours.** The exercises are meant to be struggled with. The struggle is the product.
- **Improve the tools.** Use assistants to build tests, checkers, build scripts and references, and feed back what you
  know: exact facts, failing cases, measured figures, coding rules. A tool given a test suite and correct reference
  material has something to be checked against; a tool given only a wish does not.
- **Keep a way to say no.** For every generated change there should be someone who understands it well enough to
  reject it, and a test that can fail.

A practical agreement for yourself or a class:

| Situation | Sensible use |
|---|---|
| learning something new | try first; ask for hints and explanations; type the code yourself |
| routine work you have mastered | delegate, then read the whole result |
| unfamiliar hardware | ask where to look, then verify in documentation and on the machine |
| work others depend on | tests and review by someone who understands it |
| assessment | follow the rules of the course or employer, and say what you used |

## 8. Questions to argue about

1. Which skills are you content to lose, as most people lost long division by hand? Which are you not?
2. If an assistant writes a program that you cannot explain, is it your program?
3. What measurement would persuade you that your own use is helping or harming you?

## A note on how this page was made

It was drafted with an AI assistant, and because we practice what we preach redacted manually.
The materials used to create this were documents gathered in a personal knowledgebase crafted by hand, but summarized for the purpose of this course.

## References

Consulted December 2026.

1. EenVandaag (27 December 2025). *Worden we dommer door AI? 'Hersenprofessor' Erik Scherder waarschuwt van wel:
   'Afnemende intelligentie'.*
   <https://eenvandaag.avrotros.nl/artikelen/worden-we-dommer-door-ai-hersenprofessor-erik-scherder-waarschuwt-van-wel-afnemende-intelligentie-162327>
2. WNL, M. van Renselaar (7 January 2025). *Hoogleraar Erik Scherder oppert een goed voornemen: 'Ga zelf weer
   nadenken'.*
   <https://wnl.tv/2025/01/07/hoogleraar-erik-scherder-oppert-een-goed-voornemen-ga-zelf-weer-nadenken>
3. Reformatorisch Dagblad, B. van den Dikkenberg (30 September 2025, updated 3 October 2025). *Erik Scherder luidt de
   noodklok: AI maakt ons luier en dommer, veroorzaakt brainrot en dementie.*
   <https://www.rd.nl/artikel/1122506-erik-scherder-steeds-langer-achter-scherm-zorgt-voor-digitale-dementie-en-brainrot>
4. Kosmyna, N. and others (2025). *Your brain on ChatGPT.* MIT Media Lab; preprint arXiv:2506.08872.
   <https://www.media.mit.edu/publications/your-brain-on-chatgpt/> (summarised here from the publication page and
   press coverage).
5. Shen, J. H. and Tamkin, A. (2026). *How AI impacts skill formation.* arXiv:2601.20245. A third version of
   November 2026 corrects numerical values: check the figures above against the latest.
   <https://arxiv.org/abs/2601.20245>
6. Becker, J., Rush, N., Barnes, B. and Rein, D. (10 July 2025). *Measuring the impact of early-2025 AI on experienced
   open-source developer productivity.* METR.
   <https://metr.org/blog/2025-07-10-early-2025-ai-experienced-os-dev-study/>
7. METR (February 2026), update on the above: <https://metr.org/blog/2026-02-24-uplift-update/> (not read for this
   page).
8. Peng, S. and others (2023). *The impact of AI on developer productivity: evidence from GitHub Copilot.*
   arXiv:2302.06590 (figure as commonly reported).

[The simple chapter](ai-and-programming.md) | [All courses](README.md)

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](LICENSE.md).*
