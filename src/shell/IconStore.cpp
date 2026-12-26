#include "shell/IconStore.h"

#include <shlobj.h>
#include <shellapi.h>
#include <shobjidl.h>
#include <wincodec.h>

#include <utility>

#include "core/Log.h"

namespace {

using Microsoft::WRL::ComPtr;

// Only the worker touches source metadata. Reopen a shortcut when it changes.
struct IconSource {
    ULONGLONG modified = 0;
    std::wstring resource;
    ULONGLONG resourceModified = 0;
    int index = 0;
};

ULONGLONG ModifiedTime(const std::wstring& path) {
    WIN32_FILE_ATTRIBUTE_DATA data{};
    if (path.empty() || !::GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &data)) return 0;
    return (static_cast<ULONGLONG>(data.ftLastWriteTime.dwHighDateTime) << 32) |
           data.ftLastWriteTime.dwLowDateTime;
}

std::wstring ShortcutResource(const std::wstring& path, int& index) {
    if (path.size() < 4 || _wcsicmp(path.c_str() + path.size() - 4, L".lnk") != 0) return {};
    ComPtr<IShellLinkW> link;
    ComPtr<IPersistFile> file;
    if (FAILED(::CoCreateInstance(CLSID_ShellLink, nullptr, CLSCTX_INPROC_SERVER,
                                  IID_PPV_ARGS(link.GetAddressOf()))) ||
        FAILED(link.As(&file)) || FAILED(file->Load(path.c_str(), STGM_READ))) return {};

    wchar_t resource[MAX_PATH]{};
    if (FAILED(link->GetIconLocation(resource, MAX_PATH, &index)) || !resource[0]) {
        index = 0;
        if (link->GetPath(resource, MAX_PATH, nullptr, 0) != S_OK) return {};
    }
    wchar_t expanded[MAX_PATH]{};
    const DWORD size = ::ExpandEnvironmentStringsW(resource, expanded, MAX_PATH);
    return size && size <= MAX_PATH ? expanded : resource;
}

// HBITMAP(32bpp) -> 预乘 BGRA
bool HBitmapToBgra(HBITMAP hbmp, std::vector<unsigned char>& out, int& width, int& height) {
    BITMAP bm{};
    if (::GetObjectW(hbmp, sizeof(bm), &bm) == 0) return false;
    const int w = bm.bmWidth;
    const int h = bm.bmHeight;
    if (w <= 0 || h <= 0) return false;

    BITMAPINFO bi{};
    bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bi.bmiHeader.biWidth = w;
    bi.bmiHeader.biHeight = -h;  // 负高度 = 自顶向下，正好是 D2D 要的顺序
    bi.bmiHeader.biPlanes = 1;
    bi.bmiHeader.biBitCount = 32;
    bi.bmiHeader.biCompression = BI_RGB;

    std::vector<unsigned char> buf(static_cast<size_t>(w) * static_cast<size_t>(h) * 4u);
    HDC dc = ::GetDC(nullptr);
    const int lines = ::GetDIBits(dc, hbmp, 0, static_cast<UINT>(h), buf.data(), &bi, DIB_RGB_COLORS);
    ::ReleaseDC(nullptr, dc);
    if (lines != h) return false;

    // 不同 shell 来源给的是"直通 alpha"或"预乘 alpha"，判别方式：出现任一颜色通道
    // 大于 alpha 的像素，就说明它是直通 alpha（预乘时通道恒 <= alpha）。
    bool straight = false;
    for (size_t i = 0; i + 3 < buf.size(); i += 4) {
        const unsigned char a = buf[i + 3];
        if (buf[i] > a || buf[i + 1] > a || buf[i + 2] > a) {
            straight = true;
            break;
        }
    }
    if (straight) {
        for (size_t i = 0; i + 3 < buf.size(); i += 4) {
            const unsigned int a = buf[i + 3];
            if (a == 0 || a == 255) continue;
            buf[i] = static_cast<unsigned char>((buf[i] * a) / 255u);
            buf[i + 1] = static_cast<unsigned char>((buf[i + 1] * a) / 255u);
            buf[i + 2] = static_cast<unsigned char>((buf[i + 2] * a) / 255u);
        }
    }

    width = w;
    height = h;
    out = std::move(buf);
    return true;
}

// Shell image lists can still return old pixels after an in-place upgrade.
bool ExtractResource(const std::wstring& file, int index, int pixels,
                     std::vector<unsigned char>& out, int& width, int& height) {
    const auto dot = file.find_last_of(L'.');
    if (dot == std::wstring::npos) return false;
    const auto ext = file.c_str() + dot;
    if (_wcsicmp(ext, L".exe") && _wcsicmp(ext, L".ico") && _wcsicmp(ext, L".dll")) return false;

    HICON icon = nullptr;
    if (::SHDefExtractIconW(file.c_str(), index, 0, &icon, nullptr, pixels) != S_OK || !icon) return false;
    ICONINFO info{};
    const bool valid = ::GetIconInfo(icon, &info) && info.hbmColor &&
                       HBitmapToBgra(info.hbmColor, out, width, height);
    ::DestroyIcon(icon);
    if (info.hbmMask) ::DeleteObject(info.hbmMask);
    if (info.hbmColor) ::DeleteObject(info.hbmColor);
    // Let the shell compose legacy icons that use a separate transparency mask.
    if (valid) {
        for (size_t i = 3; i < out.size(); i += 4) {
            if (out[i]) return true;
        }
    }
    return false;
}

bool ExtractIcon(const std::wstring& path, int pixels, std::vector<unsigned char>& out, int& width,
                 int& height) {
    ComPtr<IShellItemImageFactory> factory;
    PIDLIST_ABSOLUTE pidl = nullptr;
    SFGAOF attrs = 0;
    HRESULT hr = ::SHParseDisplayName(path.c_str(), nullptr, &pidl, 0, &attrs);
    if (SUCCEEDED(hr) && pidl != nullptr) {
        hr = ::SHCreateItemFromIDList(pidl, IID_PPV_ARGS(factory.GetAddressOf()));
        ::CoTaskMemFree(pidl);
    } else {
        hr = ::SHCreateItemFromParsingName(path.c_str(), nullptr,
                                           IID_PPV_ARGS(factory.GetAddressOf()));
    }

    SIZE size{pixels, pixels};
    HBITMAP hbmp = nullptr;
    if (SUCCEEDED(hr) && factory) {
        // Prefer the high-resolution shell image, which handles virtual items and shortcuts.
        hr = factory->GetImage(size, SIIGBF_ICONONLY | SIIGBF_BIGGERSIZEOK, &hbmp);
    }

    // Some shell extensions do not expose IShellItemImageFactory. Ask the shell's
    // association/icon handler as a fallback, including for extension-only paths.
    if (hbmp == nullptr) {
        SHFILEINFOW info{};
        const DWORD_PTR result = ::SHGetFileInfoW(path.c_str(), 0, &info, sizeof(info),
                                                  SHGFI_ICON | SHGFI_LARGEICON);
        if (result != 0 && info.hIcon != nullptr) {
            ICONINFO iconInfo{};
            if (::GetIconInfo(info.hIcon, &iconInfo) && iconInfo.hbmColor != nullptr) {
                hbmp = iconInfo.hbmColor;
                if (iconInfo.hbmMask != nullptr) ::DeleteObject(iconInfo.hbmMask);
            }
            ::DestroyIcon(info.hIcon);
        }
    }
    if (hbmp == nullptr) {
        tf::log::Warnf(L"图标: Shell 图标提取失败 hr=0x{:08X} {}", static_cast<unsigned>(hr), path);
        return false;
    }

    const bool ok = HBitmapToBgra(hbmp, out, width, height);
    ::DeleteObject(hbmp);
    return ok;
}

}  // namespace

namespace tf::shell {

IconStore& IconStore::Get() {
    static IconStore store;
    return store;
}

IconStore::~IconStore() { Stop(); }

void IconStore::Start() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (worker_.joinable()) return;
    stop_ = false;
    worker_ = std::thread([this] { WorkerLoop(); });
}

void IconStore::Stop() {
    {
        std::lock_guard<std::mutex> lock(mutex_);
        if (!worker_.joinable()) return;
        stop_ = true;
        queue_.clear();
    }
    cv_.notify_all();
    worker_.join();
}

void IconStore::SetReadyCallback(std::function<void()> cb) {
    std::lock_guard<std::mutex> lock(mutex_);
    readyCallback_ = std::move(cb);
}

void IconStore::Request(const std::wstring& path, bool force) {
    if (path.empty()) return;
    std::lock_guard<std::mutex> lock(mutex_);
    auto& entry = entries_[path];
    entry.force |= force;
    if (entry.queued) return;
    entry.queued = true;
    queue_.push_back(path);
    cv_.notify_one();
}

void IconStore::WorkerLoop() {
    const HRESULT hrCo = ::CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED | COINIT_DISABLE_OLE1DDE);

    std::map<std::wstring, IconSource> sources;
    for (;;) {
        std::wstring path;
        bool force = false;
        {
            std::unique_lock<std::mutex> lock(mutex_);
            cv_.wait(lock, [this] { return stop_ || !queue_.empty(); });
            if (stop_) break;
            path = queue_.front();
            queue_.pop_front();
            auto& entry = entries_.at(path);
            entry.queued = false;
            force = std::exchange(entry.force, false);
        }

        const auto previous = sources.find(path);
        const auto modified = ModifiedTime(path);
        const bool reload = force || previous == sources.end() || previous->second.modified != modified;
        int index = reload ? 0 : previous->second.index;
        auto resource = reload ? ShortcutResource(path, index) : previous->second.resource;
        const auto resourceModified = ModifiedTime(resource);
        if (!reload && resourceModified == previous->second.resourceModified) continue;

        std::vector<unsigned char> pixels;
        int w = 0;
        int h = 0;
        const auto& file = resource.empty() ? path : resource;
        const bool ok = ExtractResource(file, index, kPixelSize, pixels, w, h) ||
                        ExtractIcon(path, kPixelSize, pixels, w, h);

        if (!ok) continue;
        sources[path] = {modified, std::move(resource), resourceModified, index};

        std::function<void()> notify;
        {
            std::lock_guard<std::mutex> lock(mutex_);
            auto& entry = entries_.at(path);
            entry.width = w;
            entry.height = h;
            entry.pixels = std::move(pixels);
            notify = readyCallback_;
        }
        if (notify) notify();
    }

    if (SUCCEEDED(hrCo)) ::CoUninitialize();
}

ID2D1Bitmap* IconStore::Bitmap(ID2D1DeviceContext* ctx, const std::wstring& path) {
    if (ctx == nullptr) return nullptr;

    // 只擦掉成功提取但位图已被设备丢失清掉的情况
    ID2D1Bitmap1* cached = nullptr;
    int w = 0;
    int h = 0;
    {
        std::lock_guard<std::mutex> lock(mutex_);
        auto it = entries_.find(path);
        if (it == entries_.end()) return nullptr;
        Entry& e = it->second;
        if (e.pixels.empty()) return e.bitmap.Get();
        w = e.width;
        h = e.height;
        cached = nullptr;

        // 在锁内上传：避免两个 widget 同时为同一路径创建位图
        ComPtr<ID2D1Bitmap1> bmp;
        const D2D1_BITMAP_PROPERTIES1 props = D2D1::BitmapProperties1(
            D2D1_BITMAP_OPTIONS_NONE,
            D2D1::PixelFormat(DXGI_FORMAT_B8G8R8A8_UNORM, D2D1_ALPHA_MODE_PREMULTIPLIED), 96.0f,
            96.0f);
        const HRESULT hr = ctx->CreateBitmap(D2D1::SizeU(static_cast<UINT32>(w),
                                                         static_cast<UINT32>(h)),
                                             e.pixels.data(),
                                             static_cast<UINT32>(w) * 4u, props, bmp.GetAddressOf());
        if (FAILED(hr)) {
            tf::log::Warnf(L"图标: CreateBitmap 失败 hr=0x{:08X} {}", static_cast<unsigned>(hr),
                           path);
            return e.bitmap.Get();
        }
        e.bitmap = bmp;
        e.pixels.clear();
        e.pixels.shrink_to_fit();
        cached = e.bitmap.Get();
    }
    return cached;
}

void IconStore::DropDeviceResources() {
    std::lock_guard<std::mutex> lock(mutex_);
    for (auto& [path, entry] : entries_) {
        (void)path;
        entry.bitmap.Reset();
        entry.force = true;
    }
}

}  // namespace tf::shell
