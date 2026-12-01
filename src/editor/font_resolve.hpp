#pragma once

#include <stdlib.h>
#include <string.h>

#ifdef _WIN32

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <wchar.h>

static inline char *wide_to_utf8(const wchar_t *src) {
    int len = WideCharToMultiByte(
        CP_UTF8, 0, src, -1, NULL, 0, NULL, NULL
    );

    if (!len)
        return NULL;

    char *result = (char*)malloc(len);
    if (!result)
        return NULL;

    WideCharToMultiByte(
        CP_UTF8, 0, src, -1, result, len, NULL, NULL
    );

    return result;
}

static inline char *get_default_font_path(void) {
    NONCLIENTMETRICSW metrics = {0};
    metrics.cbSize = sizeof(metrics);

    if (!SystemParametersInfoW(
        SPI_GETNONCLIENTMETRICS,
        sizeof(metrics),
        &metrics,
        0
    ))
        return NULL;

    const wchar_t *family = metrics.lfMessageFont.lfFaceName;
    size_t family_len = wcslen(family);

    HKEY key;
    if (RegOpenKeyExW(
        HKEY_LOCAL_MACHINE,
        L"SOFTWARE\\Microsoft\\Windows NT\\CurrentVersion\\Fonts",
        0,
        KEY_READ,
        &key
    ) != ERROR_SUCCESS)
        return NULL;

    wchar_t value_name[512];
    wchar_t filename[512];

    DWORD index = 0;
    char *result = NULL;

    for (;;) {
        DWORD name_len = 512;
        DWORD data_len = sizeof(filename);
        DWORD type = 0;

        LONG status = RegEnumValueW(
            key, index++, value_name, &name_len,
            NULL, &type, (BYTE *)filename, &data_len
        );

        if (status != ERROR_SUCCESS)
            break;

        if (type != REG_SZ && type != REG_EXPAND_SZ)
            continue;

        // Match the exact family name, not bold/italic variants.
        if (_wcsnicmp(value_name, family, family_len) != 0)
            continue;

        if (value_name[family_len] != L' ' &&
            value_name[family_len] != L'(')
            continue;

        wchar_t path[MAX_PATH * 2];

        if (wcschr(filename, L'\\')) {
            wcscpy_s(path, MAX_PATH * 2, filename);
        } else {
            wchar_t windows_dir[MAX_PATH];

            GetWindowsDirectoryW(windows_dir, MAX_PATH);

            swprintf_s(
                path, MAX_PATH * 2,
                L"%ls\\Fonts\\%ls",
                windows_dir, filename
            );
        }

        result = wide_to_utf8(path);
        if (result)
            break;
    }

    RegCloseKey(key);
    return result;
}

#else

#include <fontconfig/fontconfig.h>

static inline char *get_default_font_path(void) {
    if (!FcInit())
        return NULL;

    FcPattern *pattern = FcPatternCreate();

    FcPatternAddString(
        pattern,
        FC_FAMILY,
        (const FcChar8 *)"sans-serif"
    );

    FcConfigSubstitute(NULL, pattern, FcMatchPattern);
    FcDefaultSubstitute(pattern);

    FcResult status;
    FcPattern *match = FcFontMatch(NULL, pattern, &status);

    char *result = NULL;
    FcChar8 *file = NULL;

    if (match &&
        FcPatternGetString(match, FC_FILE, 0, &file) == FcResultMatch)
    {
        result = strdup((const char *)file);
    }

    if (match)
        FcPatternDestroy(match);

    FcPatternDestroy(pattern);

    return result;
}

#endif

