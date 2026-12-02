# LotGUI

[![License: MIT](https://img.shields.io/badge/License-MIT-yellow.svg)](LICENSE)

LotGUI is a retained-mode, cross-platform C++ GUI framework. Native platform
backends own windows and events while widgets emit backend-neutral
`PaintCommand` values. Vulkan is the first renderer.

## Build

```sh
cmake -S . -B build
cmake --build build --config Debug
```

The reusable targets are `LotUI::Core`, `LotUI::Text`, `LotUI::TextFreeType`,
`LotUI::Widgets`, `LotUI::Declarative`, `LotUI::Platform`, `LotUI::Renderer`,
and `LotUI::Vulkan`.
Applications can initially consume LotGUI with `add_subdirectory()` and link
only the targets they use. `platform_probe` demonstrates the full native-window
to widget-tree to Vulkan path.

Use the [LotGUI Designer for VS Code](tools/vscode-lotml-designer/README.md)
to edit `.lotml` layouts and preview them with the native Vulkan renderer.

The desktop ImGui layer in the sibling 3dEngine project is the reference
application for higher-level widget coverage. The audited replacement checklist
is maintained in
[`docs/3dengine-imgui-parity.md`](docs/3dengine-imgui-parity.md); LotGUI remains
buildable and usable without the engine.

FreeType 2.14.3 and HarfBuzz 14.2.1 are pinned for reproducible source builds.
CMake first checks installed packages, then the relative sibling directories
`../FreeType` and `../HarfBuzz`, and finally downloads the pinned sources when
`LOTUI_FETCH_TEXT_DEPENDENCIES` is enabled. Every location is a cache variable;
no developer-machine absolute path is required.

## Widget API

Include `lotui/lotui.h`, compose widgets with RAII ownership, then keep the
`WidgetTree` as application state:

```cpp
auto row = std::make_unique<lotui::Row>();
row->addChild(
    std::make_unique<lotui::Button>(
        lotui::Size{120.0F, 40.0F},
        [] { /* application action */ }),
    lotui::ChildLayout{1.0F});

lotui::WidgetTree tree(std::move(row));
tree.layout({0.0F, 0.0F, 800.0F, 600.0F});

std::vector<lotui::PaintCommand> commands;
tree.paint(commands);
```

The application forwards normalized pointer events to `WidgetTree` and applies
the returned `captureStarted` and `captureEnded` flags to its platform window.
Widgets do not depend on Vulkan or operating-system native types.

## Declarative layout

`LotUI::Declarative` adds the optional LotML format for WPF-style layout while
keeping normal C++ construction fully supported. Both forms create the same
`WidgetTree`, so they share layout, input, focus, painting, and renderer code.

```xml
<Column spacing="12" padding="20">
  <Label text="프로젝트 설정" fontSize="22" />
  <Button id="save" text="저장" onClick="save" />
</Column>
```

The initial schema supports `Row`, `Column`, `Label`, `Box`, `Button`,
`Checkbox`, `NumericInput`, `TextField`, and `Ribbon` with tabs and groups,
plus IDs, child sizing, colors, text properties, and named events. Its public
widget/property metadata is intended to power future Visual Studio and VS Code
preview extensions. See
[`docs/declarative-ui.md`](docs/declarative-ui.md) and
[`examples/settings.lotml`](examples/settings.lotml).

The ribbon foundation provides retained `RibbonTab` selection and reusable
`RibbonGroup` containers. Groups accept ordinary LotGUI widgets, so buttons,
checkboxes, text fields, and future controls share the same input and focus
behavior inside and outside a ribbon. See [`docs/ribbon.md`](docs/ribbon.md)
and [`examples/ribbon.lotml`](examples/ribbon.lotml).

`TreeView` and `RadioGroup` cover scene hierarchy navigation and exclusive
operation choices. Their sample wiring is in `platform_probe`; see
[`docs/tree-and-radio.md`](docs/tree-and-radio.md). The tree also requests
inline rename on F2; the sample connects it to the existing IME-aware editor
and exposes the same action in the ribbon. Mixed group checkboxes represent
partially visible scene branches without coupling the widget to CAD objects.

`Slider` is a compact retained value control with pointer dragging, keyboard
steps, Home/End, range clamping, and user-change callbacks. It is also drawn
by the `VulkanAppLotGUI` engine smoke sample.

`DisclosurePanel` provides a compact, keyboard-accessible collapsible group
for CAD properties and hierarchy sections. It excludes collapsed content from
painting, hit testing, and focus traversal. The parent layout should be
updated when its expanded state changes; `platform_probe` demonstrates this.

`ribbon_demo` is a separate, engine-free executable with a compact ribbon,
dialog, and a dynamically loaded example plugin containing a button, checkbox,
slider, and optional UTF-8 text field. The plugin uses versioned C descriptors;
the host creates ordinary LotGUI widgets from them. This example ABI is not yet
the public LotGUI plugin SDK.
The [plugin ribbon capture](docs/images/ribbon-demo-plugin.png) shows the
host-owned text field beside the existing controls.
See [`examples/ribbon_demo/README.md`](examples/ribbon_demo/README.md) for
build and separate example-package instructions.
The [dockable toolbar](docs/dock-workspace.md) can move to all four sides of
the ribbon demo workspace while keeping its command widgets active.

`cad_inspector_demo` combines the tree, text field, checkbox, numeric inputs,
and color editor into a CAD object inspector. It follows the 3dEngine scene
tree and properties workflow while keeping engine APIs in an adapter outside
LotGUI. See [the example and capture](examples/cad_inspector_demo/README.md).

`CodeEditor` adds a multiline source editor with line numbers, syntax colors,
UTF-8 and IME input, indentation, find-next, selection, clipboard, and
Undo/Redo. The standalone [code editor example](examples/code_editor_demo/README.md)
uses a 3dEngine C API snippet as editable text without linking the engine.

`ListControl` provides a virtualized, spreadsheet-style table foundation with
cell selection and keyboard navigation. Cells can expose check boxes, combo
selectors, lookup buttons, or right-edge action buttons through one generic
event contract. Overflow uses draggable horizontal and vertical scroll bars,
with native mouse-wheel and precise touchpad deltas routed through the common
widget event layer. Header dividers resize columns and sortable header clicks
publish backend-neutral ascending/descending descriptors. Headers can be
dragged into a new order, while leading frozen columns remain fixed during
horizontal scrolling. Pointer drag and Shift navigation create rectangular
selections, row-selection mode expands them across columns, and typed UTF-8
TSV copy/paste hooks can be connected to native platform clipboards. The popup
and inline-editor completion path is documented in
[`docs/list-control.md`](docs/list-control.md).
When text dependencies are available, the compact standalone example builds as
`list_control_demo` (`list_control_demo.exe` on Windows).

`PopupHost` supplies renderer-neutral anchored overlays, outside-click and
Escape dismissal, focus isolation, and automatic above/below edge placement.
The reusable `ComboBox` and ListControl combo cells share this implementation.
See [`docs/popups-and-combo-box.md`](docs/popups-and-combo-box.md).
`MenuBar` uses the same host for compact top-level and nested menus. Its
retained `Menu`/`MenuEntry` model carries stable command IDs, checked and
disabled states, separators, and shortcut labels; activation calls back with
the ID without changing application-owned state. The menu popup supports
pointer and keyboard navigation and scrolls when the viewport is short.
`platform_probe` includes a standalone menu example. Shortcut labels are
display-only for now; global shortcut dispatch belongs to the application.
`LookupBox` adds a search field, primary and secondary result text, UTF-8
filtering, keyboard selection, and a reusable popup entry point for table
cells. See [`docs/lookup-box.md`](docs/lookup-box.md).
`InlineTextEditor` overlays an exact cell rectangle with the existing
IME-aware `TextField`. It provides Enter commit, Escape cancel, focus-loss
commit, and application validation callbacks for ListControl, PropertyGrid,
and other retained views. See
[`docs/inline-text-editing.md`](docs/inline-text-editing.md).

Native keyboard values are normalized into `KeyCode` and `KeyModifiers`.
`WidgetTree` provides Tab/Shift+Tab traversal, pointer-to-focus behavior, and
focused key dispatch. Buttons display a focus ring and activate with Enter or
Space. See [`docs/input-and-focus.md`](docs/input-and-focus.md).

`Label` and content-bearing `Button` use the backend-neutral `TextEngine` and
`TextLayout` contracts. `LotUI::TextFreeType` provides real UTF-8 shaping,
per-code-point font fallback, FreeType rasterization, and an R8 glyph atlas.
The example copies its configured font beside the executable and resolves it
with `lotui::executableDirectory()`, so launching from another working
directory remains safe. Text and IME boundaries are documented in
[`docs/text-rendering.md`](docs/text-rendering.md).

```cpp
auto text = std::make_shared<lotui::FreetypeTextEngine>(
    renderer,
    std::vector<lotui::FontSource>{
        {"Noto Sans KR", resourceRoot / "fonts/NotoSansKR-Regular.ttf"}});
auto label = std::make_unique<lotui::Label>(text, "LotGUI 한글");
```

Render backends expose the RAII `TextureStore` API. The Vulkan backend supports
R8 glyph masks, RGBA images, normalized UV coordinates, and partial texture
updates without exposing Vulkan handles to widgets.

Modal UI uses the retained `DialogHost` and `Dialog` widgets. The host paints
the scrim, blocks background input, traps Tab focus inside the modal, and
restores the previous focus when it closes. See
[`docs/dialogs.md`](docs/dialogs.md) for the minimal API.
The same host manages multiple modeless dialogs through stable IDs, explicit
bounds, click-to-front Z-order, and safe close callbacks.

`TextField` supports pointer and Shift-key selection, Ctrl/Cmd+A, replacement
of selected text, clipboard copy/cut/paste callbacks, and horizontal caret
scrolling. `PlatformWindow` supplies native UTF-8 clipboard access on Windows,
macOS, and X11; `platform_probe` wires it to the field. X11 currently accepts
up to 64 KiB of UTF-8 clipboard text and does not support incremental INCR
transfers. It supports bounded edit history with Ctrl/Cmd+Z and
Ctrl/Cmd+Shift+Z (or Ctrl+Y). The field remains single-line, and the glyph
cache uses one atlas page. Native backends keep IME composition
separate from committed UTF-8 and position the candidate UI from the caret.

## License

LotGUI is available under the [MIT License](LICENSE). Applications may use it
in free, commercial, open-source, or closed-source software. Distributors must
also include the applicable notices described in
[`THIRD_PARTY_NOTICES.md`](THIRD_PARTY_NOTICES.md), especially when packaging
FreeType, HarfBuzz, Noto Sans KR, the Vulkan Loader, or MoltenVK.
The `platform_probe` build copies these documents into the executable's
`legal` directory as an example of a binary distribution layout.

## SDK / sample distribution

The separate `lotcad/LotGUI_Sample` repository consumes a prebuilt DesktopSDK,
not framework `.cpp` files. Builds stage platform libraries and CMake imports
while the sample's existing `sdk/include` is shared across platforms. The
existing embedded `SDK` install remains available.
See [`docs/sdk-distribution.md`](docs/sdk-distribution.md) for per-platform export
and the source/public-header boundary. Public C++ types retain their existing
`Widget` inheritance and `onPaint` extension points.

The optional Windows x64 LanguageBindings component provides a shared C ABI
for C# and Python. See the [build guide](docs/language-bindings.md) and
[native window examples](examples/language_bindings/README.md).
