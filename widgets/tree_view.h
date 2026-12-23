#pragma once

#include "core/widget.h"
#include "text/text_layout.h"

#include <cstddef>
#include <functional>
#include <memory>
#include <optional>
#include <string>
#include <string_view>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#define LOTUI_TREE_VIEW_HAS_RENAME 1
#define LOTUI_TREE_VIEW_HAS_MIXED_CHECK 1
#define LOTUI_TREE_VIEW_HAS_DROP 1
#define LOTUI_TREE_VIEW_HAS_MARKED 1

namespace lotui {

enum class TreeCheckState {
    Unchecked,
    Checked,
    Mixed,
};

enum class TreeIcon { None, Scene, Folder, Cube };

// Nodes are supplied in preorder. A child immediately follows its parent
// with depth one greater; IDs remain stable across model refreshes.
struct TreeNode {
    std::string id;
    std::string label;
    std::size_t depth{0};
    bool expanded{false};
    bool selectable{true};
    bool checkable{false};
    bool checked{false};
    bool mixed{false};
    TreeIcon icon{TreeIcon::None};
    TextureId iconTexture{invalidTextureId};
};

struct TreeViewStyle {
    Color background{srgbColor(0.10F, 0.13F, 0.17F, 1.0F)};
    Color hovered{srgbColor(0.18F, 0.24F, 0.29F, 1.0F)};
    Color selected{srgbColor(0.12F, 0.22F, 0.31F, 1.0F)};
    Color text{srgbColor(0.91F, 0.94F, 0.94F, 1.0F)};
    Color disabledText{srgbColor(0.52F, 0.58F, 0.60F, 1.0F)};
    Color disclosure{srgbColor(0.69F, 0.75F, 0.82F, 1.0F)};
    Color connector{srgbColor(0.39F, 0.48F, 0.52F, 0.75F)};
    Color checkboxOutline{srgbColor(0.57F, 0.65F, 0.73F, 1.0F)};
    Color checkboxBackground{srgbColor(0.13F, 0.18F, 0.21F, 1.0F)};
    Color checkboxChecked{srgbColor(0.20F, 0.49F, 0.78F, 1.0F)};
    Color checkboxMark{srgbColor(0.96F, 0.98F, 0.97F, 1.0F)};
    Color focusLine{srgbColor(0.32F, 0.63F, 0.88F, 1.0F)};
    Color dropTarget{srgbColor(0.14F, 0.27F, 0.36F, 1.0F)};
    Color iconColor{srgbColor(0.55F, 0.73F, 0.82F, 1.0F)};
    Color imageTint{srgbColor(1.0F, 1.0F, 1.0F, 1.0F)};
    float rowHeight{26.0F};
    float indent{16.0F};
    float padding{8.0F};
    float disclosureSize{12.0F};
    float labelSpacing{6.0F};
    float connectorWidth{1.0F};
    float checkboxSize{14.0F};
    float checkboxSpacing{7.0F};
    float dragThreshold{5.0F};
    float iconSize{16.0F};
    float iconSpacing{5.0F};
};

class TreeView final : public Widget {
public:
    using SelectionChangedHandler =
        std::function<void(std::optional<std::string_view>)>;
    using ExpansionChangedHandler =
        std::function<void(std::string_view, bool)>;
    using ActivatedHandler = std::function<void(std::string_view)>;
    using CheckedChangedHandler =
        std::function<void(std::string_view, bool)>;
    using RenameRequestedHandler =
        std::function<void(std::string_view, Rect)>;
    using DropAllowedHandler =
        std::function<bool(std::string_view, std::string_view)>;
    using DroppedHandler =
        std::function<void(std::string_view, std::string_view)>;

    TreeView(
        std::shared_ptr<const TextEngine> textEngine,
        std::vector<TreeNode> nodes = {},
        Size preferredSize = {260.0F, 240.0F},
        TreeViewStyle style = {},
        TextStyle textStyle = {});

    Size measure(const LayoutConstraints& constraints) const override;
    void setNodes(std::vector<TreeNode> nodes);
    const std::vector<TreeNode>& nodes() const noexcept;
    std::size_t visibleRowCount() const noexcept;
    bool setSelectedId(std::string_view id);
    std::optional<std::string> selectedId() const;
    // Drops the selected row without notifying (the host model cleared it).
    void clearSelection() noexcept;
    // Rows painted as selected in addition to selectedId() — for hosts whose
    // model keeps a multi-selection. Kept by ID across setNodes; no events.
    void setMarkedIds(std::vector<std::string> ids);
    bool isMarked(std::string_view id) const noexcept;
    bool setExpanded(std::string_view id, bool expanded);
    bool isExpanded(std::string_view id) const noexcept;
    bool setChecked(std::string_view id, bool checked);
    bool isChecked(std::string_view id) const noexcept;
    bool setCheckState(std::string_view id, TreeCheckState state);
    TreeCheckState checkState(std::string_view id) const noexcept;
    bool setLabel(std::string_view id, std::string label);
    Rect rowBounds(std::string_view id) const noexcept;
    Rect labelBounds(std::string_view id) const noexcept;
    Rect iconBounds(std::string_view id) const noexcept;
    bool requestRename(std::string_view id);
    void ensureVisible(std::string_view id) noexcept;
    void setScrollOffset(float offset) noexcept;
    float scrollOffset() const noexcept;
    void setEnabled(bool enabled) noexcept;
    bool isEnabled() const noexcept;
    void setOnSelectionChanged(SelectionChangedHandler handler);
    void setOnExpansionChanged(ExpansionChangedHandler handler);
    void setOnActivated(ActivatedHandler handler);
    void setOnCheckedChanged(CheckedChangedHandler handler);
    void setOnRenameRequested(RenameRequestedHandler handler);
    void setCanDrop(DropAllowedHandler handler);
    void setOnDropped(DroppedHandler handler);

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
    std::optional<std::size_t> nodeIndex(std::string_view id) const noexcept;
    std::optional<std::size_t> visibleIndex(std::string_view id) const noexcept;
    std::optional<std::size_t> visibleAt(Point position) const noexcept;
    bool hasChildren(std::size_t nodeIndex) const noexcept;
    void rebuildVisible();
    void clampScroll() noexcept;
    bool select(std::size_t nodeIndex, bool notify);
    bool expand(std::size_t nodeIndex, bool value, bool notify);
    bool moveSelection(int direction);
    bool check(std::size_t nodeIndex, bool checked, bool notify);
    bool validDrop(std::size_t source, std::size_t target) const;
    Rect checkboxBounds(std::size_t nodeIndex, Rect row) const noexcept;
    const TextLayout* layoutFor(const TreeNode& node) const;

    std::shared_ptr<const TextEngine> textEngine_;
    std::vector<TreeNode> nodes_;
    std::vector<std::size_t> visibleRows_;
    std::vector<std::optional<std::size_t>> parentIndices_;
    std::vector<bool> followingSibling_;
    mutable std::unordered_map<std::string, std::unique_ptr<TextLayout>> layouts_;
    Size preferredSize_{};
    TreeViewStyle style_{};
    TextStyle textStyle_{};
    std::optional<std::string> selectedId_;
    std::unordered_set<std::string> markedIds_;
    std::optional<std::size_t> hoveredRow_;
    std::optional<std::size_t> pressedRow_;
    std::optional<std::size_t> dropTargetRow_;
    Point pressPosition_{};
    bool dragging_{false};
    bool pressedDisclosure_{false};
    bool pressedCheckbox_{false};
    float scrollOffset_{0.0F};
    bool enabled_{true};
    bool focused_{false};
    SelectionChangedHandler onSelectionChanged_{};
    ExpansionChangedHandler onExpansionChanged_{};
    ActivatedHandler onActivated_{};
    CheckedChangedHandler onCheckedChanged_{};
    RenameRequestedHandler onRenameRequested_{};
    DropAllowedHandler canDrop_{};
    DroppedHandler onDropped_{};
};

} // namespace lotui
