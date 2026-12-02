using System;
using System.Collections.Generic;

internal static class LotmlEvents_screen
{
    private static void handle_dialogButton_onClick_0d68f7f443(LotGuiWindow window)
    {
        window.ShowDialog("C# 이벤트", "VS Code에서 작성한 C# 코드가 실행됐습니다.");
    }

    // LotGUI handler insertion point

    internal static void Bind(Dictionary<string, Action<LotGuiWindow>> events)
    {
        events["dialogButton_onClick"] = handle_dialogButton_onClick_0d68f7f443;
        // LotGUI binding insertion point
    }
}
