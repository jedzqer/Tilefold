#include "core/SettingsWindow.h"

#include <commctrl.h>
#include <shellapi.h>
#include <objidl.h>
#include <gdiplus.h>
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "comctl32.lib")

#include <utility>
#include <algorithm>
#include <format>
#include <string>
#include <windowsx.h>
#include "core/Autostart.h"
#include "core/Dpi.h"

// 由 CMakeLists.txt 定义；没定义时（比如单元测试目标）退回一个占位版本号。
#ifndef TILEFOLD_DISPLAY_VERSION
#define TILEFOLD_DISPLAY_VERSION L"1.0.2"
#endif

namespace {

constexpr wchar_t kClassName[] = L"Tilefold.Settings";
constexpr int kColorCombo = 1001;
constexpr int kFolderTransparency = 1011;
constexpr int kPanelTransparency = 1014;
constexpr int kFolderRadius = 1017;
constexpr int kAutostart = 1007;
constexpr int kUpdates = 1018;
constexpr wchar_t kReleasesUrl[] = L"https://github.com/jedzqer/Tilefold/releases/latest";


constexpr COLORREF kPage = RGB(243, 245, 248);
constexpr COLORREF kWhite = RGB(255, 255, 255);

void Rounded(HDC dc, RECT r, int diameter, COLORREF fill, COLORREF edge) {
    using namespace Gdiplus;
    if (r.right <= r.left + 1 || r.bottom <= r.top + 1) return;
    Graphics g(dc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    // Center the one-pixel stroke on pixel centers to keep straight edges sharp.
    const float x = r.left + 0.5f, y = r.top + 0.5f;
    const float right = r.right - 0.5f, bottom = r.bottom - 0.5f;
    const float d = std::min({diameter - 1.0f, right - x, bottom - y});
    GraphicsPath path;
    path.AddArc(x, y, d, d, 180, 90);
    path.AddArc(right - d, y, d, d, 270, 90);
    path.AddArc(right - d, bottom - d, d, d, 0, 90);
    path.AddArc(x, bottom - d, d, d, 90, 90);
    path.CloseFigure();
    Color color;
    color.SetFromCOLORREF(fill);
    SolidBrush brush(color);
    g.FillPath(&brush, &path);
    color.SetFromCOLORREF(edge);
    Pen pen(color, 1.0f);
    g.DrawPath(&pen, &path);
}

// Keep native selection and check state, customize the closed controls.
LRESULT CALLBACK ControlProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp, UINT_PTR id, DWORD_PTR) {
    if (msg == WM_KEYDOWN && wp == VK_TAB) {
        ::SetFocus(::GetNextDlgTabItem(::GetParent(hwnd), hwnd, ::GetKeyState(VK_SHIFT) < 0));
        return 0;
    }
    if (msg == WM_NCDESTROY) ::RemoveWindowSubclass(hwnd, ControlProc, id);
    if (msg != WM_PAINT && msg != WM_PRINTCLIENT) {
        auto result = ::DefSubclassProc(hwnd, msg, wp, lp);
        if (msg == WM_SETFOCUS || msg == WM_KILLFOCUS || msg == BM_SETCHECK ||
            msg == CB_SETCURSEL || msg == WM_LBUTTONUP || msg == WM_KEYUP)
            ::InvalidateRect(hwnd, nullptr, FALSE);
        return result;
    }
    PAINTSTRUCT ps{};
    HDC dc = msg == WM_PAINT ? ::BeginPaint(hwnd, &ps) : reinterpret_cast<HDC>(wp);
    const int saved = ::SaveDC(dc);
    const float scale = tf::dpi::ScaleForWindow(hwnd);
    auto px = [scale](int v) { return tf::dpi::Dip2Px(v, scale); };
    RECT r{};
    ::GetClientRect(hwnd, &r);
    const bool focus = ::GetFocus() == hwnd;
    constexpr COLORREF accent = RGB(0, 103, 192);
    ::FillRect(dc, &r, static_cast<HBRUSH>(::GetStockObject(WHITE_BRUSH)));
    ::SetBkMode(dc, TRANSPARENT);
    ::SelectObject(dc, reinterpret_cast<HFONT>(::SendMessageW(hwnd, WM_GETFONT, 0, 0)));
    const int mid = r.bottom / 2;
    RECT label = r;
    if (id == kAutostart) {
        const bool on = ::SendMessageW(hwnd, BM_GETCHECK, 0, 0) == BST_CHECKED;
        const int right = r.right - px(3);
        RECT track{right - px(40), mid - px(10), right, mid + px(10)};
        constexpr COLORREF gray = RGB(95, 99, 105);
        Rounded(dc, track, px(20), on ? accent : kWhite, on ? accent : gray);
        const int x = on ? right - px(10) : track.left + px(10);
        const int radius = px(6);
        Rounded(dc, {x-radius, mid-radius, x+radius, mid+radius}, radius*2,
                on ? kWhite : gray, on ? kWhite : gray);
        label.right = track.left - px(10);
        ::DrawTextW(dc, on ? L"开" : L"关", -1, &label, DT_SINGLELINE | DT_VCENTER | DT_RIGHT);
        if (focus) ::DrawFocusRect(dc, &r);
    } else {
        Rounded(dc, r, px(9), kWhite, focus ? accent : RGB(195, 199, 205));
        wchar_t value[80]{};
        ::GetWindowTextW(hwnd, value, 80);
        label.left += px(11);
        label.right -= px(28);
        ::DrawTextW(dc, value, -1, &label, DT_SINGLELINE | DT_VCENTER | DT_END_ELLIPSIS);
        const int x = r.right - px(16);
        Gdiplus::Graphics g(dc);
        g.SetSmoothingMode(Gdiplus::SmoothingModeAntiAlias);
        Gdiplus::Pen pen(Gdiplus::Color(50, 50, 50), 1.25f * scale);
        pen.SetLineJoin(Gdiplus::LineJoinRound);
        pen.SetLineCap(Gdiplus::LineCapRound, Gdiplus::LineCapRound, Gdiplus::DashCapFlat);
        const Gdiplus::Point points[] = {{x - px(4), mid - px(2)}, {x, mid + px(2)},
                                         {x + px(4), mid - px(2)}};
        g.DrawLines(&pen, points, 3);
    }
    ::RestoreDC(dc, saved);
    if (msg == WM_PAINT) ::EndPaint(hwnd, &ps);
    return 0;
}

}  // namespace

namespace tf::core {

bool SettingsWindow::Show(HWND owner, HINSTANCE instance, cfg::Settings settings,
                          ChangedHandler changed, bool firstRun) {
    if (hwnd_ != nullptr && ::IsWindow(hwnd_)) {
        ::ShowWindow(hwnd_, SW_SHOWNORMAL);
        CenterAndFit();
        ::SetForegroundWindow(hwnd_);
        return true;
    }
    instance_ = instance;
    settings_ = settings;
    changed_ = std::move(changed);

    WNDCLASSEXW wc{};
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = &SettingsWindow::StaticWndProc;
    wc.hInstance = instance_;
    wc.hCursor = ::LoadCursorW(nullptr, IDC_ARROW);
    wc.hbrBackground = reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1);
    wc.lpszClassName = kClassName;
    if (::RegisterClassExW(&wc) == 0 && ::GetLastError() != ERROR_CLASS_ALREADY_EXISTS) return false;

    // 标题带版本号：beta 包要让人一眼能看出来装的是哪个
    const std::wstring title = firstRun
                                   ? std::format(L"欢迎使用 Tilefold {}", TILEFOLD_DISPLAY_VERSION)
                                   : std::format(L"Tilefold 设置 {}", TILEFOLD_DISPLAY_VERSION);
    hwnd_ = ::CreateWindowExW(WS_EX_TOOLWINDOW, kClassName, title.c_str(),
                              WS_CLIPCHILDREN | WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_THICKFRAME, CW_USEDEFAULT, CW_USEDEFAULT,
                              380, 240, owner, nullptr, instance_, this);
    if (hwnd_ == nullptr) return false;

    auto label = [&](int id, const wchar_t* text) {
        ::CreateWindowExW(0, L"STATIC", text, WS_CHILD | WS_VISIBLE | SS_NOPREFIX,
            0, 0, 0, 0, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance_, nullptr);
    };
    label(1004, L"常规设置");
    ::CreateWindowExW(0, L"BUTTON", L"GitHub 查看更新",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_PUSHBUTTON,
        0, 0, 0, 0, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kUpdates)), instance_, nullptr);
    label(1002, L"桌面标签文字颜色");
    HWND combo = ::CreateWindowExW(0, WC_COMBOBOXW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP |
                                   CBS_DROPDOWNLIST | WS_VSCROLL, 170, 20, 170, 120,
                                   hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kColorCombo)),
                                   instance_, nullptr);
    ::SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"自动（白字 + 阴影）"));
    ::SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"黑色"));
    ::SendMessageW(combo, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(L"白色"));
    ::SendMessageW(combo, CB_SETCURSEL, static_cast<WPARAM>(settings_.labelColor), 0);
    label(1003, L"根据桌面背景选择易读的颜色。");
    auto numberCombo = [&](int id, int value, int maximum, int standard, const wchar_t* unit) {
        HWND box = ::CreateWindowExW(0, WC_COMBOBOXW, L"", WS_CHILD | WS_VISIBLE | WS_TABSTOP |
            CBS_DROPDOWNLIST | WS_VSCROLL, 0, 0, 0, 0, hwnd_,
            reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance_, nullptr);
        for (int i = 0; i <= maximum; ++i) {
            auto text = std::format(L"{}{}{}", i, unit, i == standard ? L"（默认）" : L"");
            ::SendMessageW(box, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(text.c_str()));
        }
        ::SendMessageW(box, CB_SETCURSEL, value, 0);
        ::SetWindowSubclass(box, ControlProc, id, 0);
    };
    const cfg::Settings defaults{};
    label(1009, L"桌面文件夹背景透明度");
    label(1010, L"数值越高，越能看清壁纸。");
    numberCombo(kFolderTransparency, settings_.folderTransparency, 100, defaults.folderTransparency, L"%");
    label(1012, L"展开面板背景透明度");
    label(1013, L"降低透明度可让文字更清晰。");
    numberCombo(kPanelTransparency, settings_.panelTransparency, 100, defaults.panelTransparency, L"%");
    label(1015, L"文件夹圆角半径");
    label(1016, L"同时调整桌面文件夹和展开面板，0 为直角。");
    numberCombo(kFolderRadius, settings_.folderRadius, 32, defaults.folderRadius, L" DIP");
    label(1005, L"登录时启动 Tilefold");
    label(1008, L"仅对当前 Windows 用户生效，无需管理员权限。");
    label(1006, L"Tilefold 会隐藏系统桌面图标。文件和快捷方式仍在原位置，Tilefold 只扫描和显示它们，不会移动文件。");
    HWND autostart = ::CreateWindowExW(0, L"BUTTON", L"登录 Windows 时自动启动 Tilefold",
        WS_CHILD | WS_VISIBLE | WS_TABSTOP | BS_AUTOCHECKBOX | BS_MULTILINE,
        20, 224, 330, 30, hwnd_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(kAutostart)),
        instance_, nullptr);
    ::SendMessageW(autostart, BM_SETCHECK,
        autostart::IsEnabled() ? BST_CHECKED : BST_UNCHECKED, 0);
    ::SetWindowSubclass(combo, ControlProc, kColorCombo, 0);
    ::SetWindowSubclass(autostart, ControlProc, kAutostart, 0);

    CenterAndFit();
    ::ShowWindow(hwnd_, SW_SHOWNORMAL);
    ::UpdateWindow(hwnd_);
    ::SetForegroundWindow(hwnd_);
    return true;
}

void SettingsWindow::Close() {
    if (hwnd_ != nullptr && ::IsWindow(hwnd_)) ::DestroyWindow(hwnd_);
    hwnd_ = nullptr;
    changed_ = {};
}

bool SettingsWindow::IsOpen() const { return hwnd_ != nullptr && ::IsWindow(hwnd_); }

LRESULT CALLBACK SettingsWindow::StaticWndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    SettingsWindow* self = reinterpret_cast<SettingsWindow*>(::GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (msg == WM_NCCREATE) {
        auto* cs = reinterpret_cast<CREATESTRUCTW*>(lp);
        self = static_cast<SettingsWindow*>(cs->lpCreateParams);
        ::SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(self));
        self->hwnd_ = hwnd;
    }
    return self ? self->WndProc(msg, wp, lp) : ::DefWindowProcW(hwnd, msg, wp, lp);
}

LRESULT SettingsWindow::WndProc(UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_CREATE) {
        Gdiplus::GdiplusStartupInput input;
        return Gdiplus::GdiplusStartup(&graphicsToken_, &input, nullptr) == Gdiplus::Ok ? 0 : -1;
    }
    if (msg == WM_ERASEBKGND) return 1;
    if (msg == WM_PAINT) {
        PAINTSTRUCT ps{};
        HDC dc = ::BeginPaint(hwnd_, &ps);
        ::SetDCBrushColor(dc, kPage);
        ::FillRect(dc, &ps.rcPaint, static_cast<HBRUSH>(::GetStockObject(DC_BRUSH)));
        for (RECT card : cards_)
            Rounded(dc, card, dpi::Dip2Px(16, dpi::ScaleForWindow(hwnd_)), kWhite, RGB(225, 228, 233));
        ::EndPaint(hwnd_, &ps);
        return 0;
    }
    if (msg == WM_CTLCOLORSTATIC) {
        HDC dc = reinterpret_cast<HDC>(wp);
        const int id = ::GetDlgCtrlID(reinterpret_cast<HWND>(lp));
        const auto bg = id == 1004 || id == 1006 ? kPage : kWhite;
        ::SetTextColor(dc, id == 1003 || id == 1006 || id == 1008 || id == 1010 || id == 1013 || id == 1016 ? RGB(88,94,103) : RGB(28,30,34));
        ::SetBkColor(dc, bg);
        ::SetDCBrushColor(dc, bg);
        return reinterpret_cast<LRESULT>(::GetStockObject(DC_BRUSH));
    }
    if (msg == WM_KEYDOWN && wp == VK_TAB) {
        ::SetFocus(::GetDlgItem(hwnd_, kColorCombo));
        return 0;
    }
    if (msg == WM_COMMAND && LOWORD(wp) == kUpdates && HIWORD(wp) == BN_CLICKED) {
        if (reinterpret_cast<INT_PTR>(::ShellExecuteW(hwnd_, L"open", kReleasesUrl,
                                                     nullptr, nullptr, SW_SHOWNORMAL)) <= 32)
            ::MessageBoxW(hwnd_, kReleasesUrl, L"无法打开浏览器，请手动访问", MB_OK | MB_ICONWARNING);
        return 0;
    }
    if (msg == WM_COMMAND && HIWORD(wp) == CBN_SELCHANGE) {
        ApplySelection();
        return 0;
    }
    if (msg == WM_COMMAND && LOWORD(wp) == kAutostart && HIWORD(wp) == BN_CLICKED) {
        ApplyToggle(LOWORD(wp));
        return 0;
    }
    if (msg == WM_SIZE) { LayoutControls(); return 0; }
    if (msg == WM_DPICHANGED) {
        const RECT r = *reinterpret_cast<const RECT*>(lp);
        ::SetWindowPos(hwnd_, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top,
                       SWP_NOZORDER | SWP_NOACTIVATE);
        FitToWorkArea();
        UpdateFont();
        LayoutControls();
        return 0;
    }
    if (msg == WM_DISPLAYCHANGE || msg == WM_SETTINGCHANGE) {
        FitToWorkArea();
        LayoutControls();
    }
    if (msg == WM_VSCROLL) {
        SCROLLINFO si{sizeof(si), SIF_ALL};
        ::GetScrollInfo(hwnd_, SB_VERT, &si);
        int pos = scroll_;
        switch (LOWORD(wp)) {
            case SB_LINEUP: pos -= dpi::Dip2Px(24, dpi::ScaleForWindow(hwnd_)); break;
            case SB_LINEDOWN: pos += dpi::Dip2Px(24, dpi::ScaleForWindow(hwnd_)); break;
            case SB_PAGEUP: pos -= si.nPage; break;
            case SB_PAGEDOWN: pos += si.nPage; break;
            case SB_THUMBTRACK: case SB_THUMBPOSITION: pos = si.nTrackPos; break;
            case SB_TOP: pos = 0; break;
            case SB_BOTTOM: pos = contentHeight_; break;
        }
        ScrollTo(pos);
        return 0;
    }
    if (msg == WM_MOUSEWHEEL) {
        ScrollTo(scroll_ - MulDiv(GET_WHEEL_DELTA_WPARAM(wp),
                 dpi::Dip2Px(48, dpi::ScaleForWindow(hwnd_)), WHEEL_DELTA));
        return 0;
    }
    if (msg == WM_CLOSE) {
        ::DestroyWindow(hwnd_);
        return 0;
    }
    if (msg == WM_NCDESTROY) {
        const LRESULT result = ::DefWindowProcW(hwnd_, msg, wp, lp);
        hwnd_ = nullptr;
        if (graphicsToken_) {
            Gdiplus::GdiplusShutdown(graphicsToken_);
            graphicsToken_ = 0;
        }
        if (font_) { ::DeleteObject(font_); font_ = nullptr; }
        if (heading_) { ::DeleteObject(heading_); heading_ = nullptr; }
        if (hint_) { ::DeleteObject(hint_); hint_ = nullptr; }
        scroll_ = 0;
        changed_ = {};
        return result;
    }
    return ::DefWindowProcW(hwnd_, msg, wp, lp);
}

void SettingsWindow::CenterAndFit() {
    POINT cursor{};
    ::GetCursorPos(&cursor);
    MONITORINFO mi{sizeof(mi)};
    if (!::GetMonitorInfoW(::MonitorFromPoint(cursor, MONITOR_DEFAULTTONEAREST), &mi)) return;
    const float scale = dpi::ScaleForPoint(cursor);
    const UINT dpiValue = static_cast<UINT>(96.0f * scale + 0.5f);
    const DWORD style = static_cast<DWORD>(::GetWindowLongPtrW(hwnd_, GWL_STYLE)) &
                        ~(WS_VSCROLL | WS_HSCROLL);
    const DWORD exStyle = static_cast<DWORD>(::GetWindowLongPtrW(hwnd_, GWL_EXSTYLE));
    RECT frame{};
    if (!::AdjustWindowRectExForDpi(&frame, style, FALSE, exStyle, dpiValue)) return;
    const int frameWidth = frame.right - frame.left;
    const int frameHeight = frame.bottom - frame.top;
    const int workWidth = mi.rcWork.right - mi.rcWork.left;
    const int workHeight = mi.rcWork.bottom - mi.rcWork.top;
    const int width = std::min(dpi::Dip2Px(560, scale) + frameWidth, workWidth);
    int height = std::min(dpi::Dip2Px(300, scale) + frameHeight, workHeight);
    scroll_ = 0;
    // Move to the target monitor first so font and content measurements use its DPI.
    ::SetWindowPos(hwnd_, nullptr, mi.rcWork.left + (workWidth - width) / 2,
                   mi.rcWork.top + (workHeight - height) / 2, width, height,
                   SWP_NOZORDER | SWP_NOACTIVATE);
    UpdateFont();
    // Re-measure after sizing: a scrollbar on a small display can change text wrapping.
    for (int pass = 0; pass < 3; ++pass) {
        LayoutControls();
        height = std::min(contentHeight_ + frameHeight, workHeight);
        ::SetWindowPos(hwnd_, nullptr, mi.rcWork.left + (workWidth - width) / 2,
                       mi.rcWork.top + (workHeight - height) / 2, width, height,
                       SWP_NOZORDER | SWP_NOACTIVATE);
    }
}

void SettingsWindow::FitToWorkArea() {
    RECT rect{};
    ::GetWindowRect(hwnd_, &rect);
    MONITORINFO mi{sizeof(mi)};
    if (!::GetMonitorInfoW(::MonitorFromRect(&rect, MONITOR_DEFAULTTONEAREST), &mi)) return;
    const int width = std::min(rect.right - rect.left, mi.rcWork.right - mi.rcWork.left);
    const int height = std::min(rect.bottom - rect.top, mi.rcWork.bottom - mi.rcWork.top);
    const int x = std::clamp(rect.left, mi.rcWork.left, mi.rcWork.right - width);
    const int y = std::clamp(rect.top, mi.rcWork.top, mi.rcWork.bottom - height);
    ::SetWindowPos(hwnd_, nullptr, x, y, width, height, SWP_NOZORDER | SWP_NOACTIVATE);
}

void SettingsWindow::UpdateFont() {
    auto update = [&](HFONT& font, int size, int weight, std::initializer_list<int> ids) {
        HFONT next = ::CreateFontW(-dpi::Dip2Px(size, dpi::ScaleForWindow(hwnd_)), 0, 0, 0,
            weight, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
            CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Microsoft YaHei UI");
        if (!next) return;
        for (int id : ids)
            ::SendMessageW(::GetDlgItem(hwnd_, id), WM_SETFONT, reinterpret_cast<WPARAM>(next), TRUE);
        if (font) ::DeleteObject(font);
        font = next;
    };
    update(heading_, 24, FW_SEMIBOLD, {1004});
    update(hint_, 12, FW_NORMAL, {1003, 1006, 1008, 1010, 1013, 1016});
    update(font_, 14, FW_NORMAL, {kUpdates, 1002, 1005, kColorCombo, kAutostart, 1009, 1012, 1015,
        kFolderTransparency, kPanelTransparency, kFolderRadius});
    for (int id : {kColorCombo, kFolderTransparency, kPanelTransparency, kFolderRadius})
        ::SendDlgItemMessageW(hwnd_, id, CB_SETITEMHEIGHT, static_cast<WPARAM>(-1),
                          dpi::Dip2Px(28, dpi::ScaleForWindow(hwnd_)));
}

void SettingsWindow::ScrollTo(int position) {
    RECT client{};
    ::GetClientRect(hwnd_, &client);
    scroll_ = std::clamp(position, 0, std::max(0, contentHeight_ - static_cast<int>(client.bottom)));
    LayoutControls();
}

void SettingsWindow::LayoutControls() {
    if (layingOut_ || !hwnd_ || !font_) return;
    layingOut_ = true;
    const float scale = dpi::ScaleForWindow(hwnd_);
    auto px = [scale](int value) { return dpi::Dip2Px(value, scale); };
    HDC dc = ::GetDC(hwnd_);
    HGDIOBJ previousFont = dc ? ::SelectObject(dc, font_) : nullptr;
    auto textHeight = [&](int id, int availableWidth, int minimum) {
        if (dc) ::SelectObject(dc, reinterpret_cast<HFONT>(::SendDlgItemMessageW(hwnd_, id, WM_GETFONT, 0, 0)));
        wchar_t text[256]{};
        ::GetWindowTextW(::GetDlgItem(hwnd_, id), text, static_cast<int>(std::size(text)));
        RECT bounds{0, 0, std::max(1, availableWidth), 0};
        if (dc) ::DrawTextW(dc, text, -1, &bounds, DT_CALCRECT | DT_WORDBREAK | DT_NOPREFIX);
        return std::max(px(minimum), static_cast<int>(bounds.bottom) + px(4));
    };
    // Showing/hiding the scrollbar changes client width, so measure again when needed.
    for (int pass = 0; pass < 3; ++pass) {
        RECT client{};
        ::GetClientRect(hwnd_, &client);
        const int margin = std::min(px(20), static_cast<int>(std::max(0L, client.right / 8)));
        const int width = std::max(1L, client.right - 2 * margin);
        const int pad = std::min(px(18), width / 8);
        const int inner = width - 2 * pad;
        const bool stack = inner < px(410);
        const int headingHeight = textHeight(1004, width, 34);
        const int linkWidth = std::min(width, px(148));
        const bool stacked = width < px(280);
        const int linkTop = stacked ? margin + headingHeight + px(6) : margin;
        int y = linkTop + headingHeight + px(14);
        struct Placement { int id, x, top, w, h; };
        Placement items[15]{};
        auto arrange = [&](int index, int title, int hint, int control, int preferred) {
            const int controlWidth = std::min(inner, px(preferred));
            const int available = stack ? inner : inner - controlWidth - px(16);
            const int titleHeight = textHeight(title, available, 21);
            const int hintHeight = textHeight(hint, available, 18);
            const int block = titleHeight + px(2) + hintHeight;
            const int height = block + px(stack ? 74 : 32);
            cards_[index] = {margin, y, margin + width, y + height};
            const int x = margin + pad;
            items[index*3] = {title, x, y + px(16), available, titleHeight};
            items[index*3+1] = {hint, x, y + px(18) + titleHeight, available, hintHeight};
            items[index*3+2] = {control, stack ? x : x + inner - controlWidth,
                y + (stack ? block + px(26) : (height - px(34)) / 2),
                controlWidth, px(control == kAutostart ? 34 : 240)};
            y += height + px(6);
        };
        arrange(0, 1002, 1003, kColorCombo, 186);
        arrange(1, 1009, 1010, kFolderTransparency, 186);
        arrange(2, 1012, 1013, kPanelTransparency, 186);
        arrange(3, 1015, 1016, kFolderRadius, 186);
        arrange(4, 1005, 1008, kAutostart, 78);
        const int footerHeight = textHeight(1006, width, 20);
        contentHeight_ = y + px(12) + footerHeight + margin;
        scroll_ = std::clamp(scroll_, 0, std::max(0, contentHeight_ - static_cast<int>(client.bottom)));
        SCROLLINFO si{sizeof(si), SIF_RANGE | SIF_PAGE | SIF_POS};
        si.nMin = 0; si.nMax = contentHeight_ - 1;
        si.nPage = client.bottom; si.nPos = scroll_;
        ::SetScrollInfo(hwnd_, SB_VERT, &si, TRUE);
        RECT updatedClient{};
        ::GetClientRect(hwnd_, &updatedClient);
        if (updatedClient.right != client.right && pass < 2) continue;
        for (auto& card : cards_) ::OffsetRect(&card, 0, -scroll_);
        ::MoveWindow(::GetDlgItem(hwnd_, 1004), margin, margin - scroll_,
                     stacked ? width : width - linkWidth - px(8), headingHeight, TRUE);
        ::MoveWindow(::GetDlgItem(hwnd_, kUpdates), margin + width - linkWidth, linkTop - scroll_,
                     linkWidth, headingHeight, TRUE);
        for (const auto& item : items)
            ::MoveWindow(::GetDlgItem(hwnd_, item.id), item.x, item.top - scroll_, item.w, item.h, TRUE);
        ::MoveWindow(::GetDlgItem(hwnd_, 1006), margin, y + px(12) - scroll_, width, footerHeight, TRUE);
        break;
    }
    if (dc) {
        if (previousFont) ::SelectObject(dc, previousFont);
        ::ReleaseDC(hwnd_, dc);
    }
    ::InvalidateRect(hwnd_, nullptr, TRUE);
    layingOut_ = false;
}

void SettingsWindow::ApplySelection() {
    HWND combo = ::GetDlgItem(hwnd_, kColorCombo);
    const LRESULT selected = ::SendMessageW(combo, CB_GETCURSEL, 0, 0);
    if (selected < 0 || selected > 2) return;
    auto selection = [&](int id) {
        return static_cast<int>(::SendDlgItemMessageW(hwnd_, id, CB_GETCURSEL, 0, 0));
    };
    settings_.folderTransparency = selection(kFolderTransparency);
    settings_.panelTransparency = selection(kPanelTransparency);
    settings_.folderRadius = selection(kFolderRadius);
    settings_.labelColor = static_cast<cfg::LabelColor>(selected);
    if (applying_) return;
    if (cfg::SaveSettings(settings_) && changed_) changed_(settings_);
}

void SettingsWindow::ApplyToggle(int id) {
    if (applying_ || id != kAutostart) return;
    applying_ = true;
    const bool enabled = ::SendMessageW(::GetDlgItem(hwnd_, id), BM_GETCHECK, 0, 0) == BST_CHECKED;
    if (!(enabled ? autostart::Enable() : autostart::Disable())) {
        ::SendMessageW(::GetDlgItem(hwnd_, id), BM_SETCHECK,
                       enabled ? BST_UNCHECKED : BST_CHECKED, 0);
        ::MessageBoxW(hwnd_, L"无法更新当前用户的开机启动设置。", L"Tilefold 设置",
                      MB_OK | MB_ICONERROR);
        applying_ = false;
        return;
    }
    // 在本窗口里动过任何设置，就不再弹首次启动的欢迎版标题
    settings_.onboardingComplete = true;
    if (cfg::SaveSettings(settings_) && changed_) changed_(settings_);
    applying_ = false;
}

}  // namespace tf::core

