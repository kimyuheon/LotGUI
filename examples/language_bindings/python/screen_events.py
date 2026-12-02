def handle_dialogButton_onClick_0d68f7f443(window):
    window.show_dialog("Python 이벤트", "VS Code에서 작성한 Python 코드가 실행됐습니다.")


# LotGUI handler insertion point

def bind_events(events):
    events["dialogButton_onClick"] = handle_dialogButton_onClick_0d68f7f443
    # LotGUI binding insertion point
    pass
