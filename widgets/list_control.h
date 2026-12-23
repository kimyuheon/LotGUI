#pragma once

#include "core/widget.h"
#include "text/text_layout.h"

#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace lotui {

enum class ListCellKind {
    Text,
    CheckBox,
    ComboBox,
    Lookup,
    ActionButton,
};

struct ListColumn {
    std::string id;
    std::string title;
    float width{120.0F};
    float minimumWidth{40.0F};
    bool resizable{true};
    bool sortable{true};
    bool reorderable{true};
};

enum class ListSortDirection {
    Ascending,
    Descending,
};

struct ListSortDescriptor {
    std::size_t column{0};
    ListSortDirection direction{ListSortDirection::Ascending};
};

constexpr bool operator==(
    ListSortDescriptor left,
    ListSortDescriptor right) noexcept {
    return left.column == right.column && left.direction == right.direction;
}

constexpr bool operator!=(
    ListSortDescriptor left,
    ListSortDescriptor right) noexcept {
    return !(left == right);
}

struct ListCell {
    ListCellKind kind{ListCellKind::Text};
    std::string text;
    bool checked{false};
    std::vector<std::string> options;
    std::size_t selectedOption{0};
    bool editable{true};
};

using ListRow = std::vector<ListCell>;

struct ListCellAddress {
    std::size_t row{0};
    std::size_t column{0};
};

constexpr bool operator==(
    ListCellAddress left,
    ListCellAddress right) noexcept {
    return left.row == right.row && left.column == right.column;
}

constexpr bool operator!=(
    ListCellAddress left,
    ListCellAddress right) noexcept {
    return !(left == right);
}

struct ListCellRange {
    ListCellAddress first{};
    ListCellAddress last{};

    constexpr bool contains(ListCellAddress address) const noexcept {
        return address.row >= first.row && address.row <= last.row &&
            address.column >= first.column && address.column <= last.column;
    }
};

constexpr bool operator==(
    ListCellRange left,
    ListCellRange right) noexcept {
    return left.first == right.first && left.last == right.last;
}

constexpr bool operator!=(
    ListCellRange left,
    ListCellRange right) noexcept {
    return !(left == right);
}

enum class ListSelectionMode {
    Cell,
    Row,
};

enum class ListCellAction {
    Activate,
    BeginEdit,
    ToggleCheck,
    OpenComboBox,
    OpenLookup,
    InvokeButton,
};

struct ListCellEvent {
    ListCellAddress address{};
    ListCellAction action{ListCellAction::Activate};
    Rect anchor{};
};

struct ListControlStyle {
    Color background{srgbColor(0.09F, 0.11F, 0.16F, 1.0F)};
    Color headerBackground{srgbColor(0.14F, 0.17F, 0.23F, 1.0F)};
    Color alternateRow{srgbColor(0.11F, 0.13F, 0.18F, 1.0F)};
    Color hoveredCell{srgbColor(0.18F, 0.24F, 0.34F, 1.0F)};
    Color selectedCell{srgbColor(0.15F, 0.38F, 0.70F, 1.0F)};
    Color selectedCellFocused{srgbColor(0.13F, 0.46F, 0.90F, 1.0F)};
    Color gridLine{srgbColor(0.24F, 0.27F, 0.34F, 1.0F)};
    Color text{srgbColor(0.91F, 0.93F, 0.97F, 1.0F)};
    Color secondaryText{srgbColor(0.66F, 0.70F, 0.78F, 1.0F)};
    Color controlBackground{srgbColor(0.18F, 0.22F, 0.29F, 1.0F)};
    Color controlAccent{srgbColor(0.32F, 0.65F, 1.0F, 1.0F)};
    Color focusRing{srgbColor(0.96F, 0.82F, 0.32F, 1.0F)};
    Color scrollBarTrack{srgbColor(0.12F, 0.14F, 0.19F, 1.0F)};
    Color scrollBarThumb{srgbColor(0.34F, 0.39F, 0.48F, 1.0F)};
    Color scrollBarThumbHovered{srgbColor(0.43F, 0.50F, 0.62F, 1.0F)};
    Color scrollBarThumbPressed{srgbColor(0.32F, 0.65F, 1.0F, 1.0F)};
    Color headerHovered{srgbColor(0.18F, 0.22F, 0.30F, 1.0F)};
    Color headerPressed{srgbColor(0.21F, 0.29F, 0.40F, 1.0F)};
    Color sortIndicator{srgbColor(0.52F, 0.72F, 1.0F, 1.0F)};
    Color columnResizeHandle{srgbColor(0.32F, 0.65F, 1.0F, 1.0F)};
    Color columnReorderIndicator{srgbColor(0.96F, 0.82F, 0.32F, 1.0F)};
    Color frozenColumnDivider{srgbColor(0.32F, 0.65F, 1.0F, 0.85F)};
    EdgeInsets cellPadding{8.0F, 4.0F, 8.0F, 4.0F};
    float headerHeight{30.0F};
    float rowHeight{28.0F};
    float controlSize{18.0F};
    float gridLineWidth{1.0F};
    float focusRingWidth{2.0F};
    float cornerRadius{6.0F};
    float scrollBarThickness{10.0F};
    float minimumScrollThumbLength{22.0F};
    float columnResizeHandleWidth{2.0F};
    float columnResizeHitWidth{8.0F};
    float columnReorderDragThreshold{6.0F};
    float columnReorderIndicatorWidth{3.0F};
    float frozenColumnDividerWidth{2.0F};
};

class ListControl final : public Widget {
public:
    using SelectionChangedHandler =
        std::function<void(std::optional<ListCellAddress>)>;
    using SelectionRangeChangedHandler =
        std::function<void(std::optional<ListCellRange>)>;
    using CellActionHandler = std::function<void(const ListCellEvent&)>;
    using SortChangedHandler =
        std::function<void(std::optional<ListSortDescriptor>)>;
    using ColumnResizedHandler =
        std::function<void(std::size_t column, float width)>;
    using ColumnReorderedHandler =
        std::function<void(std::size_t from, std::size_t to)>;
    using HeaderFilterRequestedHandler =
        std::function<void(std::size_t column, Rect anchor)>;
    using ClipboardWriteHandler = std::function<void(std::string)>;
    using ClipboardReadHandler =
        std::function<std::optional<std::string>()>;

    explicit ListControl(
        std::shared_ptr<const TextEngine> textEngine,
        std::vector<ListColumn> columns = {},
        std::vector<ListRow> rows = {},
        Size preferredSize = {480.0F, 280.0F},
        SelectionChangedHandler onSelectionChanged = {},
        CellActionHandler onCellAction = {},
        ListControlStyle style = {},
        TextStyle textStyle = {});

    Size measure(const LayoutConstraints& constraints) const override;

    void setColumns(std::vector<ListColumn> columns);
    const std::vector<ListColumn>& columns() const noexcept;
    void setRows(std::vector<ListRow> rows);
    const std::vector<ListRow>& rows() const noexcept;
    void setColumnWidth(std::size_t column, float width);
    float columnWidth(std::size_t column) const noexcept;
    void moveColumn(std::size_t from, std::size_t to);
    void setFrozenColumnCount(std::size_t count) noexcept;
    std::size_t frozenColumnCount() const noexcept;
    Rect headerCellBounds(std::size_t column) const noexcept;
    Rect headerFilterBounds(std::size_t column) const noexcept;
    Rect columnResizeHandleBounds(std::size_t column) const noexcept;
    void setCell(ListCellAddress address, ListCell cell);
    const ListCell* cell(ListCellAddress address) const noexcept;

    void setSelectedCell(std::optional<ListCellAddress> address);
    std::optional<ListCellAddress> selectedCell() const noexcept;
    void setSelectedRange(std::optional<ListCellRange> range);
    std::optional<ListCellRange> selectedRange() const noexcept;
    bool isCellSelected(ListCellAddress address) const noexcept;
    void setSelectionMode(ListSelectionMode mode);
    ListSelectionMode selectionMode() const noexcept;
    std::string copySelectionAsTsv() const;
    std::size_t pasteTsv(
        std::string_view text,
        std::optional<ListCellAddress> start = std::nullopt);
    void setComboSelection(ListCellAddress address, std::size_t option);
    void setCellText(ListCellAddress address, std::string text);
    void setChecked(ListCellAddress address, bool checked);

    void setScrollOffset(Point offset) noexcept;
    Point scrollOffset() const noexcept;
    Size contentSize() const noexcept;
    void ensureCellVisible(ListCellAddress address) noexcept;

    bool hasVerticalScrollBar() const noexcept;
    bool hasHorizontalScrollBar() const noexcept;
    Rect verticalScrollBarBounds() const noexcept;
    Rect verticalScrollThumbBounds() const noexcept;
    Rect horizontalScrollBarBounds() const noexcept;
    Rect horizontalScrollThumbBounds() const noexcept;

    Rect cellBounds(ListCellAddress address) const noexcept;
    Rect cellActionBounds(ListCellAddress address) const noexcept;

    void setEnabled(bool enabled) noexcept;
    bool isEnabled() const noexcept;
    bool isFocused() const noexcept;
    void setPreferredSize(Size preferredSize) noexcept;
    void setOnSelectionChanged(SelectionChangedHandler handler);
    void setOnSelectionRangeChanged(SelectionRangeChangedHandler handler);
    void setOnCellAction(CellActionHandler handler);
    void setClipboardHandlers(
        ClipboardWriteHandler write,
        ClipboardReadHandler read);
    void setSortDescriptor(std::optional<ListSortDescriptor> descriptor);
    std::optional<ListSortDescriptor> sortDescriptor() const noexcept;
    void setOnSortChanged(SortChangedHandler handler);
    void setOnColumnResized(ColumnResizedHandler handler);
    void setOnColumnReordered(ColumnReorderedHandler handler);
    void setOnHeaderFilterRequested(HeaderFilterRequestedHandler handler);
    void setHeaderFilterActive(std::size_t column, bool active);
    bool isHeaderFilterActive(std::size_t column) const noexcept;
    void setStyle(ListControlStyle style) noexcept;
    const ListControlStyle& style() const noexcept;

protected:
    void onArrange() override;
    void onPaint(std::vector<PaintCommand>& commands) const override;
    bool acceptsPointerEvents() const noexcept override;
    bool onPointerEvent(const WidgetPointerEvent& event) override;
    bool acceptsFocus() const noexcept override;
    bool onFocusChanged(bool focused) override;
    bool onKeyEvent(const WidgetKeyEvent& event) override;
    bool onScrollEvent(const WidgetScrollEvent& event) override;

private:
    enum class ScrollBarPart {
        None,
        VerticalTrack,
        VerticalThumb,
        HorizontalTrack,
        HorizontalThumb,
        Corner,
    };

    enum class ScrollDragAxis {
        None,
        Vertical,
        Horizontal,
    };

    struct ScrollGeometry {
        Rect viewport{};
        Rect header{};
        Rect data{};
        Rect verticalTrack{};
        Rect verticalThumb{};
        Rect horizontalTrack{};
        Rect horizontalThumb{};
        Rect corner{};
        float frozenWidth{0.0F};
        float scrollableViewportWidth{0.0F};
        float scrollableContentWidth{0.0F};
        bool vertical{false};
        bool horizontal{false};
    };

    struct LayoutCache {
        std::string text;
        float maximumWidth{-1.0F};
        std::unique_ptr<TextLayout> layout;
    };

    Rect contentBounds() const noexcept;
    ScrollGeometry scrollGeometry() const noexcept;
    ScrollBarPart scrollBarPartAt(Point position) const noexcept;
    bool updateScrollBarHover(Point position) noexcept;
    bool dragScrollBar(Point position) noexcept;
    bool pageScrollBar(ScrollBarPart part, Point position) noexcept;
    bool scrollBy(Point delta) noexcept;
    void paintScrollBars(
        const ScrollGeometry& geometry,
        Rect paintClip,
        std::vector<PaintCommand>& commands) const;
    std::optional<ListCellAddress> addressAt(Point position) const noexcept;
    std::optional<std::size_t> headerColumnAt(Point position) const noexcept;
    std::optional<std::size_t> headerFilterColumnAt(Point position) const noexcept;
    std::optional<std::size_t> resizeColumnAt(Point position) const noexcept;
    std::optional<std::size_t> reorderTargetAt(Point position) const noexcept;
    bool updateHeaderHover(Point position) noexcept;
    bool dragColumnResize(Point position);
    bool dragColumnReorder(Point position) noexcept;
    bool toggleSort(std::size_t column);
    void paintSortIndicator(
        std::size_t column,
        Rect headerCell,
        Rect paintClip,
        std::vector<PaintCommand>& commands) const;
    void paintColumnGuides(
        const ScrollGeometry& geometry,
        Rect paintClip,
        std::vector<PaintCommand>& commands) const;
    bool isValidAddress(ListCellAddress address) const noexcept;
    float columnStart(std::size_t column) const noexcept;
    float frozenColumnsWidth() const noexcept;
    float columnViewportX(
        std::size_t column,
        const ScrollGeometry& geometry) const noexcept;
    Rect columnPaintClip(
        std::size_t column,
        const ScrollGeometry& geometry,
        Rect baseClip) const noexcept;
    static std::size_t remapColumnIndex(
        std::size_t index,
        std::size_t from,
        std::size_t to) noexcept;
    void clampScrollOffset() noexcept;
    bool select(std::optional<ListCellAddress> address, bool notify);
    bool extendSelection(ListCellAddress address, bool notify);
    bool applySelection(
        std::optional<ListCellAddress> anchor,
        std::optional<ListCellAddress> active,
        bool notify);
    bool moveSelection(
        int rowDelta,
        int columnDelta,
        bool extend = false);
    bool activateCell(ListCellAddress address, bool editText);
    ListCellAction defaultAction(
        const ListCell& cell,
        bool editText) const noexcept;
    void notifyCellAction(ListCellAddress address, ListCellAction action);
    void invalidateLayouts() const noexcept;
    const TextLayout& ensureLayout(
        std::size_t cacheIndex,
        std::string_view text,
        float maximumWidth) const;
    std::size_t cacheIndex(
        std::size_t row,
        std::size_t column) const noexcept;
    std::string displayText(const ListCell& cell) const;
    void paintText(
        std::size_t cacheIndex,
        std::string_view text,
        Rect bounds,
        Rect paintClip,
        Color color,
        std::vector<PaintCommand>& commands) const;
    void paintCellControl(
        const ListCell& cell,
        Rect bounds,
        Rect paintClip,
        std::vector<PaintCommand>& commands) const;

    std::shared_ptr<const TextEngine> textEngine_;
    std::vector<ListColumn> columns_;
    std::vector<ListRow> rows_;
    Size preferredSize_{480.0F, 280.0F};
    SelectionChangedHandler onSelectionChanged_{};
    SelectionRangeChangedHandler onSelectionRangeChanged_{};
    CellActionHandler onCellAction_{};
    ClipboardWriteHandler clipboardWrite_{};
    ClipboardReadHandler clipboardRead_{};
    SortChangedHandler onSortChanged_{};
    ColumnResizedHandler onColumnResized_{};
    ColumnReorderedHandler onColumnReordered_{};
    HeaderFilterRequestedHandler onHeaderFilterRequested_{};
    std::vector<bool> headerFiltersActive_;
    ListControlStyle style_{};
    TextStyle textStyle_{};
    std::optional<ListCellAddress> selectedCell_;
    std::optional<ListCellAddress> selectionAnchor_;
    ListSelectionMode selectionMode_{ListSelectionMode::Cell};
    std::optional<ListCellAddress> hoveredCell_;
    std::optional<ListCellAddress> pressedCell_;
    Point scrollOffset_{};
    bool enabled_{true};
    bool focused_{false};
    bool pointerPressed_{false};
    bool selectionDragged_{false};
    ScrollBarPart hoveredScrollBarPart_{ScrollBarPart::None};
    ScrollDragAxis scrollDragAxis_{ScrollDragAxis::None};
    float scrollDragPointerStart_{0.0F};
    float scrollDragOffsetStart_{0.0F};
    std::optional<std::size_t> hoveredHeaderColumn_;
    std::optional<std::size_t> hoveredResizeColumn_;
    std::optional<std::size_t> pressedHeaderColumn_;
    std::optional<std::size_t> pressedFilterColumn_;
    std::optional<std::size_t> resizingColumn_;
    float columnResizePointerStart_{0.0F};
    float columnResizeWidthStart_{0.0F};
    std::optional<std::size_t> reorderingColumn_;
    std::optional<std::size_t> reorderTargetColumn_;
    float columnReorderPointerStart_{0.0F};
    std::size_t frozenColumnCount_{0};
    std::optional<ListSortDescriptor> sortDescriptor_;
    std::optional<ListCellAddress> lastClickedCell_;
    std::uint64_t lastClickMilliseconds_{0};
    mutable std::vector<LayoutCache> layouts_;
};

} // namespace lotui
