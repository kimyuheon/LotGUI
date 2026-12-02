# C# / Python · LotGUI C ABI 1

두 예제는 같은 `lotui_c.dll`을 사용합니다. 각 언어에서 위젯을 배치하고
한글 **대화상자 열기** 버튼을 처리합니다. **확인**, **취소** 또는 Esc로
대화상자를 닫으면 예제의 결과 라벨이 바뀝니다.

Both examples load the same native DLL, build a window in their own language,
open a modal from a button event, and update the label when the modal closes.

## Run on Windows x64

- Windows 10/11 x64, a Vulkan-capable graphics driver and the x64 Visual C++
  Redistributable for the native DLL.
- .NET 10 SDK x64 for C#, or Python 3 x64 with the standard-library `ctypes`
  module for Python.
- Extract the Windows x64 LanguageBindings ZIP. The directory containing
  `bin/lotui_c.dll` and `resources/fonts/NotoSansKR-Regular.ttf` is the
  package root. From the package root, run one of these commands.

```powershell
dotnet run --project examples/language_bindings/csharp -- .
py examples/language_bindings/python/demo.py .
```

From the sample checkout, pass the extracted package directory in place of
`.`. Both examples resolve the DLL and font relative to that directory.

## Design and run a LotML button

1. Install LotGUI Designer 0.3.0 or later and extract the Windows x64
   LanguageBindings package from preview.3 or later.
2. Open the language's `screen.lotml` in VS Code with **LotGUI: Open Designer**,
   select **C#** or **Python** in the designer toolbar, and double-click the
   button. Edit the opened handler in `screen.lotml.events.cs` or
   `screen_events.py`.
3. Save both files and run the example in designer mode from the package root.
   Click **대화상자 열기** to run the saved event code in the native app.

```powershell
dotnet run --project examples/language_bindings/csharp -- . designer
py examples/language_bindings/python/demo.py . designer
```

## API contract

The public header is `include/lotui_c.h` in the package. Check
`lotui_abi_version()` before creating a window. The ABI uses the C calling
convention, fixed-size event fields and one live window per process. Create,
show, step, poll and destroy the window on the same thread.

- `lotui_window_step()` pumps native input and renders. Drain
  `lotui_window_poll_event()` until it returns `LOTUI_NO_EVENT` after each step.
- A button click carries its caller-assigned widget ID. A dialog-close event
  carries the dialog ID and an accepted, cancelled or dismissed result.
- Install a row or column under the root or another layout by ID. ID zero
  refers to the root column. The window owns its layout and widgets.
- Pass NUL-terminated UTF-8 text and an absolute UTF-8 font path. Read
  `lotui_last_error()` on the same thread immediately after a failed call.
- A system close request or `lotui_window_close()` queues
  `LOTUI_EVENT_WINDOW_CLOSED`. Call `lotui_window_destroy()` once after
  the event, or in error cleanup. It also releases the Vulkan resources.

- To load a LotML layout, register named events with
  `lotui_lotml_bind_event()`, then pass an absolute UTF-8 path to
  `lotui_lotml_load()` before showing the window. Dispatch
  `LOTUI_EVENT_LOTML` using the identifier returned in the event.
  Call `lotui_lotml_set_text()` to update supported text widgets by ID.

The C# and Python packages currently target Windows x64.
