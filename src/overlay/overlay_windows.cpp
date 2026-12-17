#include "overlay/overlay.hpp"

#include <windows.h>
#include <dwmapi.h>
#include <gdiplus.h>

#include <algorithm>
#include <future>
#include <stdexcept>
#include <thread>

namespace ts {
namespace {

// Messages sent to the overlay window from other threads.
constexpr UINT kShowMessage = WM_APP + 1;  // lParam: std::wstring* (window takes ownership)
constexpr UINT kToggleMessage = WM_APP + 2;
constexpr UINT kSuspendMessage = WM_APP + 3;
constexpr UINT kResumeMessage = WM_APP + 4;

constexpr int kScreenMargin = 32;  // distance from the screen edge, pixels

std::wstring utf8ToWide(std::string_view text) {
    if (text.empty()) {
        return {};
    }
    const int size = MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), nullptr, 0);
    std::wstring result(size, L'\0');
    MultiByteToWideChar(CP_UTF8, 0, text.data(), int(text.size()), result.data(), size);
    return result;
}

Gdiplus::Color toColor(Rgb rgb) {
    return Gdiplus::Color(255, rgb.r, rgb.g, rgb.b);
}

// Top-left corner of a `width` x `height` box placed on the primary monitor.
POINT placeBox(const OverlayPosition& position, int width, int height) {
    if (const auto* point = std::get_if<OverlayPoint>(&position)) {
        return {point->x, point->y};
    }

    const int screenWidth = GetSystemMetrics(SM_CXSCREEN);
    const int screenHeight = GetSystemMetrics(SM_CYSCREEN);
    const int left = kScreenMargin;
    const int centerX = (screenWidth - width) / 2;
    const int right = screenWidth - width - kScreenMargin;
    const int top = kScreenMargin;
    const int centerY = (screenHeight - height) / 2;
    const int bottom = screenHeight - height - kScreenMargin;

    switch (std::get<OverlayAnchor>(position)) {
        case OverlayAnchor::TopLeft:     return {left, top};
        case OverlayAnchor::Top:         return {centerX, top};
        case OverlayAnchor::TopRight:    return {right, top};
        case OverlayAnchor::Left:        return {left, centerY};
        case OverlayAnchor::Center:      return {centerX, centerY};
        case OverlayAnchor::Right:       return {right, centerY};
        case OverlayAnchor::BottomLeft:  return {left, bottom};
        case OverlayAnchor::Bottom:      return {centerX, bottom};
        case OverlayAnchor::BottomRight: return {right, bottom};
    }
    return {left, top};
}

class WindowsOverlay final : public Overlay {
public:
    explicit WindowsOverlay(OverlaySettings settings) : settings_(std::move(settings)) {
        std::promise<HWND> created;
        std::future<HWND> window = created.get_future();
        thread_ = std::thread([this, &created] { threadMain(created); });

        window_ = window.get();
        if (window_ == nullptr) {
            thread_.join();
            throw std::runtime_error("cannot create the overlay window");
        }
    }

    ~WindowsOverlay() override {
        PostMessageW(window_, WM_CLOSE, 0, 0);
        thread_.join();
    }

    void show(std::string_view text) override {
        auto* wide = new std::wstring(utf8ToWide(text));
        if (!PostMessageW(window_, kShowMessage, 0, reinterpret_cast<LPARAM>(wide))) {
            delete wide;
        }
    }

    void toggle() override {
        PostMessageW(window_, kToggleMessage, 0, 0);
    }

    void suspend() override {
        SendMessageW(window_, kSuspendMessage, 0, 0);  // waits until the window is hidden
        DwmFlush();                                     // and until the screen is redrawn
    }

    void resume() override {
        PostMessageW(window_, kResumeMessage, 0, 0);
    }

private:
    // Owns the window: it must live on the thread that runs its message loop.
    void threadMain(std::promise<HWND>& created) {
        Gdiplus::GdiplusStartupInput gdiplusInput;
        ULONG_PTR gdiplusToken = 0;
        Gdiplus::GdiplusStartup(&gdiplusToken, &gdiplusInput, nullptr);

        const HINSTANCE instance = GetModuleHandleW(nullptr);
        WNDCLASSW windowClass{};
        windowClass.lpfnWndProc = &WindowsOverlay::windowProc;
        windowClass.hInstance = instance;
        windowClass.lpszClassName = L"TestSolverOverlay";
        RegisterClassW(&windowClass);

        // Layered: per-pixel alpha. Transparent: clicks pass through.
        // Tool window: no taskbar button. No-activate: never takes focus.
        HWND window = CreateWindowExW(
            WS_EX_LAYERED | WS_EX_TRANSPARENT | WS_EX_TOPMOST | WS_EX_TOOLWINDOW |
                WS_EX_NOACTIVATE,
            windowClass.lpszClassName, L"", WS_POPUP, 0, 0, 0, 0, nullptr, nullptr, instance,
            nullptr);
        if (window != nullptr) {
            SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(this));
        }
        created.set_value(window);

        MSG message;
        while (window != nullptr && GetMessageW(&message, nullptr, 0, 0) > 0) {
            DispatchMessageW(&message);
        }
        Gdiplus::GdiplusShutdown(gdiplusToken);
    }

    static LRESULT CALLBACK windowProc(HWND window, UINT message, WPARAM wParam, LPARAM lParam) {
        auto* self = reinterpret_cast<WindowsOverlay*>(GetWindowLongPtrW(window, GWLP_USERDATA));

        switch (message) {
            case kShowMessage: {
                const std::unique_ptr<std::wstring> text(reinterpret_cast<std::wstring*>(lParam));
                self->hasText_ = self->render(window, *text);
                self->hiddenByUser_ = false;
                self->updateVisibility(window);
                return 0;
            }
            case kToggleMessage:
                if (self->hasText_) {
                    self->hiddenByUser_ = !self->hiddenByUser_;
                    self->updateVisibility(window);
                }
                return 0;
            case kSuspendMessage:
                self->suspended_ = true;
                self->updateVisibility(window);
                return 0;
            case kResumeMessage:
                self->suspended_ = false;
                self->updateVisibility(window);
                return 0;
            case WM_MOUSEACTIVATE:
                return MA_NOACTIVATE;
            case WM_CLOSE:
                DestroyWindow(window);
                return 0;
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            default:
                return DefWindowProcW(window, message, wParam, lParam);
        }
    }

    // The window is on screen only when there is text, the user has not hidden
    // it and no screenshot is being taken. Runs on the overlay thread.
    void updateVisibility(HWND window) const {
        if (!hasText_ || hiddenByUser_ || suspended_) {
            ShowWindow(window, SW_HIDE);
            return;
        }
        // Re-assert "always on top": another topmost window may have come up since.
        SetWindowPos(window, HWND_TOPMOST, 0, 0, 0, 0,
                     SWP_NOMOVE | SWP_NOSIZE | SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }

    // Draws the text (fill + outline) into a premultiplied ARGB bitmap and hands
    // it to the layered window. Returns false if there is nothing to draw.
    bool render(HWND window, const std::wstring& text) const {
        using namespace Gdiplus;

        const FontFamily segoe(L"Segoe UI");
        const FontFamily* family = segoe.IsAvailable() ? &segoe : FontFamily::GenericSansSerif();
        const auto fontSize = static_cast<REAL>(settings_.fontSize);
        const REAL outline = settings_.outlineWidth
                                 ? static_cast<REAL>(*settings_.outlineWidth)
                                 : std::max<REAL>(2, fontSize / 12);
        const int padding = static_cast<int>(outline) + 4;

        // Long answers wrap at half the screen width.
        const auto maxWidth = static_cast<REAL>(GetSystemMetrics(SM_CXSCREEN) / 2);
        StringFormat format(StringFormat::GenericTypographic());
        format.SetFormatFlags(format.GetFormatFlags() & ~StringFormatFlagsNoWrap);

        GraphicsPath path;
        path.AddString(text.c_str(), -1, family, FontStyleBold, fontSize,
                       RectF(0, 0, maxWidth, 100000), &format);
        RectF bounds;
        path.GetBounds(&bounds);
        if (bounds.Width <= 0 || bounds.Height <= 0) {
            return false;
        }

        const int width = static_cast<int>(bounds.Width) + padding * 2;
        const int height = static_cast<int>(bounds.Height) + padding * 2;
        Matrix shift;
        shift.Translate(padding - bounds.X, padding - bounds.Y);
        path.Transform(&shift);

        BITMAPINFO info{};
        info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        info.bmiHeader.biWidth = width;
        info.bmiHeader.biHeight = -height;  // rows top to bottom
        info.bmiHeader.biPlanes = 1;
        info.bmiHeader.biBitCount = 32;
        info.bmiHeader.biCompression = BI_RGB;

        HDC screenDc = GetDC(nullptr);
        HDC memoryDc = CreateCompatibleDC(screenDc);
        void* pixels = nullptr;
        HBITMAP dib = CreateDIBSection(screenDc, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
        const HGDIOBJ previous = SelectObject(memoryDc, dib);

        {
            Bitmap canvas(width, height, width * 4, PixelFormat32bppPARGB,
                          static_cast<BYTE*>(pixels));
            Graphics graphics(&canvas);
            graphics.SetSmoothingMode(SmoothingModeAntiAlias);
            graphics.Clear(Color(0, 0, 0, 0));

            if (outline > 0) {
                // The pen is centred on the glyph edge; the fill then covers its inner half.
                Pen border(toColor(settings_.outlineColor), outline * 2);
                border.SetLineJoin(LineJoinRound);
                graphics.DrawPath(&border, &path);
            }

            SolidBrush fill(toColor(settings_.textColor));
            graphics.FillPath(&fill, &path);
        }

        POINT position = placeBox(settings_.position, width, height);
        SIZE size{width, height};
        POINT origin{0, 0};
        const auto alpha = static_cast<BYTE>(settings_.opacityPercent * 255 / 100);
        BLENDFUNCTION blend{AC_SRC_OVER, 0, alpha, AC_SRC_ALPHA};
        const bool ok = UpdateLayeredWindow(window, screenDc, &position, &size, memoryDc, &origin,
                                            0, &blend, ULW_ALPHA);

        SelectObject(memoryDc, previous);
        DeleteObject(dib);
        DeleteDC(memoryDc);
        ReleaseDC(nullptr, screenDc);
        return ok;
    }

    OverlaySettings settings_;
    HWND window_ = nullptr;
    std::thread thread_;

    // Touched only on the overlay thread.
    bool hasText_ = false;
    bool hiddenByUser_ = false;
    bool suspended_ = false;
};

}  // namespace

std::unique_ptr<Overlay> createOverlay(const OverlaySettings& settings) {
    return std::make_unique<WindowsOverlay>(settings);
}

}  // namespace ts
