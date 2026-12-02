# Building the C# and Python preview

Build the Windows x64 MSVC DLL as an opt-in target. The normal static C++ SDK
continues to use the existing install components.

```powershell
cmake -S . -B build-bindings -A x64 -DLOTUI_BUILD_LANGUAGE_BINDINGS=ON -DLOTUI_BUILD_DESKTOP_SDK=ON -DLOTUI_STAGE_SAMPLE_SDK=OFF
cmake --build build-bindings --config Release --target lotui_c
cmake --install build-bindings --config Release --component LanguageBindings --prefix build-bindings/package
```

Set `LOTUI_VULKAN_SDK_ROOT` and `LOTUI_EXAMPLE_FONT_FILE` if the
sibling Vulkan SDK and Noto Sans KR font are at different locations.
The package includes the DLL with LotML support, C header, font, licenses and
both example sources and layouts. See the [sample instructions](../examples/language_bindings/README.md)
for runtime requirements and the API contract.
