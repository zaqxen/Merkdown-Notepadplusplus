# Merkdown for Notepad++ x64

**[Download Merkdown for Notepad++ · Windows x64 ZIP](https://github.com/zaqxen/Merkdown-Notepadplusplus/releases/latest/download/Merkdown-x64.zip)**

Preview Markdown and Mermaid diagrams in a dockable pane beside your source. The ZIP contains the compiled plugin and **INSTALL.txt**. No compiler, Node.js or web server is needed.

Merkdown is also available for **VS Code**. [Install Merkdown Preview from the Visual Studio Marketplace](https://marketplace.visualstudio.com/items?itemName=zaqxen.mermaid-block-preview).

[View the changelog](https://github.com/zaqxen/Merkdown-Notepadplusplus/blob/main/changelog.md)

## Install

1. In **64-bit Notepad++**, select **Plugins → Open Plugins Folder**. Leave that folder open and close Notepad++.
2. Right-click the downloaded ZIP and select **Extract All**. Copy the entire **Merkdown** folder into the plugins folder. Approve the Windows administrator prompt if it appears.
3. Check that `plugins\Merkdown\Merkdown.dll` and `plugins\Merkdown\web` are side by side. Avoid an extra `Merkdown` folder level.
4. Start Notepad++, open a Markdown or Mermaid file and choose **Plugins → Merkdown → Preview active document**.

If the preview cannot start because WebView2 is missing, install the [Microsoft Edge WebView2 Evergreen Runtime](https://developer.microsoft.com/en-us/microsoft-edge/webview2/#download-section) and restart Notepad++.

If upgrading from MermaidViewer.dll, move the previous MermaidViewer folder outside the plugins directory before starting Notepad++.

## Show, detach and reattach the preview

Merkdown opens only for Markdown (`.md`, `.markdown`, `.mdown`, `.mkd`, `.mkdn`) and Mermaid (`.mmd`, `.mermaid`) files. Switching to any other file hides the preview, including a floating preview.

Choose **⋯ → Detach preview** to move the pane into a floating window. Choose **⋯ → Attach preview** to dock it back in Notepad++.

Enable **Plugins → Merkdown → Automatically preview Markdown and Mermaid** to reopen the pane when you return to a supported file. With that option off, use **Preview active document** to reopen it.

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
- Turn on the animated arrow switch in **Preview options** to move diagonal stripes toward the arrowheads. Dotted connectors stay dotted and Mermaid's own animation takes priority. Two-headed connectors alternate direction. This preference is saved locally, defaults to off and leaves PDF and PNG exports static.
- Find text, zoom and pan diagrams, copy diagram source or save a PNG. See [diagram examples](samples/diagrams/README.md).
- Sort tables using headings. Drag a column divider or double-click it to fit. Use Enter on a focused divider. Use the ↕ button on any table to toggle compact spacing for all tables, including in PDF exports. The preview keeps multiline cells together across blank lines between `<br>` tags and restores empty final cells when the closing pipe sits on its own line. The Markdown source stays unchanged.
- Relative links open in Notepad++. Web links use the default browser. Local images must be inside the saved document's folder tree on a local drive. External images require a click.
- Appearance and automatic preview preferences are stored under the Notepad++ plugin configuration directory. The preview follows the active tab and uses one shared panel.

## Preview demonstrations

Try the [preview controls](samples/preview-options.md) and [flowchart examples](samples/flowchart-showcase.md).

<details>
<summary>Follow a route</summary>

Click a shape to follow one arrow. At a fork, click a highlighted destination. Press Escape to clear the glow.

![Follow a route](assets/details/follow-route.gif)

</details>

<details>
<summary>Animate arrows</summary>

Open **⋯** and toggle the striped arrow. Normal and thick connectors keep different widths. The black palette uses black stripes on a contrasting base.

![Animate arrows](assets/details/animated-arrows.gif)

</details>

<details>
<summary>Fit a column</summary>

Drag a divider to resize a column. Double-click the divider or focus it and press Enter to fit its contents.

![Fit a column](assets/details/fit-columns.gif)

</details>

<details>
<summary>Sort rows</summary>

Click a column heading to sort. Click again to reverse the order.

![Sort rows](assets/details/sort-rows.gif)

</details>

<details>
<summary>Compact all tables</summary>

Use the ↕ button on any table. The setting applies across the preview and carries over to PDF.

![Compact all tables](assets/details/compact-table.gif)

</details>

<details>
<summary>Change diagram colours</summary>

Choose a colour swatch in **⋯** to update diagrams and tables.

![Change diagram colours](assets/details/diagram-colors.gif)

</details>

<details>
<summary>Switch themes</summary>

Choose Auto, Dark or Light in **⋯**. PDF pages stay light.

![Switch themes](assets/details/switch-theme.gif)

</details>

## Build and test

Use Windows x64, Visual Studio 2022 Build Tools with Desktop development with C++, Windows SDK, CMake and Node.js 22. Run from the project root in PowerShell.

```powershell
npm.cmd ci
./scripts/package.ps1
npx.cmd playwright install chromium
npx.cmd playwright test
```

The build writes a versioned ZIP to `releases/`. Attach it to each GitHub release as `Merkdown-x64.zip` so the download link above always points to the latest release.

Native headers in vendor are from the Notepad++ and Scintilla projects. The static loader is from Microsoft.Web.WebView2 1.0.2903.40. See vendor/LICENSE.txt, upstream header notices, LICENSE and the generated third-party notices.

