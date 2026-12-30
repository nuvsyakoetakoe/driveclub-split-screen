// Split Screen additions, 2026-11-26. Copyright (C) 2026 nuvsyakoetakoe.
// SPDX-License-Identifier: GPL-2.0-only
// Keep the port's launcher selection and startup behavior. Its children
// inherit the Vulkan layer for the local game installation.
static bool useSplitUI = false;
#define DC_SPLIT_UI
#define wWinMain OriginalBootstrapMain
#include "../../../upstream/driveclub-042/launcher/setup/Bootstrap.cpp"
#undef wWinMain

static void ConfigureLayer(const std::wstring& addon) {
    // An explicit VK_LAYER_PATH overrides VK_ADD_LAYER_PATH. Keep the current
    // installation first, even if a different copy is in an inherited path.
    const auto* key = Bootstrap::Environment(L"VK_LAYER_PATH").empty()
        ? L"VK_ADD_LAYER_PATH" : L"VK_LAYER_PATH";
    const auto paths = Bootstrap::Environment(key);
    std::wstring search = addon;
    for (size_t start = 0; start < paths.size();) {
        const auto end = paths.find(L';', start);
        const auto path = paths.substr(start, end - start);
        if (!path.empty() && _wcsicmp(path.c_str(), addon.c_str()) != 0) {
            search += L';';
            search += path;
        }
        if (end == std::wstring::npos) break;
        start = end + 1;
    }
    SetEnvironmentVariableW(key, search.c_str());

    auto layers = Bootstrap::Environment(L"VK_INSTANCE_LAYERS");
    if ((L";" + layers + L";").find(L";VK_LAYER_DC_split_screen;") == std::wstring::npos) {
        if (!layers.empty() && layers.back() != L';') layers += L';';
        layers += L"VK_LAYER_DC_split_screen";
        SetEnvironmentVariableW(L"VK_INSTANCE_LAYERS", layers.c_str());
    }
}

static bool ElevatedWithoutLayer(const std::wstring& manifest) {
    // Elevated Vulkan processes ignore user-supplied layer paths. Some users
    // have already registered their manifest manually for this installation.
    HANDLE token = nullptr;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;
    TOKEN_ELEVATION elevation{};
    DWORD size = sizeof(elevation);
    const bool elevated = GetTokenInformation(token, TokenElevation, &elevation, size, &size)
                          && elevation.TokenIsElevated;
    CloseHandle(token);
    if (!elevated) return false;
    DWORD disabled = 0;
    size = sizeof(disabled);
    const auto result = RegGetValueW(HKEY_LOCAL_MACHINE, L"SOFTWARE\\Khronos\\Vulkan\\ExplicitLayers",
                                     manifest.c_str(), RRF_RT_REG_DWORD, nullptr, &disabled, &size);
    return result != ERROR_SUCCESS || disabled != 0;
}

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE prior, PWSTR command, int show) {
    wchar_t file[32768];
    const DWORD length = GetModuleFileNameW(nullptr, file, 32768);
    if (length && length < 32768) {
        std::wstring root(file, length);
        root.resize(root.find_last_of(L"\\/"));
        const auto addon = Bootstrap::Join(root, L"mods\\split-screen");
        const auto manifest = Bootstrap::Join(addon, L"driveclub_split.json");
        if (Bootstrap::File(manifest) && Bootstrap::File(Bootstrap::Join(addon, L"driveclub_split.dll"))) {
            useSplitUI = Bootstrap::File(Bootstrap::Join(root, L"DriveClub.SplitLauncher.exe")) &&
                         Bootstrap::File(Bootstrap::Join(root, L"DriveClub.SplitLauncher.dll")) &&
                         Bootstrap::File(Bootstrap::Join(root, L"DriveClub.SplitLauncher.runtimeconfig.json")) &&
                         Bootstrap::File(Bootstrap::Join(root, L"DriveClub.SplitLauncher.deps.json"));
            SetEnvironmentVariableW(L"DC_NATIVE_ROOT", root.c_str());
            ConfigureLayer(addon);
            if (!Bootstrap::Wine() && !wcsstr(command, L"--check-only") && ElevatedWithoutLayer(manifest)) {
                MessageBoxW(nullptr,
                    L"Vulkan ignores the local Split Screen layer path when running as administrator. "
                    L"Launch DriveClub.exe without administrator privileges to enable Split Screen.",
                    L"DRIVECLUB Split Screen", MB_OK | MB_ICONWARNING);
            }
            for (const auto* key : {L"DC_SPLIT_CAMERA", L"DC_VIEW_VISIBILITY", L"DC_VIEW_STENCIL",
                                    L"DC_SPLIT_MIRRORS", L"DC_SPLIT_TRACK_MAP"}) {
                SetEnvironmentVariableW(key, L"1");
            }
        }
    }
    return OriginalBootstrapMain(instance, prior, command, show);
}
