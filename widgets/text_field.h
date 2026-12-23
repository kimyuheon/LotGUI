#pragma once

#include "text/text_layout.h"
#include "core/widget.h"

#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace lotui {

struct TextFieldStyle {
    Color normal{srgbColor(0.12F, 0.15F, 0.21F, 1.0F)};
    Color hovered{srgbColor(0.16F, 0.20F, 0.28F, 1.0F)};
    Color disabled{srgbColor(0.22F, 0.24F, 0.28F, 1.0F)};
    Color text{srgbColor(0.93F, 0.95F, 1.0F, 1.0F)};
    Color composition{srgbColor(0.36F, 0.68F, 1.0F, 1.0F)};
    Color caret{srgbColor(0.96F, 0.97F, 1.0F, 1.0F)};
    Color focusRing{srgbColor(0.96F, 0.82F, 0.32F, 1.0F)};
    EdgeInsets contentPadding{12.0F, 8.0F, 12.0F, 8.0F};
    float cornerRadius{7.0F};
    float focusRingWidth{2.0F};
    float caretWidth{1.5F};
    Color selection{srgbColor(0.23F, 0.43F, 0.68F, 0.85F)};
};

class TextField final : public Widget {
public:
    using ChangedHandler = std::function<void(const std::string&)>;
    using SubmittedHandler = std::function<void(const std::string&)>;
    using ClipboardWriteHandler = std::function<bool(std::string)>;
    using ClipboardReadHandler =
        std::function<std::optional<std::string>()>;

    TextField(
        std::shared_ptr<const TextEngine> textEngine,
        std::string text = {},
        Size preferredSize = {220.0F, 40.0F},
        ChangedHandler onChanged = {},
        SubmittedHandler onSubmitted = {},
        TextFieldStyle style = {},
        TextStyle textStyle = {});

    Size measure(const LayoutConstraints& constraints) const override;

    void setText(std::string text);
    const std::string& text() const noexcept;
    bool canUndo() const noexcept;
    bool canRedo() const noexcept;
    bool undo();
    bool redo();
    const std::string& composition() const noexcept;
    std::size_t cursorByteOffset() const noexcept;
    std::string selectedText() const;

    void setEnabled(bool enabled) noexcept;
    bool isEnabled() const noexcept;
    void setReadOnly(bool readOnly) noexcept;
    bool isReadOnly() const noexcept;
    bool isFocused() const noexcept;
    void setPreferredSize(Size preferredSize) noexcept;
    Size preferredSize() const noexcept;
    void setOnChanged(ChangedHandler onChanged);
    void setOnSubmitted(SubmittedHandler onSubmitted);
    void setClipboardHandlers(
        ClipboardWriteHandler write,
        ClipboardReadHandler read);
    void setStyle(TextFieldStyle style) noexcept;
    const TextFieldStyle& style() const noexcept;

protected:
    void onPaint(std::vector<PaintCommand>& commands) const override;
    bool acceptsPointerEvents() const noexcept override;
    bool onPointerEvent(const WidgetPointerEvent& event) override;
    bool acceptsFocus() const noexcept override;
    bool onFocusChanged(bool focused) override;
    bool onKeyEvent(const WidgetKeyEvent& event) override;
    bool acceptsTextInput() const noexcept override;
    Rect textInputRect() const override;
    bool onTextInputEvent(const TextInputEvent& event) override;

private:
    struct EditSnapshot {
        std::string text;
        std::size_t cursor;
        std::size_t anchor;
    };

    void recordEdit(bool typing);
    void restoreEdit(EditSnapshot snapshot);
    void endTypingGroup() noexcept;
    std::string displayText() const;
    float prefixWidth(std::size_t committedByteOffset) const;
    float compositionWidth() const;
    float contentY(float textHeight) const noexcept;
    std::size_t byteOffsetAt(float x) const;
    std::size_t selectionStart() const noexcept;
    std::size_t selectionEnd() const noexcept;
    bool hasSelection() const noexcept;
    void updateHorizontalOffset() const;
    float caretPosition() const;
    void insertCommitted(std::string text, bool typing = false);
    bool eraseSelection();
    void erasePrevious();
    void eraseNext();
    void moveCursorLeft() noexcept;
    void moveCursorRight() noexcept;
    void clearComposition() noexcept;
    void notifyChanged();
    void invalidateLayouts() const noexcept;
    const TextLayout& ensureDisplayLayout(float maximumWidth) const;
    float measureTextWidth(std::string_view text) const;

    std::shared_ptr<const TextEngine> textEngine_;
    std::string text_;
    std::string composition_;
    std::size_t cursorByteOffset_{0};
    std::size_t selectionAnchorByteOffset_{0};
    std::size_t compositionSelectionStart_{0};
    std::size_t compositionSelectionLength_{0};
    std::vector<EditSnapshot> undoStack_;
    std::vector<EditSnapshot> redoStack_;
    bool typingGroup_{false};
    Size preferredSize_{220.0F, 40.0F};
    ChangedHandler onChanged_{};
    SubmittedHandler onSubmitted_{};
    ClipboardWriteHandler clipboardWrite_{};
    ClipboardReadHandler clipboardRead_{};
    TextFieldStyle style_{};
    TextStyle textStyle_{};
    bool enabled_{true};
    bool readOnly_{false};
    bool focused_{false};
    bool hovered_{false};
    bool draggingSelection_{false};
    mutable std::unique_ptr<TextLayout> displayLayout_;
    mutable float displayLayoutWidth_{-1.0F};
    mutable float caretOffset_{0.0F};
    mutable float horizontalOffset_{0.0F};
};

} // namespace lotui
