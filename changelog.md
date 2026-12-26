# Merkdown for Notepad++ changelog

This history covers the Windows x64 plugin from its first available package through 0.1.45. Dates are local package build dates. The entries before 0.1.34 were reconstructed from archived packages because the Git history starts at 0.1.34.

## 0.1.45 — 2026-12-26

- Keep multiline table cells together across blank lines between `<br>`, `<br/>` and `<br />` tags. Restore empty final cells when a closing pipe is on a separate line. These repairs affect only the preview and its PDF output.
- Use slightly lighter diagram shapes than connector labels while retaining the table palette.

## 0.1.44 — 2026-12-18

- Hide the preview on unsupported files and limit manual preview to Markdown and Mermaid files.
- Detach the preview into a floating window and attach it again from the preview options menu.

## 0.1.43 — 2026-12-17

- Kept normal and thick arrows distinct with animation on or off. The black palette now uses moving black stripes on a contrasting base.
- Matched the animation switch preview to the striped connectors.
- Improved XY chart line contrast where lines cross bars and the canvas.
- Added seven animated demonstrations, a Notepad++ controls example and a flowchart showcase.

## 0.1.42 — 2026-12-17

- Restore smaller, rounded connector labels in preview and exports.
- Use regular-weight text and thin borders for shapes and connector pills. Keep Yes and No branches distinct in both themes.
- Animate solid connectors with diagonal stripes. Dotted lines retain their spacing and Mermaid's own edge animations take priority.

## 0.1.41 — 2026-12-17

- Wrapped long vertical flowchart labels at word boundaries to keep them clear of nearby shapes. The original Mermaid source stays unchanged.

## 0.1.40 — 2026-12-17

- Kept flowchart labels inline with their own connectors, including return arrows, parallel paths, self-loops and labeled branches. A gap in the stroke keeps the text readable.

## 0.1.39 — 2026-12-17

### Follow a route through a diagram

- Click a connected shape in a flowchart or state diagram to send a glowing circle along one arrow. The destination stays highlighted. Click again to continue.
- At a fork, the possible destinations glow. Click one to choose the next step. Two-headed arrows work in either direction.
- Click empty space or press Escape to clear the route. Updating the document also clears it.
- Dragging still pans the diagram. Route tracing works while zoomed and independently of the continuous arrow animation switch.
- Route highlights and the moving circle stay out of PDF and PNG exports.

## 0.1.38 — 2026-12-17

- Removed the duplicate automatic preview toggle from preview options. Use **Plugins → Merkdown → Automatically preview Markdown and Mermaid**.
- Gave the PDF, preview options and compact table buttons transparent backgrounds and faint icons on devices with a mouse. Hover or use keyboard focus to show them at full opacity. Touch controls remain visible.

## 0.1.37 — 2026-12-17

- Fixed the animated arrow preview appearing as a solid line when Windows requested reduced motion. The preview now shows moving dashes even when diagram animation is off.

## 0.1.36 — 2026-12-17

- Combined **Default** and **Mono** into one pill with two radio choices. The arrow keys switch fonts when the control has focus.
- Changed the animation switch icon to preview the same dash spacing, speed and direction as a moving connector. The arrowhead stays still while the dashes move toward it.

## 0.1.35 — 2026-12-17

- Made compact spacing apply to all tables in the preview. Every table button reflects the same setting, and PDF export retains compact spacing.
- Corrected column auto-fit measurements for compact tables.
- Replaced the single font toggle with separate **Default** and **Mono** radio choices.
- Replaced the visible animation label with an arrow that moves when enabled. Screen readers still announce “Animate diagrams”.
- Made the grab and drag cursors follow the viewer theme, with dark hands on light backgrounds and light hands on dark backgrounds.

## 0.1.34 — 2026-12-16

- Added optional animation for diagram connectors. Dashes move toward arrowheads, alternate direction for two-headed arrows and stay still on lines without arrows.
- Saved the animation preference locally. Animation starts off by default and leaves PDF and PNG exports static.
- Made preview options scrollable when the panel is short.

## 0.1.33 — 2026-12-16

- Made the light palette the default for print and restricted dark styling to the screen. This keeps PDF pages and diagrams light even when the print engine skips theme-change events.

## 0.1.32 — 2026-12-16

- Changed PDF output to white pages with dark text across viewer themes. Diagrams use the light variant of the selected palette, and the document keeps its selected font.
- Adjusted printed table headers and alternating row colors for readability. Restored the viewer theme after printing.

## 0.1.31 — 2026-12-16

- Renamed Mermaid Viewer to Merkdown. When upgrading from 0.1.30, move the old MermaidViewer folder outside the Notepad++ plugins directory before starting Notepad++.
- Replaced the Edit shortcut with **Export to PDF**. The source editor remains available alongside the preview.
- Added local A4 portrait PDF export through WebView2. Export waits for rendering and fonts, fits diagrams independently of pan and zoom, hides preview controls and reports the save result.

## 0.1.30 — 2026-12-16

### Initial Mermaid Viewer package

- Brought the Markdown and Mermaid preview to 64-bit Notepad++ in a dockable WebView2 panel. The bundled renderer runs without Node.js or a local web server.
- Added live previews for Markdown, .mmd and .mermaid files, including unsaved edits. The shared pane follows the active tab and supports automatic preview, manual reload and returning focus to the editor.
- Added automatic, light and dark themes, diagram colors, font choices and locally saved preferences.
- Included text search, diagram zoom, pan, full-screen viewing, source copying and PNG export.
- Added sortable tables, adjustable column widths, double-click or Enter to fit a column, and compact spacing per table.
- Opened relative links in Notepad++ and web links in the default browser. Restricted local images to the document folder tree and required a click to load external images.
