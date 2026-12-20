
#include <windows.h>
#include <gdiplus.h>

using namespace Gdiplus;

// ------------------------------
// متغیرهای اصلی
// ------------------------------

ULONG_PTR gdiplusToken = 0;

HWND monsterWindow = nullptr;

HBITMAP monsterBitmap = nullptr;
HBITMAP oldBitmap = nullptr;

HDC memoryDC = nullptr;
HDC screenDC = nullptr;

// اندازه ثابت هیولا
const int MONSTER_WIDTH = 560;
const int MONSTER_HEIGHT = 363;

// مسیر تصویر
const wchar_t* MONSTER_PATH = L"assets/monster.png";

// ------------------------------
// پیدا کردن پنجره This PC
// ------------------------------

HWND FindThisPC()
{
    return FindWindowW(
        L"CabinetWClass",
        L"This PC"
    );
}

// ------------------------------
// ساخت بافر تصویر هیولا
// ------------------------------

bool CreateMonsterBitmap()
{
    BITMAPINFO bitmapInfo = {};

    bitmapInfo.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
    bitmapInfo.bmiHeader.biWidth = MONSTER_WIDTH;
    bitmapInfo.bmiHeader.biHeight = -MONSTER_HEIGHT;
    bitmapInfo.bmiHeader.biPlanes = 1;
    bitmapInfo.bmiHeader.biBitCount = 32;
    bitmapInfo.bmiHeader.biCompression = BI_RGB;

    void* bits = nullptr;

    monsterBitmap = CreateDIBSection(
        screenDC,
        &bitmapInfo,
        DIB_RGB_COLORS,
        &bits,
        nullptr,
        0
    );

    if (!monsterBitmap)
        return false;

    oldBitmap = (HBITMAP)SelectObject(
        memoryDC,
        monsterBitmap
    );

    // بارگذاری تصویر PNG
    Image monster(MONSTER_PATH);

    if (monster.GetLastStatus() != Ok)
        return false;

    // رسم تصویر با حفظ شفافیت
    Graphics graphics(memoryDC);

    graphics.SetCompositingMode(
        CompositingModeSourceCopy
    );

    graphics.DrawImage(
        &monster,
        0,
        0,
        MONSTER_WIDTH,
        MONSTER_HEIGHT
    );

    return true;
}

// ------------------------------
// به‌روزرسانی موقعیت هیولا
// ------------------------------

void UpdateMonsterPosition()
{
    HWND target = FindThisPC();

    // اتصال پنجره هیولا به This PC
    static HWND previousTarget = nullptr;

    if (previousTarget != target)
    {
        SetWindowLongPtrW(
            monsterWindow,
            GWLP_HWNDPARENT,
            (LONG_PTR)target
        );

        previousTarget = target;
    }

    // بررسی وجود پنجره
    if (!target || !IsWindow(target))
    {
        ShowWindow(monsterWindow, SW_HIDE);
        return;
    }

    // فقط هنگام Maximize بودن نمایش داده شود
    if (!IsWindowVisible(target) ||
        IsIconic(target) ||
        !IsZoomed(target))
    {
        ShowWindow(monsterWindow, SW_HIDE);
        return;
    }

    // دریافت اندازه فضای داخلی Explorer
    RECT clientRect;

    if (!GetClientRect(target, &clientRect))
        return;

    // تبدیل مختصات به مختصات صفحه
    POINT position = { 0, 0 };

    if (!ClientToScreen(target, &position))
        return;

    int clientWidth = clientRect.right;

    // عرض ستون کناری Explorer
    const int sidebarWidth = 203;

    // محاسبه موقعیت افقی
    int x = sidebarWidth +
        (clientWidth - sidebarWidth - MONSTER_WIDTH) / 2
        +120;

    // موقعیت عمودی
    int y = 418;

    position.x += x;
    position.y += y;

    // تنظیم تصویر شفاف
    SIZE size = {
        MONSTER_WIDTH,
        MONSTER_HEIGHT
    };

    POINT source = { 0, 0 };

    BLENDFUNCTION blend = {};

    blend.BlendOp = AC_SRC_OVER;
    blend.SourceConstantAlpha = 255;
    blend.AlphaFormat = AC_SRC_ALPHA;

    // نمایش تصویر
    if (!UpdateLayeredWindow(
        monsterWindow,
        screenDC,
        &position,
        &size,
        memoryDC,
        &source,
        0,
        &blend,
        ULW_ALPHA
    ))
    {
        return;
    }

    // حفظ ترتیب نمایش موفق
    SetWindowPos(
        monsterWindow,
        HWND_TOP,
        position.x,
        position.y,
        MONSTER_WIDTH,
        MONSTER_HEIGHT,
        SWP_NOACTIVATE | SWP_SHOWWINDOW
    );
}

// ------------------------------
// مدیریت پیام‌های پنجره
// ------------------------------

LRESULT CALLBACK WindowProc(
    HWND hwnd,
    UINT msg,
    WPARAM wParam,
    LPARAM lParam
)
{
    switch (msg)
    {
        case WM_HOTKEY:
            if (wParam == 1)
            {
                DestroyWindow(hwnd);
            }
            return 0;
        case WM_TIMER:
            UpdateMonsterPosition();
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, 1);
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(
        hwnd,
        msg,
        wParam,
        lParam
    );
}

// ------------------------------
// تابع اصلی برنامه
// ------------------------------

int WINAPI WinMain(
    HINSTANCE hInstance,
    HINSTANCE,
    LPSTR,
    int
)
{
    // راه‌اندازی GDI+
    GdiplusStartupInput startupInput;

    if (GdiplusStartup(
        &gdiplusToken,
        &startupInput,
        nullptr
    ) != Ok)
    {
        return 1;
    }

    // ساخت کلاس پنجره
    WNDCLASSW wc = {};

    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.lpszClassName = L"ExplorerMonsterClass";

    RegisterClassW(&wc);

    // ایجاد پنجره شفاف
    monsterWindow = CreateWindowExW(
        WS_EX_LAYERED |
        WS_EX_TRANSPARENT |
        WS_EX_TOOLWINDOW |
        WS_EX_NOACTIVATE,

        L"ExplorerMonsterClass",
        L"Explorer Monster",
        WS_POPUP,

        0, 0,
        MONSTER_WIDTH,
        MONSTER_HEIGHT,

        nullptr,
        nullptr,
        hInstance,
        nullptr
    );

    if (!monsterWindow)
    {
        GdiplusShutdown(gdiplusToken);
        return 1;
    }
// ثبت میانبر خروج Ctrl + Alt + Q
    if (!RegisterHotKey(
        monsterWindow,
        1,
        MOD_CONTROL | MOD_ALT,
        'Q'
    ))
    {
        MessageBoxW(
            nullptr,
            L"Could not register the exit shortcut!",
            L"Explorer Monster",
            MB_OK | MB_ICONWARNING
        );
    }
    // ساخت DC
    screenDC = GetDC(nullptr);
    memoryDC = CreateCompatibleDC(screenDC);

    if (!screenDC || !memoryDC)
        return 1;

    // ساخت تصویر
    if (!CreateMonsterBitmap())
        return 1;

    // شروع بررسی Explorer
    SetTimer(
        monsterWindow,
        1,
        100,
        nullptr
    );

    // حلقه اصلی برنامه
    MSG msg;

    while (GetMessageW(&msg, nullptr, 0, 0) > 0)
    {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    // آزادسازی منابع
    if (oldBitmap)
        SelectObject(memoryDC, oldBitmap);

    if (monsterBitmap)
        DeleteObject(monsterBitmap);

    if (memoryDC)
        DeleteDC(memoryDC);

    if (screenDC)
        ReleaseDC(nullptr, screenDC);

    GdiplusShutdown(gdiplusToken);

    return 0;
}
