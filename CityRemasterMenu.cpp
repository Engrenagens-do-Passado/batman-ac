#include "CityRemasterMenu.h"
#include "../HelenBatmanOrigins/OriginsCaptions.h"
#include <HelenHook/Log.h>
#include <HelenHook/CommandDispatcher.h>
#include <commctrl.h>
#include <stdexcept>
#include <cwchar>

#pragma comment(lib, "comctl32.lib")

namespace {
    /** @brief Contiguous IDs reserved for this window's menu, separate from all control notifications. */
    enum Control : unsigned { Original = 0x6710, Parallel, Preview, Name, Color, FirstSize, FirstOpacity = FirstSize + 6,
                              End = FirstOpacity + 5 };
}

helen::CityRemasterMenu::CityRemasterMenu(OriginsCaptions& captions, CommandDispatcher& settings, int size, int background, bool names, bool colors)
    : Captions(captions), Settings(settings), Size(size), Background(background), Names(names), Colors(colors) {}

helen::CityRemasterMenu::~CityRemasterMenu() {
    if (Current == this) { Current = nullptr; }
    if (Timer) { KillTimer(nullptr, Timer); }
    if (Window && IsWindow(Window)) { RemoveWindowSubclass(Window, Dispatch, 1); }
    if (Button && IsWindow(Button)) {
        RemoveWindowSubclass(Button, Dispatch, 1);
        DestroyWindow(Button);
    }
    if (Bar && IsMenu(Bar)) { DestroyMenu(Bar); }
}

void helen::CityRemasterMenu::Start() {
    if (Current) { throw std::logic_error("Duplicate Remaster session"); }
    Timer = SetTimer(nullptr, 0, 25, Tick);
    if (!Timer) { throw std::runtime_error("Cannot start City menu timer"); }
    Current = this;
    Logf(L"[remaster] UI timer thread=%lu", GetCurrentThreadId());
}

BOOL CALLBACK helen::CityRemasterMenu::Find(HWND window, LPARAM context) {
    if (!IsWindowVisible(window) || GetWindow(window, GW_OWNER) || GetMenu(window)) { return TRUE; }
    wchar_t title[128]{};
    GetWindowTextW(window, title, 128);
    if (!wcsstr(title, L"Batman: Arkham City") || !wcsstr(title, L"DX9")) { return TRUE; }
    *reinterpret_cast<HWND*>(context) = window;
    return FALSE;
}

void CALLBACK helen::CityRemasterMenu::Tick(HWND, UINT, UINT_PTR timer, DWORD) {
    if (!Current || timer != Current->Timer) { return; }
    auto& menu = *Current;
    // City can consume key messages before window dispatch. Use the UI thread's
    // own keyboard state and keep title placement and mode checks at 5 Hz.
    const bool focused = menu.Window && GetForegroundWindow() == menu.Window && IsWindowVisible(menu.Button);
    const bool pressed = focused && GetKeyState(VK_F10) < 0;
    const bool open = pressed && !menu.MenuKeyDown && !menu.Tracking &&
        GetKeyState(VK_SHIFT) >= 0 && GetKeyState(VK_CONTROL) >= 0 && GetKeyState(VK_MENU) >= 0;
    menu.MenuKeyDown = pressed;
    if (open) { menu.Open(true); }
    const ULONGLONG now = GetTickCount64();
    if (now < menu.NextRefresh) { return; }
    menu.NextRefresh = now + 200;
    if (!menu.Window) {
        HWND window{};
        EnumThreadWindows(GetCurrentThreadId(), Find, reinterpret_cast<LPARAM>(&window));
        if (!window) { return; }
        if (!menu.Attach(window)) {
            Logf(L"[remaster] Cannot attach City menu, error=%lu", GetLastError());
            KillTimer(nullptr, timer);
            menu.Timer = 0;
            return;
        }
        Log(L"[remaster] City window menu ready");
        menu.Refresh();
    }
    if (!menu.Tracking) { menu.Place(); }
    const auto state = menu.Physics.Read();
    if (state != menu.Status) {
        menu.Status = state;
        Logf(L"[remaster] PhysX state=%u", static_cast<unsigned>(state));
        menu.Refresh();
    }
}

bool helen::CityRemasterMenu::Attach(HWND window) {
    Bar = CreatePopupMenu();
    if (!Bar) { return false; }
    HMENU root = Bar;
    Text = CreatePopupMenu();
    if (!Text) { return false; }
    if (!AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(Text), L"Legendas e acessibilidade")) {
        DestroyMenu(Text);
        return false;
    }
    if (!AppendMenuW(root, MF_STRING, Preview, L"Ver exemplo de legenda   (6 s)") ||
        !AppendMenuW(root, MF_SEPARATOR, 0, nullptr)) { return false; }
    Modes = CreatePopupMenu();
    if (!Modes) { return false; }
    if (!AppendMenuW(root, MF_POPUP, reinterpret_cast<UINT_PTR>(Modes), L"Desempenho   /   PhysX na CPU")) {
        DestroyMenu(Modes);
        return false;
    }
    if (!AppendMenuW(Modes, MF_STRING, Original, L"Original    |    Usa o processamento do jogo") ||
        !AppendMenuW(Modes, MF_STRING, Parallel, L"Paralelo    |    Divide o trabalho entre n\u00facleos") ||
        !AppendMenuW(Modes, MF_SEPARATOR, 0, nullptr) ||
        !AppendMenuW(Modes, MF_GRAYED, 0, L"Requer efeitos PhysX ativos na CPU") ||
        !AppendMenuW(Text, MF_STRING, Name, L"Mostrar o nome de quem fala") ||
        !AppendMenuW(Text, MF_STRING, Color, L"Diferenciar falantes por cor") ||
        !AppendMenuW(Text, MF_SEPARATOR, 0, nullptr)) { return false; }
    constexpr const wchar_t* sizes[]{L"20", L"24", L"28", L"32", L"40", L"48"};
    wchar_t label[80]{};
    for (unsigned i = 0; i < 6; ++i) {
        swprintf_s(label, L"Tamanho da letra    |    %s px em 720p", sizes[i]);
        if (!AppendMenuW(Text, MF_STRING, FirstSize + i, label)) { return false; }
    }
    if (!AppendMenuW(Text, MF_SEPARATOR, 0, nullptr)) { return false; }
    for (unsigned i = 0; i <= 4; ++i) {
        swprintf_s(label, L"Opacidade do fundo    |    %u%%", i * 25);
        if (!AppendMenuW(Text, MF_STRING, FirstOpacity + i, label)) { return false; }
    }
    Button = CreateWindowExW(WS_EX_TOOLWINDOW | WS_EX_NOACTIVATE, L"BUTTON", L"Helen's Remaster",
        WS_POPUP | BS_PUSHBUTTON, 0, 0, 0, 0, window, nullptr, GetModuleHandleW(nullptr), nullptr);
    if (!Button || !SetWindowSubclass(Button, Dispatch, 1, reinterpret_cast<DWORD_PTR>(this))) { return false; }
    SendMessageW(Button, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), FALSE);
    if (!SetWindowSubclass(window, Dispatch, 1, reinterpret_cast<DWORD_PTR>(this))) { return false; }
    Window = window;
    Logf(L"[remaster] restored size=%d background=%d names=%d colors=%d", Size, Background, Names, Colors);
    return true;
}

void helen::CityRemasterMenu::Place() {
    RECT frame{};
    POINT origin{};
    if (!IsWindow(Window) || !IsWindow(Button) || !IsWindowVisible(Window) || IsIconic(Window) ||
        !GetWindowRect(Window, &frame) || !ClientToScreen(Window, &origin) ||
        origin.y - frame.top < 18 || frame.right - frame.left < 550) {
        if (IsWindowVisible(Button)) { ShowWindow(Button, SW_HIDE); }
        return;
    }
    const int left = frame.right - 245;
    const int top = frame.top + 1;
    const int height = origin.y - top - 1;
    RECT old{};
    if (!IsWindowVisible(Button) || !GetWindowRect(Button, &old) || old.left != left || old.top != top ||
        old.bottom - old.top != height) {
        SetWindowPos(Button, HWND_TOP, left, top, 135, height, SWP_NOACTIVATE | SWP_SHOWWINDOW);
    }
}

void helen::CityRemasterMenu::Refresh() {
    using State = CityPhysX::State;
    const bool ready = Status == State::Original || Status == State::Parallel;
    for (const unsigned id : {Original, Parallel}) {
        EnableMenuItem(Modes, id, ready ? MF_ENABLED : MF_GRAYED);
        const bool selected = id == Original ? Status == State::Original : Status == State::Parallel;
        CheckMenuItem(Modes, id, selected ? MF_CHECKED : MF_UNCHECKED);
    }
    const wchar_t* title = L"Desempenho   /   PhysX indispon\u00edvel";
    if (Status == State::Original) { title = L"Desempenho   /   PhysX original"; }
    else if (Status == State::Parallel) { title = L"Desempenho   /   PhysX paralelo"; }
    else if (Status == State::Applying) { title = L"Desempenho   /   Aplicando..."; }
    else if (Status == State::Rejected || Status == State::Unconfirmed) { title = L"Desempenho   /   Sem confirma\u00e7\u00e3o"; }
    MENUITEMINFOW item{};
    item.cbSize = sizeof(item);
    item.fMask = MIIM_STRING;
    item.dwTypeData = const_cast<wchar_t*>(title);
    SetMenuItemInfoW(Bar, 3, TRUE, &item);
    CheckMenuItem(Text, Name, Names ? MF_CHECKED : MF_UNCHECKED);
    CheckMenuItem(Text, Color, Names && Colors ? MF_CHECKED : MF_UNCHECKED);
    EnableMenuItem(Text, Color, Names ? MF_ENABLED : MF_GRAYED);
    CheckMenuRadioItem(Text, FirstSize, FirstSize + 5, FirstSize + Size, MF_BYCOMMAND);
    CheckMenuRadioItem(Text, FirstOpacity, FirstOpacity + 4, FirstOpacity + Background, MF_BYCOMMAND);
    InvalidateRect(Button, nullptr, FALSE);
}

void helen::CityRemasterMenu::Apply(unsigned command) {
    if (command == Preview) {
        if (!Captions.Preview()) {
            MessageBoxW(Window, L"Pr\u00e9via indispon\u00edvel. Tente novamente quando n\u00e3o houver uma fala na tela.",
                        L"Helen's Remaster", MB_OK | MB_ICONINFORMATION);
        }
        return;
    }
    if (command == Original || command == Parallel) {
        if (!Physics.Select(command == Parallel)) { Log(L"[remaster] PhysX command unavailable or busy"); }
        Status = Physics.Read();
    } else {
        const int size = command >= FirstSize && command < FirstOpacity ? static_cast<int>(command - FirstSize) : Size;
        const int background = command >= FirstOpacity ? static_cast<int>(command - FirstOpacity) : Background;
        const bool names = command == Name ? !Names : Names;
        const bool colors = command == Color && names ? !Colors : Colors;
        Captions.ChangeStyle(ArkhamCaptionStyle(size, background, names, colors));
        const bool saved = command == Name || command == Color
            ? Settings.TrySetIntPair("city.names", names, "city.colors", colors)
            : Settings.TrySetIntPair("city.size", size, "city.background", background);
        if (!saved) {
            Captions.ChangeStyle(ArkhamCaptionStyle(Size, Background, Names, Colors));
            throw std::runtime_error("Failed to save City caption settings");
        }
        Size = size;
        Background = background;
        Names = names;
        Colors = colors;
        Captions.Preview();
        Logf(L"[remaster] caption size=%d background=%d names=%d colors=%d", Size, Background, Names, Colors);
    }
    Refresh();
}

void helen::CityRemasterMenu::Open(bool keyboard) {
    RECT rect{};
    if (Tracking || !Button || !IsWindowVisible(Button) || !GetWindowRect(Button, &rect)) { return; }
    Tracking = true;
    if (keyboard) { Log(L"[remaster] keyboard menu activated"); }
    if (keyboard) { PostMessageW(Button, WM_KEYDOWN, VK_DOWN, 0); }
    const UINT selected = TrackPopupMenu(Bar, TPM_RETURNCMD | TPM_NONOTIFY | TPM_RIGHTALIGN |
        TPM_LEFTBUTTON, rect.right, rect.bottom, 0, Button, nullptr);
    Tracking = false;
    if (selected >= Original && selected < End) {
        try { Apply(selected); }
        catch (const std::exception& error) {
            Logf(L"[remaster] menu change failed: %hs", error.what());
            MessageBoxW(Window, L"N\u00e3o foi poss\u00edvel concluir o ajuste. Confira as configura\u00e7\u00f5es de legenda.",
                        L"Helen's Remaster", MB_OK | MB_ICONERROR);
        }
    }
}

LRESULT CALLBACK helen::CityRemasterMenu::Dispatch(HWND window, UINT message, WPARAM w, LPARAM l,
                                                   UINT_PTR id, DWORD_PTR context) {
    auto& menu = *reinterpret_cast<CityRemasterMenu*>(context);
    if (message == WM_NCDESTROY) {
        RemoveWindowSubclass(window, Dispatch, id);
        if (window == menu.Button) { menu.Button = nullptr; }
        if (window == menu.Window) { menu.Window = nullptr; }
        if (menu.Timer) { KillTimer(nullptr, menu.Timer); menu.Timer = 0; }
    } else if (window == menu.Window) {
        if (message == WM_SYSCOMMAND && (w & 0xfff0) == SC_KEYMENU && !l && !menu.MenuKeyDown && !menu.Tracking && IsWindowVisible(menu.Button)) {
            menu.Open(true);
            return 0;
        }
    } else if (message == WM_MOUSEACTIVATE) {
        return MA_NOACTIVATE;
    } else if (message == WM_LBUTTONDOWN || message == BM_CLICK) {
        menu.Open(message == BM_CLICK);
        return 0;
    }
    return DefSubclassProc(window, message, w, l);
}
