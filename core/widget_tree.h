#pragma once

#include "core/focus_manager.h"
#include "core/widget.h"

#include <memory>
#include <unordered_map>
#include <vector>

namespace lotui {

struct WidgetPointerUpdate {
    bool handled{false};
    bool captureStarted{false};
    bool captureEnded{false};
    bool focusChanged{false};
    bool needsRepaint{false};
};

struct WidgetKeyUpdate {
    bool handled{false};
    bool focusChanged{false};
    bool needsRepaint{false};
};

struct WidgetTextInputUpdate {
    bool handled{false};
    bool needsRepaint{false};
};

struct WidgetScrollUpdate {
    bool handled{false};
    bool needsRepaint{false};
};

class WidgetTree {
public:
    explicit WidgetTree(std::unique_ptr<Widget> root);

    WidgetTree(const WidgetTree&) = delete;
    WidgetTree& operator=(const WidgetTree&) = delete;
    WidgetTree(WidgetTree&&) noexcept = default;
    WidgetTree& operator=(WidgetTree&&) noexcept = default;

    Widget& root() noexcept;
    const Widget& root() const noexcept;

    void setRoot(std::unique_ptr<Widget> root);
    void layout(Rect bounds);
    void layout(Rect bounds, Rect clip);
    void paint(std::vector<PaintCommand>& commands) const;

    WidgetPointerUpdate pointerMoved(
        Point position,
        KeyModifiers modifiers = {});
    WidgetPointerUpdate pointerPressed(
        Point position,
        PointerButton button,
        KeyModifiers modifiers = {});
    WidgetPointerUpdate pointerReleased(
        Point position,
        PointerButton button,
        KeyModifiers modifiers = {});
    WidgetPointerUpdate cancelPointer();
    WidgetScrollUpdate scroll(
        Point position,
        Point delta,
        ScrollDeltaMode mode = ScrollDeltaMode::Pixel);

    WidgetKeyUpdate keyPressed(
        KeyCode key,
        KeyModifiers modifiers = {},
        bool repeat = false);
    WidgetKeyUpdate keyReleased(
        KeyCode key,
        KeyModifiers modifiers = {});
    WidgetKeyUpdate cancelKeyboard();
    WidgetTextInputUpdate textInput(const TextInputEvent& event);
    TextInputState textInputState() const;
    // Request keyboard focus within the active focus scope after layout.
    WidgetKeyUpdate focusWidget(const Widget& widget);
    WidgetKeyUpdate moveFocus(bool reverse = false);
    WidgetKeyUpdate clearFocus();
    Widget* focusedWidget() noexcept;
    const Widget* focusedWidget() const noexcept;

private:
    void syncHitTests();
    bool syncFocusTargets();
    bool applyFocusChange(const FocusChange& change);
    bool dispatch(
        PointerTargetId target,
        WidgetPointerEventType type,
        Point position,
        PointerButton button,
        bool inside,
        KeyModifiers modifiers = {});
    bool transitionHover(
        PointerTargetId target,
        Point position,
        KeyModifiers modifiers = {});

    std::unique_ptr<Widget> root_;
    PointerRouter pointerRouter_;
    FocusManager focusManager_;
    PointerTargetId visualHoverTarget_{invalidPointerTarget};
    PointerTargetId activeFocusScope_{invalidPointerTarget};
    std::unordered_map<PointerTargetId, PointerTargetId> scopeFocusHistory_;
};

} // namespace lotui
