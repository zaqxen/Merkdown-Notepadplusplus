# Notepad++ preview controls

Open **Plugins → Merkdown → Preview active document**. Enable **Automatically preview Markdown and Mermaid** in the same menu to follow supported files.

```mermaid
flowchart TD
    Preview[Preview] --> PDF[Export to PDF]
    PDF --> Paper[Save as A4 portrait]
    Preview --> Options[More preview options]
    Options --> Theme[Auto, Dark or Light]
    Options --> Palette[Diagram colour]
    Options --> Font[Default or Mono]
    Options --> Motion{Animate arrows?}
    Motion -->|Yes| Stripes[Follow moving stripes]
    Motion -->|No| Static[Keep connectors still]
    Options --> Reload[Reload the active editor buffer]
```

Click the decision to choose a route. Try the striped switch and compare the normal, thick and dotted arrows below.

```mermaid
flowchart LR
    A[Draft] --> B[Review] ==> C[Publish]
    B -.->|Revise| A
```
