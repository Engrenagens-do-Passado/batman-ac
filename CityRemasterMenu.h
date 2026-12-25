#pragma once

#include "CityPhysX.h"


namespace helen {
    class OriginsCaptions;
    class CommandDispatcher;

    /** @brief Windowed City menu owned by the active live subtitle pack and the game's UI thread. */
    class CityRemasterMenu final {
        /** @brief Single UI registration for this game's single active caption session. */
        inline static CityRemasterMenu* Current{};
        /** @brief Native session to repaint after changes, including a line already visible. */
        OriginsCaptions& Captions;
        /** @brief Save only the verified City caption settings through the host's existing JSON transactions. */
        CommandDispatcher& Settings;
        /** @brief Verified CPU mode provider. It never controls the game's PhysX quality level. */
        CityPhysX Physics;
        /** @brief Last reported state, used to avoid redrawing the bar on every timer tick. */
        CityPhysX::State Status = CityPhysX::State::Unavailable;
        /** @brief Window attached only after the game creates its visible DX9 viewport. */
        HWND Window{};
        /** @brief Root menu owns all nested popups once attached. */
        HMENU Bar{};
        /** @brief Owned title button, outside the D3D client so UE3 sizing calculations stay unchanged. */
        HWND Button{};
        /** @brief Keep the popup owner stable for the duration of native menu tracking. */
        bool Tracking{};
        /** @brief Prevent a held menu key from reopening a dismissed popup. */
        bool MenuKeyDown{};
        /** @brief Refresh window bounds and performance mode independently of keyboard input. */
        ULONGLONG NextRefresh{};
        /** @brief Popup holding only the two supported algorithms. */
        HMENU Modes{};
        /** @brief Caption options in the same units as the verified live profile. */
        HMENU Text{};
        /** @brief UI thread timer for initial window discovery and nonblocking acknowledgements. */
        UINT_PTR Timer{};
        /** @brief Index into the six supported caption heights. */
        int Size;
        /** @brief Backplate opacity in quarters. */
        int Background;
        /** @brief Show only verified speaker names. */
        bool Names;
        /** @brief Preserve the color preference while names are hidden. */
        bool Colors;
    public:
        /** @brief Borrow a validated live caption owner, without creating windows during DLL initialization. */
        CityRemasterMenu(OriginsCaptions& captions, CommandDispatcher& settings, int size, int background, bool names, bool colors);
        /** @brief Unregister callbacks before the caption session ends. */
        ~CityRemasterMenu();
        /** @brief Ownership of window resources cannot be copied. */
        CityRemasterMenu(const CityRemasterMenu&) = delete;
        /** @brief Ownership of active message callbacks cannot be reassigned. */
        CityRemasterMenu& operator=(const CityRemasterMenu&) = delete;
        /** @brief Start on the first DirectInput request, after the City pack has passed admission. */
        void Start();

    private:
        /** @brief Find only the verified game window on this process's input thread. */
        static BOOL CALLBACK Find(HWND window, LPARAM context);
        /** @brief Poll the live interface on the UI thread, independently of back-buffer presentation. */
        static void CALLBACK Tick(HWND, UINT, UINT_PTR timer, DWORD);
        /** @brief Consume only menu commands explicitly created by this module. */
        static LRESULT CALLBACK Dispatch(HWND window, UINT message, WPARAM w, LPARAM l, UINT_PTR id, DWORD_PTR context);
        /** @brief Populate and install the native menu without displacing menus belonging to other components. */
        bool Attach(HWND window);
        /** @brief Display only acknowledged modes and mark controls unavailable when the live link is stale. */
        void Refresh();
        /** @brief Follow the window title without changing the game client size or stealing focus. */
        void Place();
        /** @brief Update one preference per command, rejecting unavailable mode changes. */
        void Apply(unsigned command);
        /** @brief Use the same native menu for title-button activation and standard window menu navigation. */
        void Open(bool keyboard);
    };
}
