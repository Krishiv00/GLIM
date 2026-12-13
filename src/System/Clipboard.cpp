#include "GLIM/System/Clipboard.hpp"

#ifndef _WIN32
#error "GLIM::Clipboard only supports Windows"
#endif

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif

#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <windows.h>

bool gl::Clipboard::CopyString(const std::string& string) {
    // build the data first, so the clipboard is only emptied once there is something to put in it
    const int wideLen = MultiByteToWideChar(CP_UTF8, 0, string.c_str(), -1, nullptr, 0);
    if (wideLen <= 0) return false;

    HGLOBAL hMem = GlobalAlloc(GMEM_MOVEABLE, static_cast<SIZE_T>(wideLen) * sizeof(wchar_t));
    if (!hMem) return false;

    wchar_t* dest = static_cast<wchar_t*>(GlobalLock(hMem));
    if (!dest) {
        GlobalFree(hMem);
        return false;
    }

    MultiByteToWideChar(CP_UTF8, 0, string.c_str(), -1, dest, wideLen);
    GlobalUnlock(hMem);

    if (!OpenClipboard(nullptr)) {
        GlobalFree(hMem);
        return false;
    }

    if (!EmptyClipboard()) {
        CloseClipboard();
        GlobalFree(hMem);
        return false;
    }

    // the clipboard owns the memory once this succeeds
    if (!SetClipboardData(CF_UNICODETEXT, hMem)) {
        CloseClipboard();
        GlobalFree(hMem);
        return false;
    }

    CloseClipboard();
    return true;
}

std::string gl::Clipboard::GetString() {
    if (!IsClipboardFormatAvailable(CF_UNICODETEXT)) {
        return std::string();
    }

    if (!OpenClipboard(nullptr)) {
        return std::string();
    }

    HGLOBAL hMem = GetClipboardData(CF_UNICODETEXT);
    if (!hMem) {
        CloseClipboard();
        return std::string();
    }

    const wchar_t* wideStr = static_cast<const wchar_t*>(GlobalLock(hMem));
    if (!wideStr) {
        CloseClipboard();
        return std::string();
    }

    const int utf8Len = WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, nullptr, 0, nullptr, nullptr);
    std::string result;
    if (utf8Len > 0) {
        result.resize(static_cast<size_t>(utf8Len) - 1);
        WideCharToMultiByte(CP_UTF8, 0, wideStr, -1, result.data(), utf8Len, nullptr, nullptr);
    }

    GlobalUnlock(hMem);
    CloseClipboard();

    return result;
}
