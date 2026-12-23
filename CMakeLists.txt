cmake_minimum_required(VERSION 3.20)

project(LotUI VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

option(LOTUI_BUILD_EXAMPLES "Build LotUI examples" ON)
option(LOTUI_BUILD_LANGUAGE_BINDINGS "Build the Windows DLL for C# and Python" OFF)
option(LOTUI_BUILD_VULKAN_RENDERER "Build the Vulkan renderer" ON)
option(LOTUI_STAGE_3DENGINE_SDK
    "Install the embedded LotUI SDK into the sibling 3dEngine checkout on build" OFF)
option(LOTUI_BUILD_FREETYPE_TEXT "Build the FreeType/HarfBuzz text engine" ON)
option(LOTUI_BUILD_DECLARATIVE_UI "Build the LotML declarative UI module" ON)
if(EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../LotGUI_Sample/CMakeLists.txt")
    set(_lotui_stage_sample_default ON)
else()
    set(_lotui_stage_sample_default OFF)
endif()
option(LOTUI_BUILD_DESKTOP_SDK
    "Build an installable static SDK for the separate LotGUI_Sample project"
    ${_lotui_stage_sample_default})
option(LOTUI_STAGE_SAMPLE_SDK
    "Stage the desktop SDK into the sibling LotGUI_Sample checkout on build"
    ${_lotui_stage_sample_default})
option(LOTUI_FETCH_TEXT_DEPENDENCIES
    "Download pinned text dependencies when local packages are unavailable" ON)
option(LOTUI_FETCH_DECLARATIVE_DEPENDENCIES
    "Download pinned declarative UI dependencies when unavailable" ON)
set(LOTUI_EXAMPLE_FONT_FILE
    "${CMAKE_CURRENT_SOURCE_DIR}/../imgui/misc/fonts/NotoSansKR-Regular.ttf"
    CACHE FILEPATH "Font copied beside examples and text integration tests")

include(CTest)
include(FetchContent)

function(lotui_copy_legal_notices target)
    add_custom_command(TARGET ${target} POST_BUILD
        COMMAND "${CMAKE_COMMAND}" -E make_directory
            "$<TARGET_FILE_DIR:${target}>/legal"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
            "$<TARGET_FILE_DIR:${target}>/legal/LICENSE"
        COMMAND "${CMAKE_COMMAND}" -E copy_if_different
            "${CMAKE_CURRENT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
            "$<TARGET_FILE_DIR:${target}>/legal/THIRD_PARTY_NOTICES.md"
        COMMAND "${CMAKE_COMMAND}" -E copy_directory
            "${CMAKE_CURRENT_SOURCE_DIR}/licenses"
            "$<TARGET_FILE_DIR:${target}>/legal/licenses"
        VERBATIM)
endfunction()

add_library(lotui_core STATIC
    core/focus_manager.cpp
    core/layout.cpp
    core/pointer_router.cpp
    core/widget.cpp
    core/widget_tree.cpp
)
add_library(LotUI::Core ALIAS lotui_core)
target_include_directories(lotui_core PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

if(MSVC)
    target_compile_options(lotui_core PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(lotui_core PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(lotui_text STATIC
    text/text_layout.cpp
)
add_library(LotUI::Text ALIAS lotui_text)
target_link_libraries(lotui_text PUBLIC lotui_core)
target_include_directories(lotui_text PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

if(MSVC)
    target_compile_options(lotui_text PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(lotui_text PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(LOTUI_BUILD_FREETYPE_TEXT)
    include(FetchContent)

    set(LOTUI_FREETYPE_SOURCE_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/../FreeType"
        CACHE PATH "Optional FreeType source directory")
    set(LOTUI_HARFBUZZ_SOURCE_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/../HarfBuzz"
        CACHE PATH "Optional HarfBuzz source directory")

    # DesktopSDK bundles static dependencies, so system packages (often
    # shared, e.g. Homebrew) are skipped in favor of the pinned sources.
    if(NOT LOTUI_BUILD_DESKTOP_SDK)
        find_package(Freetype 2.14 QUIET)
        find_package(harfbuzz 14 CONFIG QUIET)
    endif()

    if(TARGET Freetype::Freetype)
        set(_lotui_freetype_target Freetype::Freetype)
    elseif(TARGET freetype)
        set(_lotui_freetype_target freetype)
    endif()

    if(NOT _lotui_freetype_target)
        set(FT_DISABLE_ZLIB TRUE CACHE BOOL "" FORCE)
        set(FT_DISABLE_BZIP2 TRUE CACHE BOOL "" FORCE)
        set(FT_DISABLE_PNG TRUE CACHE BOOL "" FORCE)
        set(FT_DISABLE_HARFBUZZ TRUE CACHE BOOL "" FORCE)
        set(FT_DISABLE_BROTLI TRUE CACHE BOOL "" FORCE)

        if(EXISTS "${LOTUI_FREETYPE_SOURCE_DIR}/CMakeLists.txt")
            add_subdirectory(
                "${LOTUI_FREETYPE_SOURCE_DIR}"
                "${CMAKE_CURRENT_BINARY_DIR}/_deps/freetype-build"
                EXCLUDE_FROM_ALL)
        elseif(LOTUI_FETCH_TEXT_DEPENDENCIES)
            FetchContent_Declare(lotui_freetype
                GIT_REPOSITORY https://github.com/freetype/freetype.git
                GIT_TAG VER-2-14-3
                GIT_SHALLOW TRUE)
            FetchContent_MakeAvailable(lotui_freetype)
        else()
            message(FATAL_ERROR
                "FreeType was not found. Set LOTUI_FREETYPE_SOURCE_DIR or enable LOTUI_FETCH_TEXT_DEPENDENCIES.")
        endif()
        set(_lotui_freetype_target freetype)
    endif()

    if(TARGET harfbuzz::harfbuzz)
        set(_lotui_harfbuzz_target harfbuzz::harfbuzz)
    elseif(TARGET harfbuzz)
        set(_lotui_harfbuzz_target harfbuzz)
    endif()

    if(NOT _lotui_harfbuzz_target)
        set(HB_HAVE_FREETYPE ON CACHE BOOL "" FORCE)
        set(HB_BUILD_UTILS OFF CACHE BOOL "" FORCE)
        set(HB_BUILD_SUBSET OFF CACHE BOOL "" FORCE)
        set(HB_BUILD_RASTER OFF CACHE BOOL "" FORCE)
        set(HB_BUILD_VECTOR OFF CACHE BOOL "" FORCE)
        set(HB_BUILD_GPU OFF CACHE BOOL "" FORCE)
        set(HB_HAVE_GLIB OFF CACHE BOOL "" FORCE)
        set(HB_HAVE_GOBJECT OFF CACHE BOOL "" FORCE)
        set(HB_HAVE_ICU OFF CACHE BOOL "" FORCE)
        set(HB_HAVE_GRAPHITE2 OFF CACHE BOOL "" FORCE)
        set(HB_HAVE_CORETEXT OFF CACHE BOOL "" FORCE)

        if(EXISTS "${LOTUI_HARFBUZZ_SOURCE_DIR}/CMakeLists.txt")
            add_subdirectory(
                "${LOTUI_HARFBUZZ_SOURCE_DIR}"
                "${CMAKE_CURRENT_BINARY_DIR}/_deps/harfbuzz-build"
                EXCLUDE_FROM_ALL)
        elseif(LOTUI_FETCH_TEXT_DEPENDENCIES)
            FetchContent_Declare(lotui_harfbuzz
                GIT_REPOSITORY https://github.com/harfbuzz/harfbuzz.git
                GIT_TAG 14.2.1
                GIT_SHALLOW TRUE)
            FetchContent_MakeAvailable(lotui_harfbuzz)
        else()
            message(FATAL_ERROR
                "HarfBuzz was not found. Set LOTUI_HARFBUZZ_SOURCE_DIR or enable LOTUI_FETCH_TEXT_DEPENDENCIES.")
        endif()
        set(_lotui_harfbuzz_target harfbuzz)
    endif()

    add_library(lotui_text_dependencies INTERFACE)
    add_library(LotUI::TextDependencies ALIAS lotui_text_dependencies)
    target_link_libraries(lotui_text_dependencies INTERFACE
        ${_lotui_freetype_target} ${_lotui_harfbuzz_target})

    add_library(lotui_text_freetype STATIC
        text/freetype/freetype_text_engine.cpp
    )
    add_library(LotUI::TextFreeType ALIAS lotui_text_freetype)
    target_link_libraries(lotui_text_freetype
        PUBLIC lotui_text lotui_renderer
        PRIVATE
            $<BUILD_INTERFACE:${_lotui_freetype_target}>
            $<BUILD_INTERFACE:${_lotui_harfbuzz_target}>
            $<INSTALL_INTERFACE:LotUI::FreeTypeBinary>
            $<INSTALL_INTERFACE:LotUI::HarfBuzzBinary>)
    target_include_directories(lotui_text_freetype PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>)

    if(MSVC)
        target_compile_options(lotui_text_freetype PRIVATE
            /W4 /permissive- /utf-8)
    else()
        target_compile_options(lotui_text_freetype PRIVATE
            -Wall -Wextra -Wpedantic)
    endif()
endif()

add_library(lotui_widgets STATIC
    widgets/box.cpp
    widgets/button.cpp
    widgets/checkbox.cpp
    widgets/code_editor.cpp
    widgets/color_editor.cpp
    widgets/combo_box.cpp
    widgets/conversation_list.cpp
    widgets/disclosure_panel.cpp
    widgets/document_tab_view.cpp
    widgets/dialog.cpp
    widgets/dock_workspace.cpp
    widgets/graph_canvas.cpp
    widgets/inline_text_editor.cpp
    widgets/label.cpp
    widgets/list_control.cpp
    widgets/linear_layout.cpp
    widgets/lookup_box.cpp
    widgets/menu_bar.cpp
    widgets/numeric_input.cpp
    widgets/popup.cpp
    widgets/plot_view.cpp
    widgets/property_field.cpp
    widgets/radio_group.cpp
    widgets/ribbon.cpp
    widgets/single_child_widget.cpp
    widgets/slider.cpp
    widgets/text_field.cpp
    widgets/timeline_view.cpp
    widgets/tree_view.cpp
)
add_library(LotUI::Widgets ALIAS lotui_widgets)
target_link_libraries(lotui_widgets PUBLIC lotui_core lotui_text)
target_include_directories(lotui_widgets PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

if(MSVC)
    target_compile_options(lotui_widgets PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(lotui_widgets PRIVATE -Wall -Wextra -Wpedantic)
endif()

add_library(lotui_renderer STATIC
    renderer/paint_batch.cpp
    renderer/texture.cpp
)
add_library(LotUI::Renderer ALIAS lotui_renderer)
target_link_libraries(lotui_renderer PUBLIC lotui_core)
target_include_directories(lotui_renderer PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

if(MSVC)
    target_compile_options(lotui_renderer PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(lotui_renderer PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(LOTUI_BUILD_DECLARATIVE_UI)
    set(LOTUI_TINYXML2_SOURCE_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/../tinyxml2"
        CACHE PATH "Optional TinyXML-2 source directory")

    if(NOT LOTUI_BUILD_DESKTOP_SDK)
        find_package(tinyxml2 11 CONFIG QUIET)
    endif()
    if(TARGET tinyxml2::tinyxml2)
        set(_lotui_tinyxml2_target tinyxml2::tinyxml2)
    elseif(TARGET tinyxml2)
        set(_lotui_tinyxml2_target tinyxml2)
    endif()

    if(NOT _lotui_tinyxml2_target)
        set(tinyxml2_BUILD_TESTING OFF CACHE BOOL "" FORCE)
        set(tinyxml2_INSTALL_PKGCONFIG OFF CACHE BOOL "" FORCE)
        if(EXISTS "${LOTUI_TINYXML2_SOURCE_DIR}/CMakeLists.txt")
            add_subdirectory(
                "${LOTUI_TINYXML2_SOURCE_DIR}"
                "${CMAKE_CURRENT_BINARY_DIR}/_deps/tinyxml2-build"
                EXCLUDE_FROM_ALL)
        elseif(LOTUI_FETCH_DECLARATIVE_DEPENDENCIES)
            FetchContent_Declare(lotui_tinyxml2
                GIT_REPOSITORY https://github.com/leethomason/tinyxml2.git
                GIT_TAG 11.0.0
                GIT_SHALLOW TRUE)
            FetchContent_MakeAvailable(lotui_tinyxml2)
        else()
            message(FATAL_ERROR
                "TinyXML-2 was not found. Set LOTUI_TINYXML2_SOURCE_DIR or enable LOTUI_FETCH_DECLARATIVE_DEPENDENCIES.")
        endif()
        set(_lotui_tinyxml2_target tinyxml2::tinyxml2)
    endif()

    add_library(lotui_declarative STATIC
        declarative/lotml.cpp
    )
    add_library(LotUI::Declarative ALIAS lotui_declarative)
    target_link_libraries(lotui_declarative
        PUBLIC lotui_widgets
        PRIVATE
            $<BUILD_INTERFACE:${_lotui_tinyxml2_target}>
            $<INSTALL_INTERFACE:LotUI::TinyXmlBinary>)
    target_include_directories(lotui_declarative PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
        $<INSTALL_INTERFACE:include>)

    if(MSVC)
        target_compile_options(lotui_declarative PRIVATE
            /W4 /permissive- /utf-8)
    else()
        target_compile_options(lotui_declarative PRIVATE
            -Wall -Wextra -Wpedantic)
    endif()
endif()

add_library(lotui_platform STATIC)
add_library(LotUI::Platform ALIAS lotui_platform)
target_link_libraries(lotui_platform PUBLIC lotui_core)
target_include_directories(lotui_platform PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>
)

if(MSVC)
    target_compile_options(lotui_platform PRIVATE /W4 /permissive- /utf-8)
else()
    target_compile_options(lotui_platform PRIVATE -Wall -Wextra -Wpedantic)
endif()

if(WIN32)
    target_sources(lotui_platform PRIVATE
        platform/windows/windows_platform.cpp
        platform/windows/windows_runtime_paths.cpp
    )
    target_compile_definitions(lotui_platform PRIVATE
        UNICODE
        _UNICODE
        WIN32_LEAN_AND_MEAN
        NOMINMAX
        _WIN32_WINNT=0x0A00
    )
    target_link_libraries(lotui_platform PRIVATE user32 imm32)
elseif(APPLE)
    enable_language(OBJCXX)
    target_sources(lotui_platform PRIVATE
        platform/macos/macos_platform.mm
        platform/macos/macos_runtime_paths.cpp
    )
    set_source_files_properties(
        platform/macos/macos_platform.mm
        PROPERTIES COMPILE_FLAGS "-fobjc-arc"
    )
    target_link_libraries(lotui_platform PRIVATE
        "-framework Cocoa"
        "-framework QuartzCore"
    )
elseif(UNIX)
    find_package(X11 REQUIRED)
    target_sources(lotui_platform PRIVATE
        platform/linux/linux_x11_platform.cpp
        platform/linux/linux_runtime_paths.cpp
    )
    target_include_directories(lotui_platform PRIVATE ${X11_INCLUDE_DIR})
    target_link_libraries(lotui_platform PRIVATE X11::X11)
else()
    message(FATAL_ERROR "LotUI currently supports Windows, macOS, and Linux")
endif()

if(LOTUI_BUILD_VULKAN_RENDERER)
    if(WIN32)
        set(_lotui_default_vulkan_sdk
            "${CMAKE_CURRENT_SOURCE_DIR}/../VulkanSdk/Win")
    elseif(APPLE)
        set(_lotui_default_vulkan_sdk
            "${CMAKE_CURRENT_SOURCE_DIR}/../VulkanSdk/Apple")
    else()
        set(_lotui_default_vulkan_sdk
            "${CMAKE_CURRENT_SOURCE_DIR}/../VulkanSdk/Linux")
    endif()

    set(LOTUI_VULKAN_SDK_ROOT "${_lotui_default_vulkan_sdk}"
        CACHE PATH "Vulkan SDK root used by LotUI")

    find_path(LOTUI_VULKAN_INCLUDE_DIR
        NAMES vulkan/vulkan.h
        HINTS
            "${LOTUI_VULKAN_SDK_ROOT}/Include"
            "${LOTUI_VULKAN_SDK_ROOT}/include"
    )

    if(WIN32)
        find_library(LOTUI_VULKAN_LIBRARY
            NAMES vulkan-1
            HINTS "${LOTUI_VULKAN_SDK_ROOT}/Lib")
    elseif(APPLE)
        # Prefer the Vulkan loader; frameworks are searched first by default,
        # which would otherwise pick the static MoltenVK.xcframework.
        set(_lotui_saved_find_framework "${CMAKE_FIND_FRAMEWORK}")
        set(CMAKE_FIND_FRAMEWORK LAST)
        find_library(LOTUI_VULKAN_LIBRARY
            NAMES vulkan MoltenVK
            HINTS
                "${LOTUI_VULKAN_SDK_ROOT}/lib"
                "${LOTUI_VULKAN_SDK_ROOT}/macOS/lib"
                "${LOTUI_VULKAN_SDK_ROOT}/MoltenVK/dylib/macOS")
        set(CMAKE_FIND_FRAMEWORK "${_lotui_saved_find_framework}")
    else()
        find_library(LOTUI_VULKAN_LIBRARY
            NAMES vulkan
            HINTS
                "${LOTUI_VULKAN_SDK_ROOT}/lib"
                "${LOTUI_VULKAN_SDK_ROOT}/Lib")
    endif()

    if(NOT LOTUI_VULKAN_INCLUDE_DIR OR NOT LOTUI_VULKAN_LIBRARY)
        message(FATAL_ERROR
            "Vulkan SDK not found. Set LOTUI_VULKAN_SDK_ROOT to a valid SDK root.")
    endif()

    set(Vulkan_INCLUDE_DIR "${LOTUI_VULKAN_INCLUDE_DIR}")
    set(Vulkan_LIBRARY "${LOTUI_VULKAN_LIBRARY}")
    find_package(Vulkan REQUIRED)

    find_program(LOTUI_GLSLANG_VALIDATOR
        NAMES glslangValidator glslangValidator.exe
        HINTS
            "${LOTUI_VULKAN_SDK_ROOT}/Bin"
            "${LOTUI_VULKAN_SDK_ROOT}/bin"
    )

    if(NOT LOTUI_GLSLANG_VALIDATOR)
        message(FATAL_ERROR
            "glslangValidator not found. Set LOTUI_VULKAN_SDK_ROOT to a Vulkan SDK containing shader tools.")
    endif()

    set(_lotui_generated_directory
        "${CMAKE_CURRENT_BINARY_DIR}/generated/lotui")
    set(_lotui_rectangle_vertex_spv
        "${_lotui_generated_directory}/rectangle.vert.spv")
    set(_lotui_rectangle_fragment_spv
        "${_lotui_generated_directory}/rectangle.frag.spv")
    set(_lotui_rectangle_vertex_header
        "${_lotui_generated_directory}/rectangle_vertex_spirv.h")
    set(_lotui_rectangle_fragment_header
        "${_lotui_generated_directory}/rectangle_fragment_spirv.h")

    add_custom_command(
        OUTPUT "${_lotui_rectangle_vertex_header}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_lotui_generated_directory}"
        COMMAND "${LOTUI_GLSLANG_VALIDATOR}" -V
            "${CMAKE_CURRENT_SOURCE_DIR}/renderer/vulkan/shaders/rectangle.vert"
            -o "${_lotui_rectangle_vertex_spv}"
        COMMAND "${CMAKE_COMMAND}"
            -DINPUT=${_lotui_rectangle_vertex_spv}
            -DOUTPUT=${_lotui_rectangle_vertex_header}
            -DVARIABLE=rectangleVertexSpirv
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedSpirv.cmake"
        DEPENDS
            renderer/vulkan/shaders/rectangle.vert
            cmake/EmbedSpirv.cmake
        VERBATIM
    )

    add_custom_command(
        OUTPUT "${_lotui_rectangle_fragment_header}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_lotui_generated_directory}"
        COMMAND "${LOTUI_GLSLANG_VALIDATOR}" -V
            "${CMAKE_CURRENT_SOURCE_DIR}/renderer/vulkan/shaders/rectangle.frag"
            -o "${_lotui_rectangle_fragment_spv}"
        COMMAND "${CMAKE_COMMAND}"
            -DINPUT=${_lotui_rectangle_fragment_spv}
            -DOUTPUT=${_lotui_rectangle_fragment_header}
            -DVARIABLE=rectangleFragmentSpirv
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedSpirv.cmake"
        DEPENDS
            renderer/vulkan/shaders/rectangle.frag
            cmake/EmbedSpirv.cmake
        VERBATIM
    )

    # The same fragment shader writing a second blend color (subpixel text).
    set(_lotui_rectangle_dual_fragment_spv
        "${_lotui_generated_directory}/rectangle_dual.frag.spv")
    set(_lotui_rectangle_dual_fragment_header
        "${_lotui_generated_directory}/rectangle_dual_fragment_spirv.h")
    add_custom_command(
        OUTPUT "${_lotui_rectangle_dual_fragment_header}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_lotui_generated_directory}"
        COMMAND "${LOTUI_GLSLANG_VALIDATOR}" -V -DLOTUI_DUAL_SOURCE=1
            "${CMAKE_CURRENT_SOURCE_DIR}/renderer/vulkan/shaders/rectangle.frag"
            -o "${_lotui_rectangle_dual_fragment_spv}"
        COMMAND "${CMAKE_COMMAND}"
            -DINPUT=${_lotui_rectangle_dual_fragment_spv}
            -DOUTPUT=${_lotui_rectangle_dual_fragment_header}
            -DVARIABLE=rectangleDualFragmentSpirv
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedSpirv.cmake"
        DEPENDS
            renderer/vulkan/shaders/rectangle.frag
            cmake/EmbedSpirv.cmake
        VERBATIM
    )

    add_library(lotui_vulkan STATIC
        renderer/vulkan/vulkan_renderer.cpp
        "${_lotui_rectangle_vertex_header}"
        "${_lotui_rectangle_fragment_header}"
        "${_lotui_rectangle_dual_fragment_header}"
    )
    add_library(LotUI::Vulkan ALIAS lotui_vulkan)
    target_include_directories(lotui_vulkan
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
            $<INSTALL_INTERFACE:include>
        PRIVATE
            "${LOTUI_VULKAN_INCLUDE_DIR}"
            "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(lotui_vulkan
        PUBLIC lotui_platform
        PRIVATE lotui_renderer Vulkan::Vulkan)

    set(_lotui_solid_vertex_spv
        "${_lotui_generated_directory}/rectangle_solid.vert.spv")
    set(_lotui_solid_fragment_spv
        "${_lotui_generated_directory}/rectangle_solid.frag.spv")
    set(_lotui_solid_vertex_header
        "${_lotui_generated_directory}/rectangle_solid_vertex_spirv.h")
    set(_lotui_solid_fragment_header
        "${_lotui_generated_directory}/rectangle_solid_fragment_spirv.h")
    add_custom_command(
        OUTPUT "${_lotui_solid_vertex_header}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_lotui_generated_directory}"
        COMMAND "${LOTUI_GLSLANG_VALIDATOR}" -V
            "${CMAKE_CURRENT_SOURCE_DIR}/renderer/vulkan/shaders/rectangle_solid.vert"
            -o "${_lotui_solid_vertex_spv}"
        COMMAND "${CMAKE_COMMAND}"
            -DINPUT=${_lotui_solid_vertex_spv}
            -DOUTPUT=${_lotui_solid_vertex_header}
            -DVARIABLE=rectangleSolidVertexSpirv
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedSpirv.cmake"
        DEPENDS renderer/vulkan/shaders/rectangle_solid.vert cmake/EmbedSpirv.cmake
        VERBATIM)
    add_custom_command(
        OUTPUT "${_lotui_solid_fragment_header}"
        COMMAND "${CMAKE_COMMAND}" -E make_directory "${_lotui_generated_directory}"
        COMMAND "${LOTUI_GLSLANG_VALIDATOR}" -V
            "${CMAKE_CURRENT_SOURCE_DIR}/renderer/vulkan/shaders/rectangle_solid.frag"
            -o "${_lotui_solid_fragment_spv}"
        COMMAND "${CMAKE_COMMAND}"
            -DINPUT=${_lotui_solid_fragment_spv}
            -DOUTPUT=${_lotui_solid_fragment_header}
            -DVARIABLE=rectangleSolidFragmentSpirv
            -P "${CMAKE_CURRENT_SOURCE_DIR}/cmake/EmbedSpirv.cmake"
        DEPENDS renderer/vulkan/shaders/rectangle_solid.frag cmake/EmbedSpirv.cmake
        VERBATIM)
    add_library(lotui_vulkan_embedded STATIC
        renderer/vulkan/vulkan_embedded_renderer.cpp
        "${_lotui_rectangle_vertex_header}"
        "${_lotui_rectangle_fragment_header}"
        "${_lotui_rectangle_dual_fragment_header}")
    add_library(LotUI::VulkanEmbedded ALIAS lotui_vulkan_embedded)
    target_include_directories(lotui_vulkan_embedded
        PUBLIC
            $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
            $<INSTALL_INTERFACE:include>
        PRIVATE "${CMAKE_CURRENT_BINARY_DIR}/generated")
    target_link_libraries(lotui_vulkan_embedded
        PUBLIC lotui_renderer Vulkan::Vulkan)
    if(MSVC)
        target_compile_options(lotui_vulkan_embedded PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(lotui_vulkan_embedded PRIVATE -Wall -Wextra -Wpedantic)
    endif()

    if(WIN32)
        target_sources(lotui_vulkan PRIVATE
            renderer/vulkan/windows/vulkan_surface_win32.cpp)
        target_compile_definitions(lotui_vulkan PRIVATE
            WIN32_LEAN_AND_MEAN NOMINMAX VK_USE_PLATFORM_WIN32_KHR)
    elseif(APPLE)
        target_sources(lotui_vulkan PRIVATE
            renderer/vulkan/macos/vulkan_surface_macos.mm)
        target_compile_definitions(lotui_vulkan PRIVATE
            VK_USE_PLATFORM_METAL_EXT)
        target_link_libraries(lotui_vulkan PRIVATE
            "-framework Cocoa"
            "-framework QuartzCore"
            "-framework Metal"
            "-framework IOKit"
            "-framework CoreVideo")
    else()
        target_sources(lotui_vulkan PRIVATE
            renderer/vulkan/linux/vulkan_surface_x11.cpp)
        target_compile_definitions(lotui_vulkan PRIVATE
            VK_USE_PLATFORM_XLIB_KHR)
        target_include_directories(lotui_vulkan PRIVATE ${X11_INCLUDE_DIR})
        target_link_libraries(lotui_vulkan PRIVATE X11::X11)
    endif()

    if(MSVC)
        target_compile_options(lotui_vulkan PRIVATE /W4 /permissive- /utf-8)
    else()
        target_compile_options(lotui_vulkan PRIVATE -Wall -Wextra -Wpedantic)
    endif()
endif()

if(BUILD_TESTING)
    if(WIN32)
        add_executable(window_minimum_tests tests/window_minimum_tests.cpp)
        target_link_libraries(window_minimum_tests PRIVATE lotui_platform)
        target_compile_definitions(window_minimum_tests PRIVATE
            _WIN32_WINNT=0x0A00)
        if(MSVC)
            target_compile_options(window_minimum_tests PRIVATE
                /W4 /permissive- /utf-8)
        endif()
        add_test(NAME window_minimum_tests COMMAND window_minimum_tests)
    endif()

    add_executable(paint_batch_tests
        tests/paint_batch_tests.cpp
    )
    target_link_libraries(paint_batch_tests PRIVATE lotui_renderer)
    add_test(NAME paint_batch_tests COMMAND paint_batch_tests)

    add_executable(pointer_router_tests
        tests/pointer_router_tests.cpp
    )
    target_link_libraries(pointer_router_tests PRIVATE lotui_core)
    add_test(NAME pointer_router_tests COMMAND pointer_router_tests)

    add_executable(layout_tests
        tests/layout_tests.cpp
    )
    target_link_libraries(layout_tests PRIVATE lotui_core)
    add_test(NAME layout_tests COMMAND layout_tests)

    add_executable(focus_manager_tests
        tests/focus_manager_tests.cpp
    )
    target_link_libraries(focus_manager_tests PRIVATE lotui_core)
    add_test(NAME focus_manager_tests COMMAND focus_manager_tests)

    add_executable(widget_tree_tests
        tests/widget_tree_tests.cpp
    )
    target_link_libraries(widget_tree_tests PRIVATE lotui_widgets)
    add_test(NAME widget_tree_tests COMMAND widget_tree_tests)

    add_executable(text_widget_tests
        tests/text_widget_tests.cpp
    )
    target_link_libraries(text_widget_tests PRIVATE lotui_widgets)
    add_test(NAME text_widget_tests COMMAND text_widget_tests)

    add_executable(form_widget_tests
        tests/form_widget_tests.cpp
    )
    target_link_libraries(form_widget_tests PRIVATE lotui_widgets)
    add_test(NAME form_widget_tests COMMAND form_widget_tests)

    add_executable(slider_tests tests/slider_tests.cpp)
    target_link_libraries(slider_tests PRIVATE lotui_widgets)
    add_test(NAME slider_tests COMMAND slider_tests)

    add_executable(color_editor_tests tests/color_editor_tests.cpp)
    target_link_libraries(color_editor_tests PRIVATE lotui_widgets)
    add_test(NAME color_editor_tests COMMAND color_editor_tests)
    add_executable(plot_view_tests tests/plot_view_tests.cpp)
    target_link_libraries(plot_view_tests PRIVATE lotui_widgets)
    add_test(NAME plot_view_tests COMMAND plot_view_tests)
    add_executable(graph_canvas_tests tests/graph_canvas_tests.cpp)
    target_link_libraries(graph_canvas_tests PRIVATE lotui_widgets)
    add_test(NAME graph_canvas_tests COMMAND graph_canvas_tests)
    add_executable(timeline_view_tests tests/timeline_view_tests.cpp)
    target_link_libraries(timeline_view_tests PRIVATE lotui_widgets)
    add_test(NAME timeline_view_tests COMMAND timeline_view_tests)

    add_executable(text_field_tests
        tests/text_field_tests.cpp
    )
    target_link_libraries(text_field_tests PRIVATE lotui_widgets)
    add_test(NAME text_field_tests COMMAND text_field_tests)

    add_executable(code_editor_tests tests/code_editor_tests.cpp)
    target_link_libraries(code_editor_tests PRIVATE lotui_widgets)
    if(MSVC)
        target_compile_options(code_editor_tests PRIVATE /utf-8)
    endif()
    add_test(NAME code_editor_tests COMMAND code_editor_tests)

    add_executable(disclosure_panel_tests
        tests/disclosure_panel_tests.cpp
    )
    target_link_libraries(disclosure_panel_tests PRIVATE lotui_widgets)
    add_test(NAME disclosure_panel_tests COMMAND disclosure_panel_tests)

    add_executable(radio_group_tests tests/radio_group_tests.cpp)
    target_link_libraries(radio_group_tests PRIVATE lotui_widgets)
    add_test(NAME radio_group_tests COMMAND radio_group_tests)

    add_executable(tree_view_tests tests/tree_view_tests.cpp)
    target_link_libraries(tree_view_tests PRIVATE lotui_widgets)
    add_test(NAME tree_view_tests COMMAND tree_view_tests)

    add_executable(conversation_list_tests tests/conversation_list_tests.cpp)
    target_link_libraries(conversation_list_tests PRIVATE lotui_widgets)
    if(MSVC)
        target_compile_options(conversation_list_tests PRIVATE /utf-8)
    endif()
    add_test(NAME conversation_list_tests COMMAND conversation_list_tests)

    add_executable(ribbon_tests
        tests/ribbon_tests.cpp
    )
    target_link_libraries(ribbon_tests PRIVATE lotui_widgets)
    add_test(NAME ribbon_tests COMMAND ribbon_tests)

    add_executable(document_tab_view_tests
        tests/document_tab_view_tests.cpp
    )
    target_link_libraries(document_tab_view_tests PRIVATE lotui_widgets)
    add_test(NAME document_tab_view_tests COMMAND document_tab_view_tests)

    add_executable(menu_bar_tests
        tests/menu_bar_tests.cpp
    )
    target_link_libraries(menu_bar_tests PRIVATE lotui_widgets)
    add_test(NAME menu_bar_tests COMMAND menu_bar_tests)

    add_executable(list_control_tests
        tests/list_control_tests.cpp
    )
    target_link_libraries(list_control_tests PRIVATE lotui_widgets)
    add_test(NAME list_control_tests COMMAND list_control_tests)

    add_executable(combo_box_tests
        tests/combo_box_tests.cpp
    )
    target_link_libraries(combo_box_tests PRIVATE lotui_widgets)
    add_test(NAME combo_box_tests COMMAND combo_box_tests)

    add_executable(lookup_box_tests
        tests/lookup_box_tests.cpp
    )
    target_link_libraries(lookup_box_tests PRIVATE lotui_widgets)
    add_test(NAME lookup_box_tests COMMAND lookup_box_tests)

    add_executable(inline_text_editor_tests
        tests/inline_text_editor_tests.cpp
    )
    target_link_libraries(inline_text_editor_tests PRIVATE lotui_widgets)
    add_test(NAME inline_text_editor_tests COMMAND inline_text_editor_tests)

    add_executable(dialog_tests
        tests/dialog_tests.cpp
    )
    target_link_libraries(dialog_tests PRIVATE lotui_widgets)
    add_test(NAME dialog_tests COMMAND dialog_tests)

    add_executable(dock_workspace_tests tests/dock_workspace_tests.cpp)
    target_link_libraries(dock_workspace_tests PRIVATE lotui_widgets)
    add_test(NAME dock_workspace_tests COMMAND dock_workspace_tests)

    add_executable(texture_tests
        tests/texture_tests.cpp
    )
    target_link_libraries(texture_tests PRIVATE lotui_renderer lotui_widgets)
    add_test(NAME texture_tests COMMAND texture_tests)

    if(LOTUI_BUILD_VULKAN_RENDERER)
        add_executable(embedded_texture_tests tests/embedded_texture_tests.cpp)
        target_link_libraries(embedded_texture_tests PRIVATE lotui_vulkan_embedded)
        add_test(NAME embedded_texture_tests COMMAND embedded_texture_tests)
    endif()

    if(LOTUI_BUILD_DECLARATIVE_UI)
        add_executable(lotml_tests
            tests/lotml_tests.cpp
        )
        target_link_libraries(lotml_tests PRIVATE lotui_declarative)
        add_test(NAME lotml_tests COMMAND lotml_tests)
    endif()

    if(LOTUI_BUILD_FREETYPE_TEXT AND EXISTS "${LOTUI_EXAMPLE_FONT_FILE}")
        add_executable(freetype_text_tests
            tests/freetype_text_tests.cpp
        )
        target_link_libraries(freetype_text_tests PRIVATE
            lotui_text_freetype)
        add_custom_command(TARGET freetype_text_tests POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:freetype_text_tests>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:freetype_text_tests>/resources/fonts/NotoSansKR-Regular.ttf"
            VERBATIM)
        add_test(NAME freetype_text_tests COMMAND freetype_text_tests)
    endif()

    if(MSVC)
        target_compile_options(paint_batch_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(pointer_router_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(layout_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(focus_manager_tests PRIVATE
            /W4 /permissive- /utf-8)
        target_compile_options(widget_tree_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(text_widget_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(form_widget_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(slider_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(color_editor_tests PRIVATE
            /W4 /permissive- /utf-8)
        target_compile_options(plot_view_tests PRIVATE
            /W4 /permissive- /utf-8)
        target_compile_options(text_field_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(ribbon_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(document_tab_view_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(menu_bar_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(list_control_tests PRIVATE
            /W4 /permissive- /utf-8)
        target_compile_options(combo_box_tests PRIVATE
            /W4 /permissive- /utf-8)
        target_compile_options(lookup_box_tests PRIVATE
            /W4 /permissive- /utf-8)
        target_compile_options(inline_text_editor_tests PRIVATE
            /W4 /permissive- /utf-8)
        target_compile_options(dialog_tests PRIVATE /W4 /permissive- /utf-8)
        target_compile_options(texture_tests PRIVATE /W4 /permissive- /utf-8)
        if(TARGET lotml_tests)
            target_compile_options(lotml_tests PRIVATE
                /W4 /permissive- /utf-8)
        endif()
        if(TARGET freetype_text_tests)
            target_compile_options(freetype_text_tests PRIVATE
                /W4 /permissive- /utf-8)
        endif()
    else()
        target_compile_options(paint_batch_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(pointer_router_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(layout_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(focus_manager_tests PRIVATE
            -Wall -Wextra -Wpedantic)
        target_compile_options(widget_tree_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(text_widget_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(form_widget_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(slider_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(color_editor_tests PRIVATE
            -Wall -Wextra -Wpedantic)
        target_compile_options(plot_view_tests PRIVATE
            -Wall -Wextra -Wpedantic)
        target_compile_options(text_field_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(ribbon_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(document_tab_view_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(menu_bar_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(list_control_tests PRIVATE
            -Wall -Wextra -Wpedantic)
        target_compile_options(combo_box_tests PRIVATE
            -Wall -Wextra -Wpedantic)
        target_compile_options(lookup_box_tests PRIVATE
            -Wall -Wextra -Wpedantic)
        target_compile_options(inline_text_editor_tests PRIVATE
            -Wall -Wextra -Wpedantic)
        target_compile_options(dialog_tests PRIVATE -Wall -Wextra -Wpedantic)
        target_compile_options(texture_tests PRIVATE -Wall -Wextra -Wpedantic)
        if(TARGET lotml_tests)
            target_compile_options(lotml_tests PRIVATE
                -Wall -Wextra -Wpedantic)
        endif()
        if(TARGET freetype_text_tests)
            target_compile_options(freetype_text_tests PRIVATE
                -Wall -Wextra -Wpedantic)
        endif()
    endif()
endif()

if(LOTUI_BUILD_LANGUAGE_BINDINGS)
    add_subdirectory(bindings)
endif()

if(LOTUI_BUILD_EXAMPLES)
    add_executable(platform_probe
        examples/platform_probe/demo_ui.cpp
        examples/platform_probe/platform_event_bridge.cpp
        examples/platform_probe/widget_main.cpp
    )
    target_link_libraries(platform_probe PRIVATE lotui_vulkan lotui_widgets)
    lotui_copy_legal_notices(platform_probe)

    if(LOTUI_BUILD_FREETYPE_TEXT AND EXISTS "${LOTUI_EXAMPLE_FONT_FILE}")
        target_link_libraries(platform_probe PRIVATE lotui_text_freetype)
        target_compile_definitions(platform_probe PRIVATE
            LOTUI_HAS_EXAMPLE_TEXT=1)
        add_custom_command(TARGET platform_probe POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:platform_probe>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:platform_probe>/resources/fonts/NotoSansKR-Regular.ttf"
            VERBATIM)

        add_executable(list_control_demo
            examples/list_control_demo/main.cpp
            examples/platform_probe/platform_event_bridge.cpp
        )
        target_link_libraries(list_control_demo PRIVATE
            lotui_vulkan lotui_widgets lotui_text_freetype)
        if(BUILD_TESTING)
            add_test(NAME list_control_demo_state_tests
                COMMAND list_control_demo --self-test)
        endif()
        lotui_copy_legal_notices(list_control_demo)
        add_custom_command(TARGET list_control_demo POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:list_control_demo>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:list_control_demo>/resources/fonts/NotoSansKR-Regular.ttf"
            VERBATIM)

        foreach(_lotui_conversation_target
                conversation_demo conversation_qa_demo)
            add_executable(${_lotui_conversation_target}
                examples/conversation_demo/main.cpp
                examples/platform_probe/platform_event_bridge.cpp)
            target_link_libraries(${_lotui_conversation_target} PRIVATE
                lotui_vulkan lotui_widgets lotui_text_freetype)
            lotui_copy_legal_notices(${_lotui_conversation_target})
            add_custom_command(TARGET ${_lotui_conversation_target} POST_BUILD
                COMMAND "${CMAKE_COMMAND}" -E make_directory
                    "$<TARGET_FILE_DIR:${_lotui_conversation_target}>/resources/fonts"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${LOTUI_EXAMPLE_FONT_FILE}"
                    "$<TARGET_FILE_DIR:${_lotui_conversation_target}>/resources/fonts/NotoSansKR-Regular.ttf"
                VERBATIM)
            install(TARGETS ${_lotui_conversation_target}
                RUNTIME DESTINATION bin COMPONENT Examples)
        endforeach()
        target_compile_definitions(conversation_qa_demo PRIVATE
            LOTUI_CONVERSATION_QA_DEMO=1)

        add_executable(color_editor_demo
            examples/color_editor_demo/main.cpp
            examples/platform_probe/platform_event_bridge.cpp)
        target_link_libraries(color_editor_demo PRIVATE
            lotui_vulkan lotui_widgets lotui_text_freetype)
        lotui_copy_legal_notices(color_editor_demo)
        add_custom_command(TARGET color_editor_demo POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:color_editor_demo>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:color_editor_demo>/resources/fonts/NotoSansKR-Regular.ttf"
            VERBATIM)
        install(TARGETS color_editor_demo
            RUNTIME DESTINATION bin COMPONENT Examples)

        add_executable(cad_inspector_demo
            examples/cad_inspector_demo/main.cpp
            examples/platform_probe/platform_event_bridge.cpp)
        target_link_libraries(cad_inspector_demo PRIVATE
            lotui_vulkan lotui_widgets lotui_text_freetype)
        lotui_copy_legal_notices(cad_inspector_demo)
        add_custom_command(TARGET cad_inspector_demo POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:cad_inspector_demo>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:cad_inspector_demo>/resources/fonts/NotoSansKR-Regular.ttf"
            VERBATIM)
        install(TARGETS cad_inspector_demo
            RUNTIME DESTINATION bin COMPONENT Examples)
        if(BUILD_TESTING)
            add_test(NAME cad_inspector_demo_state_tests
                COMMAND cad_inspector_demo --self-test)
        endif()

        add_executable(code_editor_demo
            examples/code_editor_demo/main.cpp
            examples/platform_probe/platform_event_bridge.cpp)
        target_link_libraries(code_editor_demo PRIVATE
            lotui_vulkan lotui_widgets lotui_text_freetype)
        lotui_copy_legal_notices(code_editor_demo)
        add_custom_command(TARGET code_editor_demo POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:code_editor_demo>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:code_editor_demo>/resources/fonts/NotoSansKR-Regular.ttf"
            VERBATIM)
        install(TARGETS code_editor_demo
            RUNTIME DESTINATION bin COMPONENT Examples)
        if(BUILD_TESTING)
            add_test(NAME code_editor_demo_state_tests
                COMMAND code_editor_demo --self-test)
        endif()

        add_executable(plot_view_demo
            examples/plot_view_demo/main.cpp
            examples/platform_probe/platform_event_bridge.cpp)
        target_link_libraries(plot_view_demo PRIVATE
            lotui_vulkan lotui_widgets lotui_text_freetype)
        lotui_copy_legal_notices(plot_view_demo)
        add_custom_command(TARGET plot_view_demo POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:plot_view_demo>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:plot_view_demo>/resources/fonts/NotoSansKR-Regular.ttf"
            VERBATIM)
        install(TARGETS plot_view_demo
            RUNTIME DESTINATION bin COMPONENT Examples)

        add_executable(dashboard_demo
            examples/dashboard_demo/main.cpp
            examples/platform_probe/platform_event_bridge.cpp)
        target_link_libraries(dashboard_demo PRIVATE
            lotui_vulkan lotui_widgets lotui_text_freetype)
        if(MSVC)
            target_compile_options(dashboard_demo PRIVATE /W4 /permissive- /utf-8)
        else()
            target_compile_options(dashboard_demo PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        lotui_copy_legal_notices(dashboard_demo)
        add_custom_command(TARGET dashboard_demo POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:dashboard_demo>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:dashboard_demo>/resources/fonts/NotoSansKR-Regular.ttf"
            VERBATIM)
        install(TARGETS dashboard_demo RUNTIME DESTINATION bin COMPONENT Examples)

        add_executable(hardware_monitor_demo
            examples/hardware_monitor_demo/main.cpp
            examples/platform_probe/platform_event_bridge.cpp)
        target_link_libraries(hardware_monitor_demo PRIVATE
            lotui_vulkan lotui_widgets lotui_text_freetype)
        include(examples/hardware_monitor_demo/sensors.cmake)
        lotui_add_hardware_sensor_sources(hardware_monitor_demo)
        if(MSVC)
            target_compile_options(hardware_monitor_demo PRIVATE /W4 /permissive- /utf-8)
        else()
            target_compile_options(hardware_monitor_demo PRIVATE -Wall -Wextra -Wpedantic)
        endif()
        lotui_copy_legal_notices(hardware_monitor_demo)
        add_custom_command(TARGET hardware_monitor_demo POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:hardware_monitor_demo>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:hardware_monitor_demo>/resources/fonts/NotoSansKR-Regular.ttf"
            VERBATIM)
        install(TARGETS hardware_monitor_demo RUNTIME DESTINATION bin COMPONENT Examples)

        if(LOTUI_BUILD_DECLARATIVE_UI)
            add_executable(lotml_preview
                examples/lotml_preview/main.cpp
                examples/platform_probe/platform_event_bridge.cpp)
            add_executable(lotml_dialog_demo
                examples/lotml_dialog_demo/main.cpp
                examples/platform_probe/platform_event_bridge.cpp)
            foreach(_example lotml_preview lotml_dialog_demo)
                target_link_libraries(${_example} PRIVATE
                    lotui_declarative lotui_vulkan lotui_widgets lotui_text_freetype)
                if(MINGW)
                    target_link_options(${_example} PRIVATE -municode)
                elseif(MSVC)
                    target_compile_options(${_example} PRIVATE /utf-8)
                endif()
                lotui_copy_legal_notices(${_example})
                add_custom_command(TARGET ${_example} POST_BUILD
                    COMMAND "${CMAKE_COMMAND}" -E make_directory
                        "$<TARGET_FILE_DIR:${_example}>/resources/fonts"
                    COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                        "${LOTUI_EXAMPLE_FONT_FILE}"
                        "$<TARGET_FILE_DIR:${_example}>/resources/fonts/NotoSansKR-Regular.ttf"
                    VERBATIM)
                install(TARGETS ${_example} RUNTIME DESTINATION bin COMPONENT Examples)
            endforeach()
            add_custom_target(lotml_dialog_demo_layout
                COMMAND "${CMAKE_COMMAND}" -E make_directory
                    "$<TARGET_FILE_DIR:lotml_dialog_demo>/resources/layouts"
                COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                    "${CMAKE_CURRENT_SOURCE_DIR}/examples/lotml_dialog_demo/dialog-event.lotml"
                    "$<TARGET_FILE_DIR:lotml_dialog_demo>/resources/layouts/dialog-event.lotml"
                VERBATIM)
            add_dependencies(lotml_dialog_demo lotml_dialog_demo_layout)
            install(FILES examples/lotml_dialog_demo/dialog-event.lotml
                DESTINATION bin/resources/layouts COMPONENT Examples)
        endif()

        add_executable(graph_canvas_demo
            examples/graph_canvas_demo/main.cpp
            examples/platform_probe/platform_event_bridge.cpp)
        target_link_libraries(graph_canvas_demo PRIVATE
            lotui_vulkan lotui_widgets lotui_text_freetype)
        lotui_copy_legal_notices(graph_canvas_demo)
        add_custom_command(TARGET graph_canvas_demo POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:graph_canvas_demo>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:graph_canvas_demo>/resources/fonts/NotoSansKR-Regular.ttf"
            VERBATIM)
        install(TARGETS graph_canvas_demo
            RUNTIME DESTINATION bin COMPONENT Examples)

        add_executable(timeline_view_demo
            examples/timeline_view_demo/main.cpp
            examples/platform_probe/platform_event_bridge.cpp)
        target_link_libraries(timeline_view_demo PRIVATE
            lotui_vulkan lotui_widgets lotui_text_freetype)
        lotui_copy_legal_notices(timeline_view_demo)
        add_custom_command(TARGET timeline_view_demo POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:timeline_view_demo>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:timeline_view_demo>/resources/fonts/NotoSansKR-Regular.ttf"
            VERBATIM)
        install(TARGETS timeline_view_demo
            RUNTIME DESTINATION bin COMPONENT Examples)

        if(WIN32)
            set(_lotui_demo_plugin_loader
                examples/ribbon_demo/plugin_loader_win32.cpp)
        else()
            set(_lotui_demo_plugin_loader
                examples/ribbon_demo/plugin_loader_posix.cpp)
        endif()
        add_library(ribbon_demo_plugin MODULE
            examples/ribbon_demo/plugin_module.cpp)
        target_include_directories(ribbon_demo_plugin PRIVATE
            "${CMAKE_CURRENT_SOURCE_DIR}")

        add_executable(ribbon_demo
            examples/ribbon_demo/main.cpp
            examples/ribbon_demo/plugin_tab.cpp
            examples/ribbon_demo/tga_image.cpp
            ${_lotui_demo_plugin_loader}
            examples/platform_probe/platform_event_bridge.cpp
        )
        target_link_libraries(ribbon_demo PRIVATE
            lotui_vulkan lotui_widgets lotui_text_freetype
            ${CMAKE_DL_LIBS})
        target_compile_definitions(ribbon_demo PRIVATE
            LOTUI_DEMO_PLUGIN_NAME="$<TARGET_FILE_NAME:ribbon_demo_plugin>")
        add_dependencies(ribbon_demo ribbon_demo_plugin)
        lotui_copy_legal_notices(ribbon_demo)
        add_custom_command(TARGET ribbon_demo POST_BUILD
            COMMAND "${CMAKE_COMMAND}" -E make_directory
                "$<TARGET_FILE_DIR:ribbon_demo>/resources/fonts"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${LOTUI_EXAMPLE_FONT_FILE}"
                "$<TARGET_FILE_DIR:ribbon_demo>/resources/fonts/NotoSansKR-Regular.ttf"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/examples/ribbon_demo/resources/fonts/lucide-subset.ttf"
                "$<TARGET_FILE_DIR:ribbon_demo>/resources/fonts/lucide-subset.ttf"
            COMMAND "${CMAKE_COMMAND}" -E copy_directory
                "${CMAKE_CURRENT_SOURCE_DIR}/examples/ribbon_demo/resources/icons"
                "$<TARGET_FILE_DIR:ribbon_demo>/resources/icons"
            COMMAND "${CMAKE_COMMAND}" -E copy_if_different
                "${CMAKE_CURRENT_SOURCE_DIR}/examples/ribbon_demo/resources/LUCIDE-LICENSE.txt"
                "$<TARGET_FILE_DIR:ribbon_demo>/legal/licenses/LUCIDE-LICENSE.txt"
            VERBATIM)
        install(TARGETS ribbon_demo
            RUNTIME DESTINATION bin COMPONENT Examples)
        install(TARGETS ribbon_demo_plugin
            LIBRARY DESTINATION bin COMPONENT Examples)
        install(FILES "${LOTUI_EXAMPLE_FONT_FILE}"
            DESTINATION bin/resources/fonts
            RENAME NotoSansKR-Regular.ttf COMPONENT Examples)
        install(FILES examples/ribbon_demo/resources/fonts/lucide-subset.ttf
            DESTINATION bin/resources/fonts COMPONENT Examples)
        install(DIRECTORY examples/ribbon_demo/resources/icons/
            DESTINATION bin/resources/icons COMPONENT Examples)
        install(FILES LICENSE THIRD_PARTY_NOTICES.md
            DESTINATION bin/legal COMPONENT Examples)
        install(FILES examples/ribbon_demo/resources/LUCIDE-LICENSE.txt
            DESTINATION bin/legal/licenses COMPONENT Examples)
        install(FILES examples/ribbon_demo/README.md
            DESTINATION . RENAME README.md COMPONENT Examples)
        install(DIRECTORY licenses/
            DESTINATION bin/legal/licenses COMPONENT Examples)
    endif()

    if(MSVC)
        target_compile_options(platform_probe PRIVATE /W4 /permissive- /utf-8)
        if(TARGET graph_canvas_demo)
            target_compile_options(graph_canvas_demo PRIVATE
                /W4 /permissive- /utf-8)
        endif()
        target_compile_options(timeline_view_demo PRIVATE /W4 /permissive- /utf-8)
        if(TARGET list_control_demo)
            target_compile_options(list_control_demo PRIVATE
                /W4 /permissive- /utf-8)
        endif()
        if(TARGET conversation_demo)
            target_compile_options(conversation_demo PRIVATE
                /W4 /permissive- /utf-8)
            target_compile_options(conversation_qa_demo PRIVATE
                /W4 /permissive- /utf-8)
            target_compile_options(color_editor_demo PRIVATE
                /W4 /permissive- /utf-8)
            target_compile_options(plot_view_demo PRIVATE
                /W4 /permissive- /utf-8)
        endif()
        if(TARGET ribbon_demo)
            target_compile_options(ribbon_demo PRIVATE
                /W4 /permissive- /utf-8)
            target_compile_options(ribbon_demo_plugin PRIVATE
                /W4 /permissive- /utf-8)
        endif()
        target_compile_options(cad_inspector_demo PRIVATE
            /W4 /permissive- /utf-8)
        target_compile_options(code_editor_demo PRIVATE
            /W4 /permissive- /utf-8)
    else()
        target_compile_options(platform_probe PRIVATE -Wall -Wextra -Wpedantic)
        if(TARGET graph_canvas_demo)
            target_compile_options(graph_canvas_demo PRIVATE
                -Wall -Wextra -Wpedantic)
        endif()
        target_compile_options(timeline_view_demo PRIVATE -Wall -Wextra -Wpedantic)
        if(TARGET list_control_demo)
            target_compile_options(list_control_demo PRIVATE
                -Wall -Wextra -Wpedantic)
        endif()
        if(TARGET conversation_demo)
            target_compile_options(conversation_demo PRIVATE
                -Wall -Wextra -Wpedantic)
            target_compile_options(conversation_qa_demo PRIVATE
                -Wall -Wextra -Wpedantic)
            target_compile_options(color_editor_demo PRIVATE
                -Wall -Wextra -Wpedantic)
            target_compile_options(plot_view_demo PRIVATE
                -Wall -Wextra -Wpedantic)
        endif()
        if(TARGET ribbon_demo)
            target_compile_options(ribbon_demo PRIVATE
                -Wall -Wextra -Wpedantic)
            target_compile_options(ribbon_demo_plugin PRIVATE
                -Wall -Wextra -Wpedantic)
        endif()
    endif()
endif()

if(LOTUI_BUILD_VULKAN_RENDERER)
    include(CMakePackageConfigHelpers)

    set_target_properties(lotui_core PROPERTIES EXPORT_NAME Core)
    set_target_properties(lotui_text PROPERTIES EXPORT_NAME Text)
    set_target_properties(lotui_widgets PROPERTIES EXPORT_NAME Widgets)
    set_target_properties(lotui_renderer PROPERTIES EXPORT_NAME Renderer)
    set_target_properties(lotui_vulkan_embedded PROPERTIES
        EXPORT_NAME VulkanEmbedded)

    install(TARGETS
        lotui_core lotui_text lotui_widgets lotui_renderer
        lotui_vulkan_embedded
        EXPORT LotUITargets
        ARCHIVE DESTINATION "lib/$<CONFIG>"
        COMPONENT SDK
        INCLUDES DESTINATION include)
    foreach(_lotui_header_dir core widgets)
        install(DIRECTORY "${CMAKE_CURRENT_SOURCE_DIR}/${_lotui_header_dir}/"
            DESTINATION "include/${_lotui_header_dir}"
            COMPONENT SDK
            FILES_MATCHING PATTERN "*.h")
    endforeach()
    install(FILES
        text/text_layout.h
        DESTINATION include/text COMPONENT SDK)
    install(FILES
        renderer/paint_batch.h
        renderer/texture.h
        DESTINATION include/renderer COMPONENT SDK)
    install(FILES
        renderer/vulkan/vulkan_embedded_renderer.h
        DESTINATION include/renderer/vulkan COMPONENT SDK)
    install(FILES LICENSE THIRD_PARTY_NOTICES.md
        DESTINATION share/LotUI COMPONENT SDK)
    install(DIRECTORY licenses/
        DESTINATION share/LotUI/licenses COMPONENT SDK)

    set(_lotui_package_dir "lib/cmake/LotUI")
    configure_package_config_file(
        cmake/LotUIConfig.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/LotUIConfig.cmake"
        INSTALL_DESTINATION "${_lotui_package_dir}")
    write_basic_package_version_file(
        "${CMAKE_CURRENT_BINARY_DIR}/LotUIConfigVersion.cmake"
        VERSION "${PROJECT_VERSION}"
        COMPATIBILITY SameMajorVersion)
    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/LotUIConfig.cmake"
        "${CMAKE_CURRENT_BINARY_DIR}/LotUIConfigVersion.cmake"
        DESTINATION "${_lotui_package_dir}" COMPONENT SDK)
    install(EXPORT LotUITargets
        FILE LotUITargets.cmake
        NAMESPACE LotUI::
        DESTINATION "${_lotui_package_dir}" COMPONENT SDK)

    set(LOTUI_SDK_VARIANT
        "${CMAKE_SYSTEM_NAME}-${CMAKE_SYSTEM_PROCESSOR}"
        CACHE STRING "OS and architecture directory for the engine SDK")
    set(LOTUI_3DENGINE_SDK_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/../3dengine/external/LotUI/${LOTUI_SDK_VARIANT}"
        CACHE PATH "Destination for the optional 3dEngine SDK staging target")
    if(LOTUI_STAGE_3DENGINE_SDK)
        if(NOT EXISTS "${CMAKE_CURRENT_SOURCE_DIR}/../3dengine/CMakeLists.txt")
            message(FATAL_ERROR
                "3dEngine checkout not found; set LOTUI_STAGE_3DENGINE_SDK=OFF")
        endif()
        add_custom_target(lotui_stage_3dengine ALL
            COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_CURRENT_BINARY_DIR}"
                --config $<CONFIG> --component SDK
                --prefix "${LOTUI_3DENGINE_SDK_DIR}"
            DEPENDS
                lotui_core lotui_text lotui_widgets lotui_renderer
                lotui_vulkan_embedded
            COMMENT "Staging LotUI SDK in the 3dEngine checkout"
            VERBATIM)
    endif()
endif()

if(LOTUI_STAGE_SAMPLE_SDK AND NOT LOTUI_BUILD_DESKTOP_SDK)
    message(FATAL_ERROR
        "LOTUI_STAGE_SAMPLE_SDK requires LOTUI_BUILD_DESKTOP_SDK=ON")
endif()

if(LOTUI_BUILD_DESKTOP_SDK)
    if(NOT LOTUI_BUILD_VULKAN_RENDERER OR
       NOT LOTUI_BUILD_FREETYPE_TEXT OR
       NOT LOTUI_BUILD_DECLARATIVE_UI)
        message(FATAL_ERROR
            "DesktopSDK requires Vulkan, FreeType text, and Declarative UI")
    endif()

    foreach(_lotui_dependency_target
        ${_lotui_freetype_target}
        ${_lotui_harfbuzz_target}
        ${_lotui_tinyxml2_target})
        get_target_property(_lotui_dependency_type
            ${_lotui_dependency_target} TYPE)
        if(NOT _lotui_dependency_type STREQUAL "STATIC_LIBRARY")
            message(FATAL_ERROR
                "DesktopSDK requires static dependency ${_lotui_dependency_target}; configure LotUI against a static build")
        endif()
    endforeach()

    include(CMakePackageConfigHelpers)
    set_target_properties(lotui_platform PROPERTIES EXPORT_NAME Platform)
    set_target_properties(lotui_vulkan PROPERTIES EXPORT_NAME Vulkan)
    set_target_properties(lotui_text_freetype PROPERTIES
        EXPORT_NAME TextFreeType)
    set_target_properties(lotui_declarative PROPERTIES
        EXPORT_NAME Declarative)

    install(TARGETS
        lotui_core lotui_text lotui_widgets lotui_renderer
        lotui_platform lotui_vulkan lotui_vulkan_embedded
        lotui_text_freetype lotui_declarative
        EXPORT LotUIDesktopTargets
        ARCHIVE DESTINATION "lib/$<CONFIG>"
        COMPONENT DesktopSDK
        INCLUDES DESTINATION include)
    foreach(_lotui_dep_name freetype harfbuzz tinyxml2)
        if(_lotui_dep_name STREQUAL "freetype")
            set(_lotui_dep_target ${_lotui_freetype_target})
        elseif(_lotui_dep_name STREQUAL "harfbuzz")
            set(_lotui_dep_target ${_lotui_harfbuzz_target})
        else()
            set(_lotui_dep_target ${_lotui_tinyxml2_target})
        endif()
        install(FILES "$<TARGET_FILE:${_lotui_dep_target}>"
            DESTINATION "lib/$<CONFIG>"
            RENAME "lotui_dep_${_lotui_dep_name}${CMAKE_STATIC_LIBRARY_SUFFIX}"
            COMPONENT DesktopSDK)
    endforeach()

    if(UNIX AND NOT APPLE)
        set(LOTUI_DESKTOP_HAS_X11 ON)
    else()
        set(LOTUI_DESKTOP_HAS_X11 OFF)
    endif()
    set(LOTUI_DESKTOP_STATIC_SUFFIX "${CMAKE_STATIC_LIBRARY_SUFFIX}")
    configure_package_config_file(
        cmake/LotUIDesktopConfig.cmake.in
        "${CMAKE_CURRENT_BINARY_DIR}/LotUIDesktopConfig.cmake"
        INSTALL_DESTINATION lib/cmake/LotUI)
    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/LotUIDesktopConfig.cmake"
        DESTINATION lib/cmake/LotUI
        RENAME LotUIConfig.cmake COMPONENT DesktopSDK)
    install(FILES
        "${CMAKE_CURRENT_BINARY_DIR}/LotUIConfigVersion.cmake"
        DESTINATION lib/cmake/LotUI COMPONENT DesktopSDK)
    install(EXPORT LotUIDesktopTargets
        FILE LotUITargets.cmake
        NAMESPACE LotUI::
        DESTINATION lib/cmake/LotUI COMPONENT DesktopSDK)

    if(WIN32)
        set(_lotui_sample_os windows)
    elseif(APPLE)
        set(_lotui_sample_os macos)
    else()
        set(_lotui_sample_os linux)
    endif()
    if(APPLE AND CMAKE_OSX_ARCHITECTURES)
        list(LENGTH CMAKE_OSX_ARCHITECTURES _lotui_arch_count)
        if(NOT _lotui_arch_count EQUAL 1)
            message(FATAL_ERROR
                "DesktopSDK requires one macOS architecture per triplet")
        endif()
        set(_lotui_target_processor "${CMAKE_OSX_ARCHITECTURES}")
    else()
        set(_lotui_target_processor "${CMAKE_SYSTEM_PROCESSOR}")
    endif()
    if(_lotui_target_processor MATCHES "^(AMD64|x86_64)$")
        set(_lotui_sample_arch x64)
    elseif(_lotui_target_processor MATCHES "^(ARM64|arm64|aarch64)$")
        set(_lotui_sample_arch arm64)
    else()
        set(_lotui_sample_arch "${_lotui_target_processor}")
    endif()
    if(MSVC)
        set(_lotui_sample_toolchain msvc)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "AppleClang")
        set(_lotui_sample_toolchain clang)
    elseif(CMAKE_CXX_COMPILER_ID STREQUAL "GNU")
        set(_lotui_sample_toolchain gcc)
    else()
        string(TOLOWER "${CMAKE_CXX_COMPILER_ID}"
            _lotui_sample_toolchain)
    endif()
    set(LOTUI_SAMPLE_SDK_TRIPLET
        "${_lotui_sample_os}-${_lotui_sample_arch}-${_lotui_sample_toolchain}"
        CACHE STRING "OS, architecture, and toolchain for the sample SDK")
    set(LOTUI_SAMPLE_REPO_DIR
        "${CMAKE_CURRENT_SOURCE_DIR}/../LotGUI_Sample"
        CACHE PATH "Separate LotGUI_Sample repository")
    if(LOTUI_STAGE_SAMPLE_SDK)
        if(NOT EXISTS "${LOTUI_SAMPLE_REPO_DIR}/CMakeLists.txt")
            message(FATAL_ERROR
                "LotGUI_Sample checkout not found; set LOTUI_SAMPLE_REPO_DIR")
        endif()
        add_custom_target(lotui_stage_sample_sdk ALL
            COMMAND "${CMAKE_COMMAND}" --install "${CMAKE_CURRENT_BINARY_DIR}"
                --config $<CONFIG> --component DesktopSDK
                --prefix "${LOTUI_SAMPLE_REPO_DIR}/sdk/${LOTUI_SAMPLE_SDK_TRIPLET}"
            DEPENDS
                lotui_core lotui_text lotui_widgets lotui_renderer
                lotui_platform lotui_vulkan lotui_vulkan_embedded
                lotui_text_freetype lotui_declarative
            COMMENT "Staging ${LOTUI_SAMPLE_SDK_TRIPLET} DesktopSDK in LotGUI_Sample"
            VERBATIM)
    endif()
endif()
