# 17. Model and view: in depth

[Back to the chapter](../17-model-and-view.md) | Reference material for advanced readers.

## History

**Model-View-Controller** arose in the Smalltalk work at Xerox PARC; Trygve Reenskaug described the idea in the late
1970s. Later variants redistribute the duties of the controller.

| Variant | Who updates the view |
|---|---|
| MVC | the view observes the model |
| MVP | a presenter pushes values into a passive view |
| document/view | a document notifies its views |

The PanelsPP examples are closest to MVP: the window receives the input, calls the model and writes the results into its
widgets.

```mermaid
sequenceDiagram
    participant View
    participant Presenter
    participant Model
    View->>Presenter: user input
    Presenter->>Model: change
    Presenter->>Model: read
    Presenter->>View: show
```

## When the model should notify

If only the window changes the model, it can simply refresh after each change. When several sources change it (a timer, a
second window), the model needs a signal, or the views will disagree.

## Formatting and units

Keep values in the model in a unit that loses nothing (tenths of a degree, pence), and format in the view. This also
keeps the model free of locale and screen width.

## The humble view

The thinner the view, the less that needs a screen to be tested. Move every decision that you would want to test into the
model or presenter, and leave the view so simple that reading it is enough.

*You may reuse this material if you credit the author, Maarten Roest. See the [licence](../../LICENSE.md).*
