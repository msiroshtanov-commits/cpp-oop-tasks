// Практичне заняття №12. Сіроштанов Максим Володимирович, Ік-52.
// Visual Studio: створи C++ Console App, заміни вміст його .cpp цим файлом
// та запусти через Ctrl+F5. Окремі .hpp або налаштування бібліотек не потрібні.

#include <array>
#include <cmath>

namespace scene {
    const double Pi = 3.14159265358979323846;
    struct Point2 { double x, y; };
    struct Point3 { double x, y, z; };
    struct Edge { int a, b; };

    inline Point2 astroid(double t, double a) {
        const double c = std::cos(t), s = std::sin(t);
        return { a * c * c * c, a * s * s * s };
    }
    inline double wave(double t, bool ar) {
        return ar ? 0.7 * std::sin(2.0 * t) : std::sin(t);
    }

    class Cube {
    public:
        std::array<Point3, 8> vertices() const {
            return { { { -1,-1,0 },{ 1,-1,0 },{ 1,1,0 },{ -1,1,0 },
                     { -1,-1,2 },{ 1,-1,2 },{ 1,1,2 },{ -1,1,2 } } };
        }
        std::array<Edge, 12> edges() const {
            return { { { 0,1 },{ 1,2 },{ 2,3 },{ 3,0 },{ 4,5 },{ 5,6 },
                     { 6,7 },{ 7,4 },{ 0,4 },{ 1,5 },{ 2,6 },{ 3,7 } } };
        }
        static Point2 project(Point3 p) {
            const double cos30 = std::sqrt(3.0) / 2.0;
            return { cos30 * (p.x - p.y), p.z + 0.5 * (p.x + p.y) };
        }
    };

    class WalkCycle {
        int x_, step_, direction_, phase_;
    public:
        explicit WalkCycle(int start = 64, int step = 22)
            : x_(start), step_(step), direction_(1), phase_(0) {
        }
        void tick(int lo, int hi) {
            if (hi <= lo) { x_ = lo; return; }
            const int next = x_ + direction_ * step_;
            if (next >= hi) { x_ = hi; direction_ = -1; }
            else if (next <= lo) { x_ = lo; direction_ = 1; }
            else x_ = next;
            phase_ = 1 - phase_;
        }
        int x() const { return x_; }
        int direction() const { return direction_; }
        int phase() const { return phase_; }
    };
}

#include <algorithm>
#include <array>
#include <cmath>
#include <random>
#include <initializer_list>

namespace draw {
    struct XY { int x, y; };
    struct RGB8 { int r, g, b; };
    enum class Line { Solid, Dash, Dot, DashDot, DashDotDot, Clear, Inside };
    enum class Brush { Solid, Cross, DiagCross, Vertical, Clear };
    enum class Mode { Copy, Xor, NotXor };
    enum class Action { Rectangle, Ellipse, Text, Fill };
    constexpr RGB8 ink{ 25,43,59 }, paper{ 255,255,255 }, lineGray{ 150,169,183 },
        blue{ 24,84,161 }, red{ 177,49,54 }, teal{ 25,120,102 },
        fillBlue{ 219,236,250 }, fillTeal{ 220,246,239 };
    inline int pixel(double value) { return static_cast<int>(std::lround(value)); }
    constexpr int drawingWidth = 740, drawingHeight = 360;

    template<class P> void clear(P& p, int width = drawingWidth, int height = drawingHeight) {
        p.reset(paper);
        p.pen(lineGray);
        p.fill(Brush::Clear, paper);
        p.rect(0, 0, width, height);
    }
    template<class P> void astroid(P& p, bool dots) {
        constexpr int cx = drawingWidth / 2, cy = drawingHeight / 2;
        const double radius = dots ? 100.0 : 137.0;
        XY last{};
        p.pen(red, 2);
        for (int i = 0;i <= 240;++i) {
            const auto pt = scene::astroid(2.0 * scene::Pi * i / 240.0, radius);
            const XY current{ cx + pixel(pt.x),cy - pixel(pt.y) };
            if (dots) p.pixel(current.x, current.y, blue);
            else if (i) p.line(last.x, last.y, current.x, current.y);
            last = current;
        }
    }
    template<class P> void figures(P& p) {
        clear(p);
        p.pen(blue, 2);
        const wchar_t* names[] = { L"Arc",L"Chord",L"Ellipse",L"Pie",L"Polygon",L"Polyline",L"Rectangle",L"RoundRect" };
        for (int i = 0;i < 8;++i) {
            const int x = 36 + (i % 4) * 181, y = 32 + (i / 4) * 159;
            p.fill(Brush::Solid, fillBlue);
            const XY points[] = { { x,y + 76 },{ x + 23,y + 10 },{ x + 56,y + 42 },{ x + 91,y + 10 },{ x + 116,y + 76 } };
            switch (i) {
            case 0: p.arc(x, y, x + 116, y + 82, x + 116, y + 41, x, y + 41);break;
            case 1: p.chord(x, y, x + 116, y + 82, x + 116, y + 41, x, y + 41);break;
            case 2: p.ellipse(x, y + 10, x + 116, y + 74);break;
            case 3: p.pie(x, y, x + 116, y + 82, x + 116, y + 41, x + 58, y);break;
            case 4: p.poly(points, 5, true);break;
            case 5: p.poly(points, 5, false);break;
            case 6: p.rect(x, y + 5, x + 116, y + 77);break;
            case 7: p.roundRect(x, y + 5, x + 116, y + 77, 23);break;
            }
            p.text(x + 58, y + 96, names[i], true);
        }
    }
    template<class P> void cube(P& p) {
        clear(p);
        const auto project = [](scene::Point3 vertex) {
            const auto q = scene::Cube::project(vertex);
            return XY{ drawingWidth / 2 + pixel(60 * q.x),207 - pixel(60 * q.y) };
            };
        const int planeSize = 4;
        const scene::Point3 plane[] = { { -1.65,-1.65,0 },{ 1.65,-1.65,0 },{ 1.65,1.65,0 },{ -1.65,1.65,0 } };
        XY marker[planeSize];
        for (int i = 0;i < planeSize;++i) marker[i] = project(plane[i]);
        p.pen(teal); p.fill(Brush::Solid, fillTeal); p.poly(marker, planeSize, true);
        const scene::Cube model;
        const auto points = model.vertices();
        for (bool hiddenPass : {true, false}) {
            for (const auto e : model.edges()) {
                const bool hidden = (e.a == 1 && e.b == 2) || (e.a == 2 && e.b == 3) || (e.a == 2 && e.b == 6);
                if (hidden != hiddenPass) continue;
                const auto a = project(points[e.a]), b = project(points[e.b]);
                p.pen(hidden ? lineGray : blue, hidden ? 1 : 2, hidden ? Line::Dash : Line::Solid);
                p.line(a.x, a.y, b.x, b.y);
            }
        }
        p.text(drawingWidth / 2, 18, L"Каркас 3D-куба на умовній площині маркера", true);
        p.text(drawingWidth / 2, 325, L"8 вершин  /  12 ребер  /  Ізометрична проєкція", true);
    }
    template<class P> void lineStyles(P& p) {
        clear(p);
        const Line styles[] = { Line::Solid,Line::Dash,Line::Dot,Line::DashDot,Line::DashDotDot,Line::Clear,Line::Inside };
        const wchar_t* names[] = { L"Суцільна",L"Штрихова",L"Пунктирна",L"Штрих і точка",
                                 L"Штрих і дві точки",L"Невидима",L"Внутрішня рамка" };
        for (int i = 0;i < 7;++i) {
            const int y = 40 + i * 45;
            p.pen(blue, 1, styles[i]);
            if (i == 6) p.rect(268, y - 6, 699, y + 7);
            else p.line(268, y, 698, y);
            p.text(33, y - 9, names[i]);
        }
    }
    template<class P> void wave(P& p, bool dots, bool ar) {
        constexpr int width = 360, height = drawingHeight;
        clear(p, width, height);
        constexpr int left = 25, right = width - 23, mid = height / 2, amp = 112;
        p.pen(lineGray); p.line(left, mid, right + 6, mid); p.line(left, 52, left, height - 48);
        p.text(width / 2, 20, dots ? L"Пікселі — SetPixelV" : L"Перо — MoveToEx / LineTo", true);
        const double span = (ar ? 2.0 : 4.0) * scene::Pi;
        p.pen(dots ? blue : red, 2);
        int previous = mid;
        for (int x = left;x <= right;++x) {
            const double t = span * (x - left) / (right - left);
            const int y = mid - pixel(amp * scene::wave(t, ar));
            if (dots) p.pixel(x, y, blue);
            else if (x > left) p.line(x - 1, previous, x, y);
            previous = y;
        }
        p.text(left, mid + 8, L"0");
        p.text(right - 19, mid + 8, ar ? L"2π" : L"4π");
        p.text(width / 2, height - 34, ar ? L"y = 0,7 sin(2t)" : L"y = sin(t)", true);
    }
    template<class P> void walking(P& p, const scene::WalkCycle& walk) {
        clear(p);
        constexpr int ground = drawingHeight - 55;
        const int x = walk.x(), d = walk.direction();
        const bool extended = walk.phase() == 0;
        const int hip = ground - (extended ? 47 : 54), shoulder = hip - 51;
        p.pen(lineGray, 3); p.line(23, ground + 3, drawingWidth - 23, ground + 3);
        p.pen(blue, 3); p.line(x, hip, x, shoulder);
        if (extended) {
            p.line(x, hip, x - 34, ground); p.line(x, hip, x + 34, ground);
            p.line(x, shoulder + 7, x + d * 31, shoulder - 19); p.line(x, shoulder + 7, x - d * 22, shoulder + 34);
        }
        else {
            p.line(x, hip, x, ground); p.line(x, hip, x - d * 19, ground - 28);
            p.line(x, shoulder + 7, x + d * 39, shoulder + 7);
        }
        p.fill(Brush::Solid, paper);
        p.ellipse(x - 14, shoulder - 33, x + 15, shoulder - 3);
        p.rect(x - 16, shoulder - 39, x + 17, shoulder - 34);
        p.text(25, 23, L"Два кадри ходьби. Біля межі фігура змінює напрям.");
    }

    class Sketch {
        XY previous_{};
        bool hasPrevious_ = false;
    public:
        void reset() { hasPrevious_ = false; }
        template<class P> void at(P& p, bool dots, int x, int y) {
            if (dots) {
                for (int d = -6;d <= 6;d += 3)
                    if (x + d >= 1 && x + d < drawingWidth - 1 && y + d >= 1 && y + d < drawingHeight - 1)
                        p.pixel(x + d, y + d, blue);
                reset();
                return;
            }
            p.pen(red, 2);
            if (hasPrevious_) p.line(previous_.x, previous_.y, x, y);
            else p.pixel(x, y, red);
            previous_ = { x,y }; hasPrevious_ = true;
        }
    };
    template<class P> void paintAt(P& p, Action action, Brush brush, Mode mode,
        int x, int y, std::mt19937& rng) {
        std::uniform_int_distribution<int> extent(40, 115), tone(75, 210);
        const int w = extent(rng), h = extent(rng);
        const RGB8 shade{ tone(rng),tone(rng),tone(rng) };
        const int left = (std::min)(x, drawingWidth - w - 3), top = (std::min)(y, drawingHeight - h - 3);
        p.pen(blue, 2, Line::Solid, mode);
        p.fill(brush, shade);
        switch (action) {
        case Action::Rectangle: p.rect(left, top, left + w, top + h); break;
        case Action::Ellipse: p.ellipse(left, top, left + w, top + h); break;
        case Action::Text:
            p.text((std::min)(x, drawingWidth - 215), (std::min)(y, drawingHeight - 28), L"AR Viewer: базова графіка");
            break;
        case Action::Fill: p.flood(x, y); break;
        }
        p.pen(blue); // Return the drawing mode to Copy.
    }
}

#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <array>
#include <vector>
#include <cwchar>

#pragma comment(lib, "Gdi32.lib")
#pragma comment(lib, "User32.lib")
#pragma comment(lib, "Comctl32.lib")

namespace {
    COLORREF rgb(draw::RGB8 c) { return RGB(c.r, c.g, c.b); }
    const wchar_t MainClass[] = L"ARViewerPr12";
    const wchar_t SurfaceClass[] = L"ARViewerPr12Drawing";

    class Painter {
        HDC dc_;
        int left_, width_, height_;
        HPEN pen_ = nullptr;
        HBRUSH brush_ = nullptr;
        HGDIOBJ originalPen_, originalBrush_;
        HGDIOBJ originalFont_;
        int originalMode_, originalBk_;
    public:
        Painter(HDC dc, HFONT font, int left, int width, int height)
            :dc_(dc), left_(left), width_(width), height_(height),
            originalPen_(GetCurrentObject(dc, OBJ_PEN)), originalBrush_(GetCurrentObject(dc, OBJ_BRUSH)),
            originalFont_(SelectObject(dc, font)), originalMode_(SetROP2(dc, R2_COPYPEN)),
            originalBk_(SetBkMode(dc, TRANSPARENT)) {
            SetTextColor(dc_, rgb(draw::ink));
        }
        Painter(const Painter&) = delete;
        Painter& operator=(const Painter&) = delete;
        Painter(Painter&& other) noexcept
            : dc_(other.dc_), left_(other.left_), width_(other.width_), height_(other.height_),
            pen_(other.pen_), brush_(other.brush_), originalPen_(other.originalPen_),
            originalBrush_(other.originalBrush_), originalFont_(other.originalFont_),
            originalMode_(other.originalMode_), originalBk_(other.originalBk_) {
            other.dc_ = nullptr;
        }
        ~Painter() {
            if (!dc_) return;
            SelectObject(dc_, originalPen_); SelectObject(dc_, originalBrush_);
            SelectObject(dc_, originalFont_);
            if (pen_) DeleteObject(pen_);
            if (brush_) DeleteObject(brush_);
            SetROP2(dc_, originalMode_); SetBkMode(dc_, originalBk_);
        }
        void reset(draw::RGB8 c) {
            const RECT region = { left_,0,left_ + width_,height_ };
            const HBRUSH b = CreateSolidBrush(rgb(c));
            if (b) { FillRect(dc_, &region, b);DeleteObject(b); }
        }
        void pen(draw::RGB8 c, int width = 1, draw::Line style = draw::Line::Solid, draw::Mode mode = draw::Mode::Copy) {
            const int styles[] = { PS_SOLID,PS_DASH,PS_DOT,PS_DASHDOT,PS_DASHDOTDOT,PS_NULL,PS_INSIDEFRAME };
            const int modes[] = { R2_COPYPEN,R2_XORPEN,R2_NOTXORPEN };
            SetROP2(dc_, modes[static_cast<int>(mode)]);
            const HPEN next = CreatePen(styles[static_cast<int>(style)], width, rgb(c));
            if (next) {
                SelectObject(dc_, next);
                if (pen_) DeleteObject(pen_);
                pen_ = next;
            }
        }
        void fill(draw::Brush style, draw::RGB8 c) {
            HBRUSH next = nullptr;
            switch (style) {
            case draw::Brush::Clear: break;
            case draw::Brush::Solid: next = CreateSolidBrush(rgb(c));break;
            case draw::Brush::Cross: next = CreateHatchBrush(HS_CROSS, rgb(c));break;
            case draw::Brush::DiagCross: next = CreateHatchBrush(HS_DIAGCROSS, rgb(c));break;
            case draw::Brush::Vertical: next = CreateHatchBrush(HS_VERTICAL, rgb(c));break;
            }
            SelectObject(dc_, next ? reinterpret_cast<HGDIOBJ>(next) : GetStockObject(NULL_BRUSH));
            if (brush_) DeleteObject(brush_);
            brush_ = next;
        }
        void pixel(int x, int y, draw::RGB8 c) { SetPixelV(dc_, left_ + x, y, rgb(c)); }
        void line(int x, int y, int x2, int y2) { MoveToEx(dc_, left_ + x, y, nullptr);LineTo(dc_, left_ + x2, y2); }
        void rect(int x, int y, int x2, int y2) { Rectangle(dc_, left_ + x, y, left_ + x2, y2); }
        void roundRect(int x, int y, int x2, int y2, int d) { RoundRect(dc_, left_ + x, y, left_ + x2, y2, d, d); }
        void ellipse(int x, int y, int x2, int y2) { Ellipse(dc_, left_ + x, y, left_ + x2, y2); }
        void arc(int x, int y, int x2, int y2, int a, int b, int c, int d) { Arc(dc_, left_ + x, y, left_ + x2, y2, left_ + a, b, left_ + c, d); }
        void chord(int x, int y, int x2, int y2, int a, int b, int c, int d) { Chord(dc_, left_ + x, y, left_ + x2, y2, left_ + a, b, left_ + c, d); }
        void pie(int x, int y, int x2, int y2, int a, int b, int c, int d) { Pie(dc_, left_ + x, y, left_ + x2, y2, left_ + a, b, left_ + c, d); }
        void poly(const draw::XY* points, int size, bool closed) {
            std::vector<POINT> pts;
            pts.reserve(static_cast<std::size_t>(size));
            for (int i = 0;i < size;++i)pts.push_back({ left_ + points[i].x,points[i].y });
            if (closed) Polygon(dc_, pts.data(), size);
            else Polyline(dc_, pts.data(), size);
        }
        void text(int x, int y, const wchar_t* label, bool center = false) {
            const int length = static_cast<int>(std::wcslen(label));
            if (center) {
                SIZE size{};
                if (GetTextExtentPoint32W(dc_, label, length, &size)) x -= size.cx / 2;
            }
            TextOutW(dc_, left_ + x, y, label, length);
        }
        void flood(int x, int y) {
            const COLORREF target = GetPixel(dc_, left_ + x, y);
            if (target != CLR_INVALID) ExtFloodFill(dc_, left_ + x, y, target, FLOODFILLSURFACE);
        }
    };

    class Bitmap {
        HDC dc_ = nullptr;
        HBITMAP bitmap_ = nullptr;
        HGDIOBJ oldBitmap_ = nullptr;
    public:
        Bitmap() = default;
        Bitmap(const Bitmap&) = delete;
        Bitmap& operator=(const Bitmap&) = delete;
        ~Bitmap() {
            if (dc_ && oldBitmap_ && oldBitmap_ != HGDI_ERROR) SelectObject(dc_, oldBitmap_);
            if (bitmap_) DeleteObject(bitmap_);
            if (dc_) DeleteDC(dc_);
        }
        bool create(HWND owner) {
            HDC screen = GetDC(owner);
            if (!screen) return false;
            dc_ = CreateCompatibleDC(screen);
            BITMAPINFO info{};
            info.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
            info.bmiHeader.biWidth = draw::drawingWidth;
            info.bmiHeader.biHeight = -draw::drawingHeight;
            info.bmiHeader.biPlanes = 1;
            info.bmiHeader.biBitCount = 32;
            info.bmiHeader.biCompression = BI_RGB;
            void* pixels = nullptr;
            if (dc_) bitmap_ = CreateDIBSection(screen, &info, DIB_RGB_COLORS, &pixels, nullptr, 0);
            ReleaseDC(owner, screen);
            if (!bitmap_) return false;
            oldBitmap_ = SelectObject(dc_, bitmap_);
            return oldBitmap_ && oldBitmap_ != HGDI_ERROR;
        }
        HDC dc() const { return dc_; }
    };

    enum class Page : int { Pixels, Figures, Lines, Waves, Walk, Brush, Count };
    constexpr int pageCount = static_cast<int>(Page::Count);
    enum Id : int {
        Tabs = 100, PixelDraw = 110, PenDraw, PixelClear, PixelChoice,
        ShowFigures = 120, ShowCube, ShowLines, ShowSine, ShowArWave, WalkToggle,
        BrushAction = 130, BrushFill, BrushMode, BrushClear
    };
    constexpr UINT_PTR WalkTimer = 1;

    class App {
        HINSTANCE instance_;
        HWND main_ = nullptr, tabs_ = nullptr, board_ = nullptr, title_ = nullptr, status_ = nullptr, walkButton_ = nullptr;
        HWND pixelMode_ = nullptr, action_ = nullptr, fill_ = nullptr, mode_ = nullptr;
        HFONT uiFont_ = nullptr, titleFont_ = nullptr;
        bool ownUiFont_ = false, ownTitleFont_ = false, walking_ = false;
        std::array<Bitmap, pageCount> sheets_;
        std::array<std::vector<HWND>, pageCount> controls_;
        Page page_ = Page::Pixels;
        scene::WalkCycle walk_{ 64,22 };
        draw::Sketch sketch_;
        std::mt19937 rng_{ std::random_device{}() };
        static int idx(Page p) { return static_cast<int>(p); }

        HWND control(const wchar_t* klass, const wchar_t* text, DWORD style,
            int x, int y, int width, int height, int id = 0) {
            HWND hwnd = CreateWindowExW(0, klass, text, WS_CHILD | style, x, y, width, height, main_,
                reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), instance_, nullptr);
            if (hwnd) SendMessageW(hwnd, WM_SETFONT, reinterpret_cast<WPARAM>(uiFont_), FALSE);
            return hwnd;
        }
        HWND forPage(Page page, const wchar_t* klass, const wchar_t* text, DWORD style,
            int x, int y, int w, int h, int id = 0) {
            HWND hwnd = control(klass, text, style, x, y, w, h, id);
            if (hwnd) controls_[idx(page)].push_back(hwnd);
            return hwnd;
        }
        HWND button(Page p, const wchar_t* text, int y, int id) {
            return forPage(p, L"BUTTON", text, BS_PUSHBUTTON | WS_TABSTOP, 776, y, 211, 34, id);
        }
        HWND combo(Page p, const wchar_t* title, int y, int id, const wchar_t* const choices[], int n) {
            forPage(p, L"STATIC", title, SS_LEFT, 776, y, 211, 22);
            HWND hwnd = forPage(p, L"COMBOBOX", nullptr, CBS_DROPDOWNLIST | WS_TABSTOP | WS_VSCROLL, 776, y + 23, 211, 160, id);
            if (hwnd) {
                for (int i = 0;i < n;++i) SendMessageW(hwnd, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(choices[i]));
                SendMessageW(hwnd, CB_SETCURSEL, 0, 0);
            }
            return hwnd;
        }
        Painter painter(Page p, int left = 0, int width = draw::drawingWidth) {
            return Painter(sheets_[idx(p)].dc(), uiFont_, left, width, draw::drawingHeight);
        }
        void status(const wchar_t* text) { SetWindowTextW(status_, text); }
        void refresh() { InvalidateRect(board_, nullptr, FALSE); }
        int selected(HWND hwnd) const {
            const auto n = SendMessageW(hwnd, CB_GETCURSEL, 0, 0);
            return n < 0 ? 0 : static_cast<int>(n);
        }
        void plot(bool ar) {
            auto p = painter(Page::Waves, 0, 360); draw::wave(p, true, ar);
            auto q = painter(Page::Waves, 380, 360); draw::wave(q, false, ar);
        }
        void stopWalk() {
            if (walking_) { KillTimer(main_, WalkTimer); walking_ = false; }
            if (walkButton_) SetWindowTextW(walkButton_, L"Пуск");
        }
        void showPage(int i) {
            if (i < 0 || i >= pageCount) return;
            page_ = static_cast<Page>(i);
            if (page_ != Page::Walk) stopWalk();
            const wchar_t* titles[] = {
                L"Астроїда та малювання мишею",L"Графічні примітиви і креслення куба",
                L"Стилі пера Win32 GDI",L"Порівняння способів побудови графіка",
                L"Два кадри ходьби з таймером",L"Клацни на полотні, щоб намалювати або залити область" };
            const wchar_t* hints[] = {
                L"Натисни «Піксель» та «Перо», щоб накласти два контури.",
                L"Кнопка «Креслення 3D-куба» показує додаткове завдання AR Viewer.",
                L"На полотні сім стилів. Невидимий стиль не залишає сліду.",
                L"Ліворуч графік з пікселів, праворуч — з відрізків.",
                L"Натисни «Пуск», щоб почати анімацію, потім «Стоп».",
                L"Змінюй дію, пензель і режим пера праворуч від полотна." };
            for (int j = 0;j < pageCount;++j)
                for (HWND item : controls_[j]) ShowWindow(item, i == j ? SW_SHOW : SW_HIDE);
            SetWindowTextW(title_, titles[i]); status(hints[i]); refresh();
        }

        bool init() {
            uiFont_ = CreateFontW(-16, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            titleFont_ = CreateFontW(-19, 0, 0, 0, FW_SEMIBOLD, FALSE, FALSE, FALSE, DEFAULT_CHARSET, OUT_DEFAULT_PRECIS,
                CLIP_DEFAULT_PRECIS, CLEARTYPE_QUALITY, DEFAULT_PITCH, L"Segoe UI");
            ownUiFont_ = uiFont_ != nullptr; ownTitleFont_ = titleFont_ != nullptr;
            if (!uiFont_) uiFont_ = reinterpret_cast<HFONT>(GetStockObject(DEFAULT_GUI_FONT));
            if (!titleFont_) titleFont_ = uiFont_;
            tabs_ = control(WC_TABCONTROLW, L"", WS_VISIBLE | WS_TABSTOP | WS_CLIPSIBLINGS, 14, 12, 973, 31, Tabs);
            title_ = control(L"STATIC", L"", WS_VISIBLE | SS_LEFT, 14, 55, 950, 28);
            status_ = control(L"STATIC", L"", WS_VISIBLE | SS_LEFT, 14, 470, 973, 27);
            board_ = CreateWindowExW(0, SurfaceClass, nullptr, WS_CHILD | WS_VISIBLE,
                14, 91, draw::drawingWidth, draw::drawingHeight, main_, nullptr, instance_, this);
            if (!tabs_ || !title_ || !status_ || !board_) return false;
            SendMessageW(title_, WM_SETFONT, reinterpret_cast<WPARAM>(titleFont_), FALSE);
            const wchar_t* names[] = { L"Піксель і перо",L"Фігури",L"Стилі ліній",L"Синусоїди",L"Мультиплікація",L"Перо і пензель" };
            for (int i = 0;i < pageCount;++i) {
                TCITEMW item{}; item.mask = TCIF_TEXT; item.pszText = const_cast<wchar_t*>(names[i]);
                if (SendMessageW(tabs_, TCM_INSERTITEMW, i, reinterpret_cast<LPARAM>(&item)) == -1 ||
                    !sheets_[i].create(main_)) return false;
                auto p = painter(static_cast<Page>(i));draw::clear(p);
            }
            const wchar_t* sketchNames[] = { L"Точки",L"Відрізки" };
            button(Page::Pixels, L"Піксель", 91, PixelDraw); button(Page::Pixels, L"Перо", 133, PenDraw);
            button(Page::Pixels, L"Очистити", 175, PixelClear);
            pixelMode_ = combo(Page::Pixels, L"Малювання мишею", 228, PixelChoice, sketchNames, 2);
            button(Page::Figures, L"Показати фігури", 91, ShowFigures);
            button(Page::Figures, L"Креслення 3D-куба", 133, ShowCube);
            button(Page::Lines, L"Показати стилі", 91, ShowLines);
            button(Page::Waves, L"Намалювати sin(t)", 91, ShowSine);
            button(Page::Waves, L"Графік руху AR-об’єкта", 133, ShowArWave);
            walkButton_ = button(Page::Walk, L"Пуск", 91, WalkToggle);
            const wchar_t* actions[] = { L"Прямокутник",L"Еліпс",L"Текст",L"Заливка" };
            const wchar_t* fills[] = { L"Суцільна",L"Хрест",L"Діагональна",L"Вертикальна" };
            const wchar_t* modes[] = { L"Copy",L"Xor",L"NotXor" };
            action_ = combo(Page::Brush, L"Дія", 91, BrushAction, actions, 4);
            fill_ = combo(Page::Brush, L"Стиль пензля", 154, BrushFill, fills, 4);
            mode_ = combo(Page::Brush, L"Режим пера", 217, BrushMode, modes, 3);
            button(Page::Brush, L"Очистити", 289, BrushClear);
            if (!pixelMode_ || !walkButton_ || !action_ || !fill_ || !mode_)return false;
            plot(false);
            { auto p = painter(Page::Walk); draw::walking(p, walk_); }
            TabCtrl_SetCurSel(tabs_, 0);
            showPage(0);
            return true;
        }

        void command(int id) {
            switch (id) {
            case PixelDraw: { auto p = painter(Page::Pixels);draw::astroid(p, true);status(L"Внутрішню астроїду побудовано пікселями.");break; }
            case PenDraw: { auto p = painter(Page::Pixels);draw::astroid(p, false);status(L"Зовнішню астроїду побудовано відрізками.");break; }
            case PixelClear: { auto p = painter(Page::Pixels);draw::clear(p);sketch_.reset();status(L"Полотно очищено.");break; }
            case ShowFigures: { auto p = painter(Page::Figures);draw::figures(p);status(L"Показано вісім графічних примітивів.");break; }
            case ShowCube: { auto p = painter(Page::Figures);draw::cube(p);status(L"Креслення куба: 8 вершин, 12 ребер. Площина маркера умовна.");break; }
            case ShowLines: { auto p = painter(Page::Lines);draw::lineStyles(p);status(L"Показано сім стилів пера.");break; }
            case ShowSine: plot(false);status(L"Базовий графік y = sin(t), t від 0 до 4π.");break;
            case ShowArWave: plot(true);status(L"Графік вертикального руху y = 0,7 sin(2t), t від 0 до 2π.");break;
            case WalkToggle:
                if (walking_) { stopWalk();status(L"Анімацію зупинено."); }
                else if (SetTimer(main_, WalkTimer, 500, nullptr)) {
                    walking_ = true;SetWindowTextW(walkButton_, L"Стоп");status(L"Таймер перемальовує фігуру кожні 500 мс.");
                }
                else status(L"Не вдалося запустити таймер.");
                break;
            case BrushClear: { auto p = painter(Page::Brush);draw::clear(p);status(L"Полотно очищено.");break; }
            default:return;
            }
            refresh();
        }

        void sketchAt(int x, int y) {
            if (x <= 0 || y <= 0 || x >= draw::drawingWidth - 1 || y >= draw::drawingHeight - 1) return;
            if (page_ == Page::Pixels) {
                auto p = painter(Page::Pixels);sketch_.at(p, selected(pixelMode_) == 0, x, y);
            }
            else if (page_ == Page::Brush) {
                auto p = painter(Page::Brush);
                draw::paintAt(p, static_cast<draw::Action>(selected(action_)),
                    static_cast<draw::Brush>(selected(fill_)), static_cast<draw::Mode>(selected(mode_)), x, y, rng_);
            }
            else return;
            refresh();
        }
        LRESULT mainMessage(HWND window, UINT msg, WPARAM w, LPARAM l) {
            switch (msg) {
            case WM_CREATE:return init() ? 0 : -1;
            case WM_COMMAND:
                if (HIWORD(w) == CBN_SELCHANGE && LOWORD(w) == PixelChoice)sketch_.reset();
                if (HIWORD(w) == BN_CLICKED)command(LOWORD(w));
                return 0;
            case WM_NOTIFY:
                if (l) {
                    const auto* header = reinterpret_cast<const NMHDR*>(l);
                    if (header->hwndFrom == tabs_ && header->code == TCN_SELCHANGE)
                        showPage(TabCtrl_GetCurSel(tabs_));
                }
                return 0;
            case WM_TIMER:
                if (w == WalkTimer && walking_ && page_ == Page::Walk) {
                    walk_.tick(48, draw::drawingWidth - 48);
                    { auto p = painter(Page::Walk); draw::walking(p, walk_); }
                    refresh();
                }
                return 0;
            case WM_DESTROY:stopWalk();PostQuitMessage(0);return 0;
            default:return DefWindowProcW(window, msg, w, l);
            }
        }
        LRESULT boardMessage(HWND window, UINT msg, WPARAM w, LPARAM l) {
            switch (msg) {
            case WM_PAINT: {
                PAINTSTRUCT paint{};
                HDC dc = BeginPaint(window, &paint);
                HDC memory = sheets_[idx(page_)].dc();
                if (memory) BitBlt(dc, 0, 0, draw::drawingWidth, draw::drawingHeight, memory, 0, 0, SRCCOPY);
                EndPaint(window, &paint);return 0;
            }
            case WM_ERASEBKGND:return 1;
            case WM_LBUTTONDOWN:sketchAt(GET_X_LPARAM(l), GET_Y_LPARAM(l));return 0;
            default:return DefWindowProcW(window, msg, w, l);
            }
        }
        static App* route(HWND window, UINT msg, LPARAM l) {
            if (msg == WM_NCCREATE) {
                auto* cs = reinterpret_cast<CREATESTRUCTW*>(l);
                auto* app = static_cast<App*>(cs->lpCreateParams);
                SetWindowLongPtrW(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
                return app;
            }
            return reinterpret_cast<App*>(GetWindowLongPtrW(window, GWLP_USERDATA));
        }
        static LRESULT CALLBACK mainProc(HWND window, UINT msg, WPARAM w, LPARAM l) {
            App* app = route(window, msg, l);
            if (app && msg == WM_NCCREATE)app->main_ = window;
            return app ? app->mainMessage(window, msg, w, l) : DefWindowProcW(window, msg, w, l);
        }
        static LRESULT CALLBACK boardProc(HWND window, UINT msg, WPARAM w, LPARAM l) {
            App* app = route(window, msg, l);
            return app ? app->boardMessage(window, msg, w, l) : DefWindowProcW(window, msg, w, l);
        }
    public:
        explicit App(HINSTANCE instance) :instance_(instance) {}
        ~App() {
            if (ownTitleFont_)DeleteObject(titleFont_);
            if (ownUiFont_)DeleteObject(uiFont_);
        }
        bool open(int show) {
            INITCOMMONCONTROLSEX icc{ sizeof(INITCOMMONCONTROLSEX),ICC_TAB_CLASSES };
            if (!InitCommonControlsEx(&icc))return false;
            WNDCLASSW mainInfo{};
            mainInfo.hInstance = instance_;mainInfo.lpszClassName = MainClass;
            mainInfo.lpfnWndProc = mainProc;
            mainInfo.hCursor = LoadCursorW(nullptr, IDC_ARROW);
            mainInfo.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
            WNDCLASSW boardInfo = mainInfo;
            boardInfo.lpszClassName = SurfaceClass;boardInfo.lpfnWndProc = boardProc;
            boardInfo.hCursor = LoadCursorW(nullptr, IDC_CROSS);
            boardInfo.hbrBackground = nullptr;
            if (!RegisterClassW(&boardInfo) || !RegisterClassW(&mainInfo))return false;
            constexpr DWORD style = WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_MINIMIZEBOX | WS_CLIPCHILDREN;
            RECT rect{ 0,0,1002,509 };AdjustWindowRectEx(&rect, style, FALSE, 0);
            HWND window = CreateWindowExW(0, MainClass, L"AR Viewer — Практичне заняття №12 — Сіроштанов Максим, Ік-52",
                style, CW_USEDEFAULT, CW_USEDEFAULT, rect.right - rect.left, rect.bottom - rect.top,
                nullptr, nullptr, instance_, this);
            if (!window)return false;
            ShowWindow(window, show);UpdateWindow(window);return true;
        }
    };

    int runApp(HINSTANCE instance, int show) {
        try {
            App app(instance);
            if (app.open(show)) {
                MSG msg{};
                BOOL result = 0;
                while ((result = GetMessageW(&msg, nullptr, 0, 0)) > 0) {
                    TranslateMessage(&msg);DispatchMessageW(&msg);
                }
                return result < 0 ? 1 : static_cast<int>(msg.wParam);
            }
        }
        catch (...) {}
        MessageBoxW(nullptr, L"Не вдалося відкрити графічне вікно.", L"AR Viewer", MB_OK | MB_ICONERROR);
        return 1;
    }

} // namespace

// Точка входу для шаблону Visual Studio «Консольное приложение» (C++).
int main() {
    return runApp(GetModuleHandleW(nullptr), SW_SHOWNORMAL);
}

// Ця точка входу дає змогу також зібрати файл як графічний проєкт Windows.
int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, LPWSTR, int show) {
    return runApp(instance, show);
}
