using System.Runtime.InteropServices;

var designer = args.Length == 2 && args[1] == "designer";
if (args.Length != 1 && !designer)
{
    Console.Error.WriteLine("Usage: dotnet run -- <LanguageBindings package root> [designer]");
    return 2;
}

const uint ResultLabel = 1, Actions = 2, OpenButton = 3, ExitButton = 4;
var package = Path.GetFullPath(args[0]);
var dll = Path.Combine(package, "bin", "lotui_c.dll");
var font = Path.Combine(package, "resources", "fonts", "NotoSansKR-Regular.ttf");
var nativeLibrary = NativeLibrary.Load(dll);
NativeLibrary.SetDllImportResolver(typeof(LotGUI).Assembly, (name, _, _) =>
    name == LotGUI.Library ? nativeLibrary : IntPtr.Zero);
if (LotGUI.AbiVersion() != 1)
    throw new InvalidOperationException("This example requires LotGUI C ABI 1.");

var title = designer ? "LotGUI C# — Designer" : "LotGUI C# — 언어 바인딩";
LotGUI.Check(LotGUI.Create(title, 680, 440, font, out var window));
try
{
    var designerWindow = new LotGuiWindow(window);
    var callbacks = new Dictionary<uint, Action<LotGuiWindow>>();
    if (designer)
    {
        var names = new Dictionary<string, Action<LotGuiWindow>>();
        LotmlEvents_screen.Bind(names);
        foreach (var entry in names)
        {
            var id = (uint)callbacks.Count + 1;
            LotGUI.Check(LotGUI.BindLotmlEvent(window, entry.Key, id));
            callbacks.Add(id, entry.Value);
        }
        LotGUI.Check(LotGUI.LoadLotml(window, Path.Combine(AppContext.BaseDirectory, "screen.lotml")));
    }
    else
    {
        LotGUI.Check(LotGUI.AddLabel(window, 0, ResultLabel, "C#에서 LotGUI를 호출합니다."));
        LotGUI.Check(LotGUI.AddLayout(window, 0, Actions, LotGUI.Row));
        LotGUI.Check(LotGUI.AddButton(window, Actions, OpenButton, "대화상자 열기"));
        LotGUI.Check(LotGUI.AddButton(window, Actions, ExitButton, "종료"));
    }
    LotGUI.Check(LotGUI.Show(window));

    while (true)
    {
        LotGUI.Check(LotGUI.Step(window));
        while (true)
        {
            var status = LotGUI.PollEvent(window, out var uiEvent);
            if (status == LotGUI.NoEvent) break;
            LotGUI.Check(status);
            switch (uiEvent.Type)
            {
                case LotGUI.WindowClosed:
                    Console.WriteLine("window closed");
                    return 0;
                case LotGUI.ButtonClicked when uiEvent.Id == ExitButton:
                    LotGUI.Check(LotGUI.Close(window));
                    break;
                case LotGUI.ButtonClicked when uiEvent.Id == OpenButton:
                    LotGUI.Check(LotGUI.ShowDialog(window, LotGuiWindow.DialogId, "C# 이벤트",
                        "C#에서 대화상자를 열었습니다.", "확인", "취소"));
                    LotGUI.Check(LotGUI.SetButtonEnabled(window, OpenButton, 0));
                    Console.WriteLine("dialog opened from C#");
                    break;
                case LotGUI.LotmlEvent:
                    callbacks[uiEvent.Id](designerWindow);
                    break;
                case LotGUI.DialogClosed when uiEvent.Id == LotGuiWindow.DialogId:
                    var (caption, result) = uiEvent.Result switch
                    {
                        LotGUI.Accepted => ("결과 · 확인", "accepted"),
                        LotGUI.Cancelled => ("결과 · 취소", "cancelled"),
                        _ => ("결과 · 닫힘", "dismissed"),
                    };
                    if (designer)
                        designerWindow.SetText("result", caption);
                    else
                    {
                        LotGUI.Check(LotGUI.SetText(window, ResultLabel, caption));
                        LotGUI.Check(LotGUI.SetButtonEnabled(window, OpenButton, 1));
                    }
                    Console.WriteLine($"dialog {result}");
                    break;
            }
        }
        Thread.Sleep(8);
    }
}
finally
{
    LotGUI.Check(LotGUI.Destroy(window));
}

internal sealed class LotGuiWindow(IntPtr handle)
{
    internal const uint DialogId = 10;

    public void ShowDialog(string title, string message)
    {
        LotGUI.Check(LotGUI.ShowDialog(handle, DialogId, title, message, "확인", "취소"));
        Console.WriteLine("dialog opened from C#");
    }

    public void SetText(string id, string text) => LotGUI.Check(LotGUI.SetLotmlText(handle, id, text));
}

internal static class LotGUI
{
    internal const string Library = "lotui_c";
    internal const int NoEvent = 1;
    internal const uint Row = 1;
    internal const uint ButtonClicked = 1, DialogClosed = 2, WindowClosed = 3, LotmlEvent = 4;
    internal const uint Accepted = 1, Cancelled = 2;

    [StructLayout(LayoutKind.Sequential)]
    internal struct Event
    {
        public uint Type;
        public uint Id;
        public uint Result;
    }

    internal static void Check(int status)
    {
        if (status != 0)
            throw new InvalidOperationException(
                $"LotGUI ({status}): {Marshal.PtrToStringUTF8(LastError())}");
    }

    [DllImport(Library, EntryPoint = "lotui_abi_version", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern uint AbiVersion();

    [DllImport(Library, EntryPoint = "lotui_last_error", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    private static extern IntPtr LastError();

    [DllImport(Library, EntryPoint = "lotui_window_create", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int Create([MarshalAs(UnmanagedType.LPUTF8Str)] string title,
        int width, int height, [MarshalAs(UnmanagedType.LPUTF8Str)] string font, out IntPtr window);

    [DllImport(Library, EntryPoint = "lotui_window_show", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int Show(IntPtr window);

    [DllImport(Library, EntryPoint = "lotui_window_step", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int Step(IntPtr window);

    [DllImport(Library, EntryPoint = "lotui_window_poll_event", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int PollEvent(IntPtr window, out Event uiEvent);

    [DllImport(Library, EntryPoint = "lotui_window_close", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int Close(IntPtr window);

    [DllImport(Library, EntryPoint = "lotui_window_destroy", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int Destroy(IntPtr window);

    [DllImport(Library, EntryPoint = "lotui_layout_add", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int AddLayout(IntPtr window, uint parent, uint id, uint orientation);

    [DllImport(Library, EntryPoint = "lotui_label_add", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int AddLabel(IntPtr window, uint parent, uint id,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string text);

    [DllImport(Library, EntryPoint = "lotui_button_add", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int AddButton(IntPtr window, uint parent, uint id,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string text);

    [DllImport(Library, EntryPoint = "lotui_widget_set_text", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int SetText(IntPtr window, uint id, [MarshalAs(UnmanagedType.LPUTF8Str)] string text);

    [DllImport(Library, EntryPoint = "lotui_button_set_enabled", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int SetButtonEnabled(IntPtr window, uint id, uint enabled);

    [DllImport(Library, EntryPoint = "lotui_dialog_show", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int ShowDialog(IntPtr window, uint id,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string title, [MarshalAs(UnmanagedType.LPUTF8Str)] string message,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string accept, [MarshalAs(UnmanagedType.LPUTF8Str)] string cancel);

    [DllImport(Library, EntryPoint = "lotui_lotml_bind_event", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int BindLotmlEvent(IntPtr window, [MarshalAs(UnmanagedType.LPUTF8Str)] string name, uint id);

    [DllImport(Library, EntryPoint = "lotui_lotml_load", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int LoadLotml(IntPtr window, [MarshalAs(UnmanagedType.LPUTF8Str)] string path);

    [DllImport(Library, EntryPoint = "lotui_lotml_set_text", CallingConvention = CallingConvention.Cdecl, ExactSpelling = true)]
    internal static extern int SetLotmlText(IntPtr window, [MarshalAs(UnmanagedType.LPUTF8Str)] string id,
        [MarshalAs(UnmanagedType.LPUTF8Str)] string text);
}
