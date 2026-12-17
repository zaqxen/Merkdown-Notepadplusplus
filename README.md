# Merkdown for Notepad++ x64

Standalone Windows port of Merkdown Preview 0.1.30. The native plugin hosts the bundled renderer in a dockable WebView2 pane. No Node.js installation or web server is required to use it.

[View the changelog](https://github.com/zaqxen/Merkdown-Notepadplusplus/blob/main/changelog.md)

## Install

Close Notepad++, extract the release ZIP into its plugins directory and confirm the path is plugins\Merkdown\Merkdown.dll with the web folder beside the DLL. Install the Microsoft Edge WebView2 Evergreen Runtime if missing. Start 64-bit Notepad++ and choose **Plugins → Merkdown → Preview active document**. Drag the dock divider to adjust the width or undock the pane.

If upgrading from MermaidViewer.dll, move the previous MermaidViewer folder outside the plugins directory before starting Notepad++.

## Export to PDF

Select **Export to PDF** in the preview toolbar and choose a filename. Merkdown uses WebView2 to save the rendered document locally as A4 portrait (210 × 297 mm), with white pages and dark text in every theme. The selected Default or Mono font is retained, and diagrams use the light version of the selected color palette. The PDF omits preview controls and fits diagrams independently of pan and zoom. Load any desired external images before exporting.

## Features at a glance

```mermaid
flowchart TD
  A[Active editor] --> B[Live preview]
  B --> C[Export to PDF]
  B --> D[Appearance]
  D --> E[Auto, light or dark]
  D --> F[Diagram palette and monochrome]
```

- Open Markdown or raw .mmd and .mermaid files. Enable **Plugins → Merkdown → Automatically preview Markdown and Mermaid** to show the dock when activating supported files. This toggles the plugin preference without changing Windows file associations. The source editor stays available beside the preview.
- Unsaved changes appear after a short delay. Reload reads the active editor buffer. Use Notepad++ file monitoring for changes on disk.
- Click a connected shape to follow a glowing circle along one arrow. At a fork, click a highlighted destination. Click empty space or press Escape to clear the highlights.
- Turn on the animated arrow switch in **Preview options** to move dashes toward the arrowheads. Two-headed connectors alternate direction. This preference is saved locally, defaults to off and leaves PDF and PNG exports static.
- Find text, zoom and pan diagrams, copy diagram source or save a PNG. See [diagram examples](samples/diagrams/README.md).
- Sort tables using headings. Drag a column divider or double-click it to fit. Use Enter on a focused divider. Use the ↕ button on any table to toggle compact spacing for all tables, including in PDF exports. Whitespace gaps are repaired for display only.
- Relative links open in Notepad++. Web links use the default browser. Local images must be inside the saved document's folder tree on a local drive. External images require a click.
- Appearance and automatic preview preferences are stored under the Notepad++ plugin configuration directory. The preview follows the active tab and uses one shared panel.

## Build and test

Use Windows x64, Visual Studio 2022 Build Tools with Desktop development with C++, Windows SDK, CMake and Node.js 22. Run from the project root in PowerShell.

```powershell
npm.cmd ci
./scripts/package.ps1
npx.cmd playwright install chromium
npx.cmd playwright test
```

The ZIP is written to releases. Native headers in vendor are from the Notepad++ and Scintilla projects. The static loader is from Microsoft.Web.WebView2 1.0.2903.40. See vendor/LICENSE.txt, upstream header notices, LICENSE and the generated third-party notices.

