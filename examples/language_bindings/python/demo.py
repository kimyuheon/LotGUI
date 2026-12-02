"""Open a native LotGUI window and handle its events from Python."""

import ctypes as c
from pathlib import Path
import sys
import time


NO_EVENT = 1
ROW = 1
BUTTON_CLICKED = 1
DIALOG_CLOSED = 2
WINDOW_CLOSED = 3
LOTML_EVENT = 4
ACCEPTED = 1
CANCELLED = 2
RESULT_LABEL, ACTIONS, OPEN_BUTTON, EXIT_BUTTON = range(1, 5)
DIALOG_ID = 10


class Event(c.Structure):
    _fields_ = [("type", c.c_uint32), ("id", c.c_uint32), ("result", c.c_uint32)]


def bind(path, designer=False):
    library = c.CDLL(str(path))
    handle, string, number = c.c_void_p, c.c_char_p, c.c_uint32
    signatures = {
        "abi_version": (number, []),
        "last_error": (string, []),
        "window_create": (c.c_int32, [string, c.c_int32, c.c_int32, string, c.POINTER(handle)]),
        "window_show": (c.c_int32, [handle]),
        "window_step": (c.c_int32, [handle]),
        "window_poll_event": (c.c_int32, [handle, c.POINTER(Event)]),
        "window_close": (c.c_int32, [handle]),
        "window_destroy": (c.c_int32, [handle]),
        "layout_add": (c.c_int32, [handle, number, number, number]),
        "label_add": (c.c_int32, [handle, number, number, string]),
        "button_add": (c.c_int32, [handle, number, number, string]),
        "widget_set_text": (c.c_int32, [handle, number, string]),
        "button_set_enabled": (c.c_int32, [handle, number, number]),
        "dialog_show": (c.c_int32, [handle, number, string, string, string, string]),
    }
    if designer:
        signatures.update({
            "lotml_bind_event": (c.c_int32, [handle, string, number]),
            "lotml_load": (c.c_int32, [handle, string]),
            "lotml_set_text": (c.c_int32, [handle, string, string]),
        })
    for name, (result, arguments) in signatures.items():
        function = getattr(library, f"lotui_{name}")
        function.restype = result
        function.argtypes = arguments
    return library


class LotGuiWindow:
    def __init__(self, api, handle, check):
        self.api = api
        self.handle = handle
        self.check = check

    def show_dialog(self, title, message):
        self.check(self.api.lotui_dialog_show(
            self.handle, DIALOG_ID, title.encode("utf-8"), message.encode("utf-8"),
            "확인".encode("utf-8"), "취소".encode("utf-8")))
        print("dialog opened from Python", flush=True)

    def set_text(self, id, text):
        self.check(self.api.lotui_lotml_set_text(
            self.handle, id.encode("utf-8"), text.encode("utf-8")))


def run(package, designer=False):
    api = bind(package / "bin" / "lotui_c.dll", designer)
    if api.lotui_abi_version() != 1:
        raise RuntimeError("This example requires LotGUI C ABI 1.")

    def check(status):
        if status != 0:
            detail = api.lotui_last_error().decode("utf-8", errors="replace")
            raise RuntimeError(f"LotGUI ({status}): {detail}")

    def utf8(text):
        return text.encode("utf-8")

    font = package / "resources" / "fonts" / "NotoSansKR-Regular.ttf"
    window = c.c_void_p()
    title = "LotGUI Python — Designer" if designer else "LotGUI Python — 언어 바인딩"
    check(api.lotui_window_create(
        utf8(title), 680, 440, utf8(str(font)), c.byref(window)))
    try:
        designer_window = LotGuiWindow(api, window, check)
        callbacks = {}
        if designer:
            from screen_events import bind_events
            names = {}
            bind_events(names)
            for id, (name, handler) in enumerate(names.items(), start=1):
                check(api.lotui_lotml_bind_event(window, utf8(name), id))
                callbacks[id] = handler
            layout = Path(__file__).with_name("screen.lotml").resolve()
            check(api.lotui_lotml_load(window, utf8(str(layout))))
        else:
            check(api.lotui_label_add(window, 0, RESULT_LABEL, utf8("Python에서 LotGUI를 호출합니다.")))
            check(api.lotui_layout_add(window, 0, ACTIONS, ROW))
            check(api.lotui_button_add(window, ACTIONS, OPEN_BUTTON, utf8("대화상자 열기")))
            check(api.lotui_button_add(window, ACTIONS, EXIT_BUTTON, utf8("종료")))
        check(api.lotui_window_show(window))

        event = Event()
        while True:
            check(api.lotui_window_step(window))
            while True:
                status = api.lotui_window_poll_event(window, c.byref(event))
                if status == NO_EVENT:
                    break
                check(status)
                if event.type == WINDOW_CLOSED:
                    print("window closed", flush=True)
                    return
                if event.type == BUTTON_CLICKED and event.id == EXIT_BUTTON:
                    check(api.lotui_window_close(window))
                if event.type == BUTTON_CLICKED and event.id == OPEN_BUTTON:
                    check(api.lotui_dialog_show(
                        window, DIALOG_ID, utf8("Python 이벤트"),
                        utf8("Python에서 대화상자를 열었습니다."),
                        utf8("확인"), utf8("취소")))
                    check(api.lotui_button_set_enabled(window, OPEN_BUTTON, 0))
                    print("dialog opened from Python", flush=True)
                if event.type == LOTML_EVENT:
                    callbacks[event.id](designer_window)
                if event.type == DIALOG_CLOSED and event.id == DIALOG_ID:
                    caption, result = {
                        ACCEPTED: ("결과 · 확인", "accepted"),
                        CANCELLED: ("결과 · 취소", "cancelled"),
                    }.get(event.result, ("결과 · 닫힘", "dismissed"))
                    if designer:
                        designer_window.set_text("result", caption)
                    else:
                        check(api.lotui_widget_set_text(window, RESULT_LABEL, utf8(caption)))
                        check(api.lotui_button_set_enabled(window, OPEN_BUTTON, 1))
                    print(f"dialog {result}", flush=True)
            time.sleep(0.008)
    finally:
        check(api.lotui_window_destroy(window))


if __name__ == "__main__":
    designer = len(sys.argv) == 3 and sys.argv[2] == "designer"
    if len(sys.argv) != 2 and not designer:
        sys.exit("Usage: py demo.py <LanguageBindings package root> [designer]")
    run(Path(sys.argv[1]).resolve(), designer)
