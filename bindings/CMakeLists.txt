if(NOT WIN32 OR NOT MSVC OR
   NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID STREQUAL "x64")
    message(FATAL_ERROR "LotUI language bindings currently target Windows x64 with MSVC")
endif()
if(NOT TARGET lotui_vulkan OR NOT TARGET lotui_text_freetype OR NOT TARGET lotui_declarative)
    message(FATAL_ERROR "LotGUI language bindings require Vulkan, FreeType/HarfBuzz and LotML")
endif()
foreach(_dependency IN ITEMS "${_lotui_freetype_target}" "${_lotui_harfbuzz_target}" "${_lotui_tinyxml2_target}")
    get_target_property(_dependency_type "${_dependency}" TYPE)
    if(NOT _dependency_type STREQUAL "STATIC_LIBRARY")
        message(FATAL_ERROR
            "LanguageBindings requires static text and XML dependencies. Configure with LOTUI_BUILD_DESKTOP_SDK=ON.")
    endif()
endforeach()
if(NOT EXISTS "${LOTUI_EXAMPLE_FONT_FILE}")
    message(FATAL_ERROR "Set LOTUI_EXAMPLE_FONT_FILE to the Noto Sans KR font")
endif()

add_library(lotui_c SHARED lotui_c.cpp)
target_compile_definitions(lotui_c PRIVATE LOTUI_C_BUILD)
target_compile_options(lotui_c PRIVATE /W4 /permissive- /utf-8)
target_link_libraries(lotui_c PRIVATE lotui_vulkan lotui_text_freetype lotui_widgets lotui_declarative)
target_include_directories(lotui_c PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}>
    $<INSTALL_INTERFACE:include>)

install(TARGETS lotui_c
    RUNTIME DESTINATION bin COMPONENT LanguageBindings)
install(FILES lotui_c.h DESTINATION include COMPONENT LanguageBindings)
install(FILES "${LOTUI_EXAMPLE_FONT_FILE}"
    DESTINATION resources/fonts RENAME NotoSansKR-Regular.ttf
    COMPONENT LanguageBindings)
install(FILES "${PROJECT_SOURCE_DIR}/LICENSE" "${PROJECT_SOURCE_DIR}/THIRD_PARTY_NOTICES.md"
    DESTINATION legal COMPONENT LanguageBindings)
install(DIRECTORY "${PROJECT_SOURCE_DIR}/licenses/"
    DESTINATION legal/licenses COMPONENT LanguageBindings)
install(DIRECTORY "${PROJECT_SOURCE_DIR}/examples/language_bindings/"
    DESTINATION examples/language_bindings COMPONENT LanguageBindings
    PATTERN "__pycache__" EXCLUDE
    PATTERN "bin" EXCLUDE
    PATTERN "obj" EXCLUDE)
