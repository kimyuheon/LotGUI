#include "bindings/lotui_c.h"

#include "core/widget_tree.h"
#include "declarative/lotml.h"
#include "platform/windows/hosted_platform.h"
#include "renderer/vulkan/vulkan_renderer.h"
#include "text/freetype/freetype_text_engine.h"
#include "widgets/button.h"
#include "widgets/dialog.h"
#include "widgets/label.h"
#include "widgets/linear_layout.h"

#include <array>
#include <atomic>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <optional>
#include <stdexcept>
#include <thread>
#include <unordered_map>
#include <utility>

namespace {

using namespace lotui;

static_assert(sizeof(LotUIEvent) == 3 * sizeof(uint32_t));
thread_local std::array<char, 1024> errorText{};
std::atomic_flag windowReserved = ATOMIC_FLAG_INIT;

class ApiError final : public std::runtime_error {
public:
    ApiError(LotUIStatus status, const char* message)
        : std::runtime_error(message), status(status) {}
    LotUIStatus status;
};

void require(bool condition, LotUIStatus status, const char* message) {
    if (!condition) throw ApiError(status, message);
}

template<class Operation>
LotUIStatus invoke(Operation operation) noexcept {
    errorText[0] = '\0';
    try {
        return operation();
    } catch (const ApiError& error) {
        std::snprintf(errorText.data(), errorText.size(), "%s", error.what());
        return error.status;
    } catch (const std::exception& error) {
        std::snprintf(errorText.data(), errorText.size(), "%s", error.what());
    } catch (...) {
        std::snprintf(errorText.data(), errorText.size(), "Unknown LotUI error");
    }
    return LOTUI_RUNTIME_ERROR;
}

class WindowReservation {
public:
    WindowReservation() {
        require(!windowReserved.test_and_set(std::memory_order_acquire),
            LOTUI_INVALID_STATE, "Only one LotUI binding window may be live");
    }
    ~WindowReservation() { windowReserved.clear(std::memory_order_release); }
    WindowReservation(const WindowReservation&) = delete;
    WindowReservation& operator=(const WindowReservation&) = delete;
};

const char* stringArgument(const char* text) {
    require(text != nullptr, LOTUI_INVALID_ARGUMENT, "Expected a UTF-8 string");
    return text;
}

LinearLayoutOptions layoutOptions(float spacing, float padding) {
    LinearLayoutOptions options;
    options.spacing = spacing;
    options.padding = EdgeInsets::all(padding);
    options.crossAxisAlignment = CrossAxisAlignment::Stretch;
    return options;
}

std::unique_ptr<Widget> dialogRoot(std::unique_ptr<Widget> content) {
    DialogHostStyle style;
    style.acceptOnUnhandledEnter = true;
    return std::make_unique<DialogHost>(std::move(content), style);
}

std::unique_ptr<Widget> createRoot() {
    auto content = std::make_unique<Column>();
    content->setOptions(layoutOptions(12.0F, 22.0F));
    content->setDecoration(BoxDecoration{colorFromSrgb(0x181B20)});
    return dialogRoot(std::move(content));
}

void setWidgetText(Widget* widget, const char* text) {
    if (auto* button = dynamic_cast<Button*>(widget)) widget = button->content();
    auto* label = dynamic_cast<Label*>(widget);
    require(label != nullptr, LOTUI_INVALID_ARGUMENT, "Widget has no text");
    label->setText(stringArgument(text));
}

uint32_t dialogResult(DialogResult result) noexcept {
    switch (result) {
    case DialogResult::Accepted: return LOTUI_DIALOG_ACCEPTED;
    case DialogResult::Cancelled: return LOTUI_DIALOG_CANCELLED;
    case DialogResult::Dismissed: return LOTUI_DIALOG_DISMISSED;
    }
    return LOTUI_DIALOG_DISMISSED;
}

} // namespace

struct LotUIWindow {
    LotUIWindow(std::string title, int32_t width, int32_t height,
        const std::filesystem::path& font)
        : platform(createHostedWindowsPlatformBackend()),
          native(platform->createWindow({std::move(title), width, height, true,
              420, 300})),
          renderer(*native),
          text(std::make_shared<FreetypeTextEngine>(renderer,
              std::vector<FontSource>{{"sans-serif", font}})),
          tree(createRoot()) {}

    WindowReservation reservation;
    const std::thread::id owner{std::this_thread::get_id()};
    std::unique_ptr<PlatformBackend> platform;
    std::unique_ptr<PlatformWindow> native;
    VulkanRenderer renderer;
    std::shared_ptr<FreetypeTextEngine> text;
    WidgetTree tree;
    std::optional<declarative::LoadedUi> loaded;
    std::unordered_map<std::string, uint32_t> namedEvents;
    std::unordered_map<uint32_t, Widget*> widgets;
    std::deque<LotUIEvent> events;
    std::vector<PaintCommand> commands;
    bool shown{false};
    bool closed{false};

    WidgetTree& activeTree() noexcept { return loaded ? loaded->tree() : tree; }

    DialogHost& dialog() noexcept {
        return static_cast<DialogHost&>(activeTree().root());
    }

    void loadLayout(const std::filesystem::path& path) {
        require(!shown && widgets.empty() && !loaded, LOTUI_INVALID_STATE,
            "Load LotML before showing an empty window");
        require(path.is_absolute(), LOTUI_INVALID_ARGUMENT, "Expected an absolute LotML path");
        declarative::LoadOptions options;
        options.textEngine = text;
        for (const auto& [name, id] : namedEvents) {
            options.events.emplace(name, [this, id] {
                events.push_back({LOTUI_EVENT_LOTML, id, 0});
            });
        }
        loaded.emplace(declarative::LotmlLoader{}.loadFile(path, std::move(options), dialogRoot));
    }

    std::unique_ptr<Label> makeLabel(const char* value, float fontSize = 16.0F) {
        TextStyle style;
        style.fontSize = fontSize;
        return std::make_unique<Label>(text, stringArgument(value), style);
    }

    std::unique_ptr<Button> makeButton(const char* value, Button::ClickHandler clicked) {
        auto caption = makeLabel(value);
        caption->setHorizontalAlignment(HorizontalTextAlignment::Center);
        caption->setVerticalAlignment(VerticalTextAlignment::Center);
        ButtonStyle style;
        style.normal = colorFromSrgb(0x3D4045);
        style.hovered = colorFromSrgb(0x4C5057);
        style.pressed = colorFromSrgb(0x303238);
        style.focusRing = colorFromSrgb(0x8EB8E5);
        style.cornerRadius = 5.0F;
        style.contentPadding = EdgeInsets::symmetric(14.0F, 5.0F);
        return std::make_unique<Button>(std::move(caption), Size{100.0F, 36.0F},
            std::move(clicked), style);
    }

    Widget& widget(uint32_t id) const {
        const auto found = widgets.find(id);
        require(found != widgets.end(), LOTUI_INVALID_ARGUMENT, "Unknown widget ID");
        return *found->second;
    }

    void add(uint32_t parentId, uint32_t id, std::unique_ptr<Widget> child) {
        require(!loaded, LOTUI_INVALID_STATE, "The window uses a LotML layout");
        require(id != 0, LOTUI_INVALID_ARGUMENT, "Widget ID must be nonzero");
        auto* parent = dynamic_cast<LinearLayout*>(
            parentId == 0 ? dialog().content() : &widget(parentId));
        require(parent != nullptr, LOTUI_INVALID_ARGUMENT,
            "Parent must be a row or column");
        const auto [position, inserted] = widgets.try_emplace(id, child.get());
        require(inserted, LOTUI_INVALID_ARGUMENT, "Duplicate widget ID");
        try {
            parent->addChild(std::move(child));
        } catch (...) {
            widgets.erase(position);
            throw;
        }
    }

    void close() {
        if (closed) return;
        events.push_back({LOTUI_EVENT_WINDOW_CLOSED, 0, 0});
        closed = true;
    }

    void dispatch(const PlatformEvent& event) {
        auto& eventTree = activeTree();
        const Point position{event.x, event.y};
        WidgetPointerUpdate update;
        switch (event.type) {
        case PlatformEventType::CloseRequested:
            close();
            return;
        case PlatformEventType::Resized:
        case PlatformEventType::DpiChanged:
            layout();
            return;
        case PlatformEventType::KeyPressed:
            eventTree.keyPressed(event.key, event.modifiers, event.repeat);
            return;
        case PlatformEventType::KeyReleased:
            eventTree.keyReleased(event.key, event.modifiers);
            return;
        case PlatformEventType::TextInput:
            eventTree.textInput({TextInputEventType::Commit, event.text,
                event.selectionStart, event.selectionLength});
            return;
        case PlatformEventType::TextComposition:
            eventTree.textInput({TextInputEventType::Composition, event.text,
                event.selectionStart, event.selectionLength});
            return;
        case PlatformEventType::TextCompositionEnd:
            eventTree.textInput({TextInputEventType::CompositionEnd});
            return;
        case PlatformEventType::MouseWheel:
            eventTree.scroll(position, {event.scrollX, event.scrollY}, event.scrollMode);
            return;
        case PlatformEventType::MouseMoved:
            update = eventTree.pointerMoved(position, event.modifiers);
            break;
        case PlatformEventType::MouseButtonPressed:
            update = eventTree.pointerPressed(position, event.button, event.modifiers);
            break;
        case PlatformEventType::MouseButtonReleased:
            update = eventTree.pointerReleased(position, event.button, event.modifiers);
            break;
        case PlatformEventType::FocusLost:
            eventTree.cancelKeyboard();
            native->setTextInputState({});
            [[fallthrough]];
        case PlatformEventType::PointerCaptureLost:
            update = eventTree.cancelPointer();
            break;
        default:
            return;
        }
        if (update.captureStarted && !native->setPointerCapture(true))
            eventTree.cancelPointer();
        if (update.captureEnded) native->setPointerCapture(false);
    }

    void layout() {
        const auto metrics = native->metrics();
        const float scale = metrics.dpiScale > 0.0F ? metrics.dpiScale : 1.0F;
        activeTree().layout({0.0F, 0.0F, static_cast<float>(metrics.framebufferWidth) / scale,
            static_cast<float>(metrics.framebufferHeight) / scale});
    }

    void step() {
        if (closed) return;
        require(shown, LOTUI_INVALID_STATE, "Show the window before stepping it");
        layout();
        PlatformEvent event;
        const auto pending = events.size();
        // Return after an application event so the caller can react before more
        // native input reaches the widget tree.
        while (events.size() == pending && native->pollEvent(event)) dispatch(event);

        const auto metrics = native->metrics();
        if (!closed && metrics.framebufferWidth > 0 && metrics.framebufferHeight > 0) {
            if (metrics.focused) native->setTextInputState(activeTree().textInputState());
            commands.clear();
            activeTree().paint(commands);
            renderer.drawFrame(commands);
        }
    }

    void showDialog(uint32_t id, const char* title, const char* message,
        const char* acceptText, const char* cancelText) {
        require(id != 0, LOTUI_INVALID_ARGUMENT, "Dialog ID must be nonzero");
        require(!dialog().hasModal(), LOTUI_INVALID_STATE, "A dialog is already open");

        auto content = std::make_unique<Column>();
        content->setOptions(layoutOptions(14.0F, 0.0F));
        content->addChild(makeLabel(message));
        auto actions = std::make_unique<Row>();
        auto options = layoutOptions(8.0F, 0.0F);
        options.mainAxisAlignment = MainAxisAlignment::End;
        actions->setOptions(options);
        actions->addChild(makeButton(acceptText, [this] { dialog().acceptModal(); }));
        actions->addChild(makeButton(cancelText, [this] { dialog().cancelModal(); }));
        content->addChild(std::move(actions));

        DialogStyle style;
        style.background = colorFromSrgb(0x23272E);
        style.titleDivider = colorFromSrgb(0x3B414A);
        style.cornerRadius = 8.0F;
        auto modal = std::make_unique<Dialog>(
            std::move(content), Size{420.0F, 210.0F}, style);
        modal->setTitle(makeLabel(title, 19.0F));
        dialog().showModal(std::move(modal), [this, id](DialogResult result) {
            events.push_back({LOTUI_EVENT_DIALOG_CLOSED, id, dialogResult(result)});
        });
    }
};

namespace {

LotUIWindow& checkedWindow(LotUIWindow* window) {
    require(window != nullptr, LOTUI_INVALID_ARGUMENT, "Expected a window handle");
    require(window->owner == std::this_thread::get_id(),
        LOTUI_WRONG_THREAD, "Use the window on its creating thread");
    return *window;
}

template<class Operation>
LotUIStatus editWindow(LotUIWindow* window, Operation operation) noexcept {
    return invoke([&] {
        auto& current = checkedWindow(window);
        require(!current.closed, LOTUI_INVALID_STATE, "The window is closed");
        operation(current);
        return LOTUI_OK;
    });
}

} // namespace

uint32_t LOTUI_C_CALL lotui_abi_version() { return LOTUI_C_ABI_VERSION; }
const char* LOTUI_C_CALL lotui_last_error() { return errorText.data(); }

LotUIStatus LOTUI_C_CALL lotui_window_create(const char* title, int32_t width,
    int32_t height, const char* fontPath, LotUIWindow** output) {
    return invoke([&] {
        require(output != nullptr, LOTUI_INVALID_ARGUMENT, "Expected an output handle");
        *output = nullptr;
        require(width > 0 && height > 0 && width <= 16384 && height <= 16384,
            LOTUI_INVALID_ARGUMENT, "Window dimensions must be within 1 to 16384");
        const auto font = std::filesystem::u8path(stringArgument(fontPath));
        require(font.is_absolute() && std::filesystem::is_regular_file(font),
            LOTUI_INVALID_ARGUMENT, "Expected the absolute path of an existing font");
        *output = std::make_unique<LotUIWindow>(
            stringArgument(title), width, height, font).release();
        return LOTUI_OK;
    });
}

LotUIStatus LOTUI_C_CALL lotui_window_show(LotUIWindow* window) {
    return editWindow(window, [](LotUIWindow& current) {
        if (current.shown) return;
        current.native->show();
        current.shown = true;
    });
}

LotUIStatus LOTUI_C_CALL lotui_window_step(LotUIWindow* window) {
    return invoke([&] {
        checkedWindow(window).step();
        return LOTUI_OK;
    });
}

LotUIStatus LOTUI_C_CALL lotui_window_poll_event(LotUIWindow* window, LotUIEvent* output) {
    return invoke([&] {
        require(output != nullptr, LOTUI_INVALID_ARGUMENT, "Expected an output event");
        *output = {};
        auto& events = checkedWindow(window).events;
        if (events.empty()) return LOTUI_NO_EVENT;
        *output = events.front();
        events.pop_front();
        return LOTUI_OK;
    });
}

LotUIStatus LOTUI_C_CALL lotui_window_close(LotUIWindow* window) {
    return invoke([&] {
        checkedWindow(window).close();
        return LOTUI_OK;
    });
}

LotUIStatus LOTUI_C_CALL lotui_window_destroy(LotUIWindow* window) {
    return invoke([&] {
        std::unique_ptr<LotUIWindow> owner(&checkedWindow(window));
        return LOTUI_OK;
    });
}

LotUIStatus LOTUI_C_CALL lotui_layout_add(LotUIWindow* window, uint32_t parent,
    uint32_t id, uint32_t orientation) {
    return editWindow(window, [&](LotUIWindow& current) {
        std::unique_ptr<LinearLayout> layout;
        switch (orientation) {
        case LOTUI_LAYOUT_ROW: layout = std::make_unique<Row>(); break;
        case LOTUI_LAYOUT_COLUMN: layout = std::make_unique<Column>(); break;
        default: throw ApiError(LOTUI_INVALID_ARGUMENT, "Unknown layout orientation");
        }
        layout->setOptions(layoutOptions(8.0F, 0.0F));
        current.add(parent, id, std::move(layout));
    });
}

LotUIStatus LOTUI_C_CALL lotui_label_add(LotUIWindow* window, uint32_t parent,
    uint32_t id, const char* text) {
    return editWindow(window, [&](LotUIWindow& current) {
        current.add(parent, id, current.makeLabel(text));
    });
}

LotUIStatus LOTUI_C_CALL lotui_button_add(LotUIWindow* window, uint32_t parent,
    uint32_t id, const char* text) {
    return editWindow(window, [&](LotUIWindow& current) {
        current.add(parent, id, current.makeButton(text, [&current, id] {
            current.events.push_back({LOTUI_EVENT_BUTTON_CLICKED, id, 0});
        }));
    });
}

LotUIStatus LOTUI_C_CALL lotui_widget_set_text(
    LotUIWindow* window, uint32_t id, const char* text) {
    return editWindow(window, [&](LotUIWindow& current) {
        setWidgetText(&current.widget(id), text);
    });
}

LotUIStatus LOTUI_C_CALL lotui_button_set_enabled(
    LotUIWindow* window, uint32_t id, uint32_t enabled) {
    return editWindow(window, [&](LotUIWindow& current) {
        auto* button = dynamic_cast<Button*>(&current.widget(id));
        require(button != nullptr, LOTUI_INVALID_ARGUMENT, "Expected a button ID");
        button->setEnabled(enabled != 0);
    });
}

LotUIStatus LOTUI_C_CALL lotui_dialog_show(LotUIWindow* window, uint32_t id,
    const char* title, const char* message, const char* acceptText, const char* cancelText) {
    return editWindow(window, [&](LotUIWindow& current) {
        current.showDialog(id, title, message, acceptText, cancelText);
    });
}

LotUIStatus LOTUI_C_CALL lotui_dialog_close(LotUIWindow* window) {
    return editWindow(window, [](LotUIWindow& current) { current.dialog().dismissModal(); });
}

LotUIStatus LOTUI_C_CALL lotui_lotml_bind_event(
    LotUIWindow* window, const char* name, uint32_t id) {
    return editWindow(window, [&](LotUIWindow& current) {
        require(!current.shown && !current.loaded, LOTUI_INVALID_STATE,
            "Register events before loading LotML");
        const char* key = stringArgument(name);
        require(*key != '\0' && id != 0, LOTUI_INVALID_ARGUMENT,
            "Expected an event name and nonzero ID");
        const auto inserted = current.namedEvents.try_emplace(key, id).second;
        require(inserted, LOTUI_INVALID_ARGUMENT, "LotML event already registered");
    });
}

LotUIStatus LOTUI_C_CALL lotui_lotml_load(LotUIWindow* window, const char* path) {
    return editWindow(window, [&](LotUIWindow& current) {
        current.loadLayout(std::filesystem::u8path(stringArgument(path)));
    });
}

LotUIStatus LOTUI_C_CALL lotui_lotml_set_text(
    LotUIWindow* window, const char* id, const char* text) {
    return editWindow(window, [&](LotUIWindow& current) {
        require(current.loaded.has_value(), LOTUI_INVALID_STATE, "Load a LotML layout first");
        auto* widget = current.loaded->find(stringArgument(id));
        require(widget != nullptr, LOTUI_INVALID_ARGUMENT, "Unknown LotML widget ID");
        setWidgetText(widget, text);
    });
}
