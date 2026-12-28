# In depth: from small engines to Unity and Unreal

[Back to chapter 30](../30-unity-unreal.md) | [Course index](../README.md)

Welcome. You have learnt to build a game from small, visible parts, and that knowledge travels well. This page shows
where the same ideas appear in large engines. Those engines change with every version, so names and behaviour here are
general and prices and licence terms are left out on purpose; check the vendor's current documents. It is all optional.

## Three ways to build an object

You will meet these words in every large engine, and you already know the first way well.

| Approach | An enemy is | Strength | Weakness |
|---|---|---|---|
| Plain data and functions (this course) | a struct in a fixed array | simple, fast, predictable | every new kind touches code |
| Inheritance | a class derived from Actor | shared behaviour is natural | deep trees; a flying swimmer fits nowhere |
| Composition | an object holding components | mix abilities freely | parts must talk to each other |
| Entity component system | an id; data in arrays; systems over them | many similar objects, fast | indirect to read |

Unity's `GameObject` with components is composition; Unreal's `Actor` combines inheritance with components. Both offer
data-oriented systems for very large numbers of objects.

```mermaid
classDiagram
    class GameObject {
        name
    }
    class Component {
        update()
    }
    class Transform
    class SpriteRenderer
    class Collider
    class Patrol
    GameObject "1" --> "*" Component : has
    Component <|-- Transform
    Component <|-- SpriteRenderer
    Component <|-- Collider
    Component <|-- Patrol
```

With composition an object is like a container: what it can do comes from the components that you put into it.

## The same ideas under other names

Use this as a small dictionary when you read an engine's manual.

| This course | Unity | Unreal |
|---|---|---|
| level file | scene | level (map) |
| `.cmdata` table | ScriptableObject or data file | Data Table, Data Asset |
| sprite sheet editor | sprite editor | Paper 2D tools |
| level editor | scene view, Tilemap | level editor |
| `tick` | `Update`, `FixedUpdate` | `Tick` |
| test scripts | Test Framework | automation tests |
| view and backend split | render pipeline (built in) | renderer (built in) |

A **scene graph** places children relative to parents: move the ship and its gun moves with it. In the small engines here
you add the offsets yourself, which is why you understand what the engine does for you.

## What changes

Some habits need to change, and it is kinder to know this before you start.

- **Time:** engines usually give a variable frame time for drawing and a fixed step for physics. Multiply movement by the
  elapsed time in the former. Exact replay, easy in a small integer engine, becomes hard with floating point physics.
- **Memory:** managed languages collect garbage; creating objects every frame can cause hitches. Object pools, your fixed
  arrays under another name, cure it.
- **Assets:** an import pipeline converts and compresses; settings per platform replace your per-machine art.
- **Version control:** large binary files need arrangements such as Git LFS; text scene formats help merging.
- **Scope:** an asset store makes adding cheap and integrating and testing no cheaper.

## Business terms

Terms can change under a project's feet. In 2023 Unity announced a fee per installation, met strong objection, and
withdrew it in September 2024. The lesson is general: read the terms of any engine before you invest a year, and keep your
design and content in forms that you can move. A game whose rules are documented and whose numbers live in tables can be
rebuilt elsewhere.

## When to write your own

There is no wrong wish here; be honest about what you want to get out of it.

| Reason | Verdict |
|---|---|
| the target is a 1980s machine | yes: the large engines do not reach it |
| to learn how games work | yes, for a small game |
| to finish a commercial 3D game | rarely |
| one unusual mechanic the engine resists | sometimes |

A middle road is a framework or a small engine such as Godot, MonoGame or SDL-based code, each with a different balance of
help and freedom.

## Your next step

Take one small thing from your own game and describe how you would build it with components. Then keep making games,
large or small. You have come a long way through this course, and your next project can start today.

## Further reading

- Jason Gregory, *Game Engine Architecture*.
- Robert Nystrom, *Game Programming Patterns*, chapter "Component".
- The manuals of [Unity](https://docs.unity3d.com), [Unreal Engine](https://dev.epicgames.com/documentation) and
  [Godot](https://docs.godotengine.org).

---

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
