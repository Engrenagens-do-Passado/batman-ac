#include "CityPhysX.h"
#include <HelenHook/Log.h>
#include <cwchar>

helen::CityPhysX::~CityPhysX() {
    if (View) { UnmapViewOfFile(const_cast<DWORD*>(View)); }
}

bool helen::CityPhysX::Connect() noexcept {
    wchar_t directory[64]{};
    const DWORD length = GetEnvironmentVariableW(L"PXPAR_LIVE_DIR", directory, 64);
    if (length <= 10 || length >= 64 || wcsncmp(directory, L"/run/user/", 10) != 0 ||
        wcsspn(directory + 10, L"0123456789") != length - 10) { return false; }
    wchar_t path[MAX_PATH]{};
    swprintf_s(path, L"Z:\\run\\user\\%s\\UnhobbleX-Live-v1-%lu-????????????????.shm",
               directory + 10, GetCurrentProcessId());
    WIN32_FIND_DATAW item{};
    HANDLE search = FindFirstFileW(path, &item);
    if (search == INVALID_HANDLE_VALUE) { return false; }
    WIN32_FIND_DATAW other{};
    const bool unique = !FindNextFileW(search, &other) && GetLastError() == ERROR_NO_MORE_FILES;
    FindClose(search);
    if (!unique || item.nFileSizeHigh || item.nFileSizeLow != Size ||
        item.dwFileAttributes & (FILE_ATTRIBUTE_DIRECTORY | FILE_ATTRIBUTE_REPARSE_POINT)) { return false; }
    swprintf_s(path, L"Z:\\run\\user\\%s\\%s", directory + 10, item.cFileName);
    const HANDLE file = CreateFileW(path, GENERIC_READ | GENERIC_WRITE,
        FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
    if (file == INVALID_HANDLE_VALUE) { return false; }
    HANDLE mapping = CreateFileMappingW(file, nullptr, PAGE_READWRITE, 0, 0, nullptr);
    CloseHandle(file);
    if (!mapping) { return false; }
    View = static_cast<volatile DWORD*>(MapViewOfFile(mapping, FILE_MAP_READ | FILE_MAP_WRITE, 0, 0, Size));
    CloseHandle(mapping);
    return View != nullptr;
}

helen::CityPhysX::State helen::CityPhysX::Read() noexcept {
    if (!View && !Connect()) { return State::Unavailable; }
    const ULONGLONG now = GetTickCount64();
    const DWORD seq = View[Sequence];
    if (seq && !(seq & 1) && seq != Last[Sequence]) {
        Snapshot snapshot{};
        MemoryBarrier();
        for (size_t i = 0; i < snapshot.size(); ++i) { snapshot[i] = View[i]; }
        MemoryBarrier();
        if (seq == View[Sequence] && seq == snapshot[Sequence]) {
            if (snapshot[Magic] != 0x564c5855 || snapshot[Version] != 1 || snapshot[Bytes] != Size ||
                snapshot[Game] != 7 || snapshot[Process] != GetCurrentProcessId() ||
                (Last[Sequence] && (Last[High] != snapshot[High] || Last[Low] != snapshot[Low]))) {
                return State::Unavailable;
            }
            if (Last[Sequence]) { Updated = now; }
            Last = snapshot;
        }
    }
    if (!Updated || now - Updated > 1200 || !Last[Hook] || (Last[Processor] & 0x103) != 0x100 ||
        Last[Locked] || Last[Highest] < 1 || Last[Mode] > 1) { return State::Unavailable; }
    if (Pending) {
        if (Last[Echo] != Pending || View[Request]) {
            return now > Deadline ? State::Unconfirmed : State::Applying;
        }
        const DWORD wanted = ((Pending >> 8) & 0xff) - 1;
        Pending = 0;
        if (Last[Result] || Last[Mode] != wanted) { return State::Rejected; }
        Logf(L"[remaster] PhysX acknowledged mode=%lu threads=%lu", Last[Mode], Last[Threads]);
    }
    return Last[Mode] ? State::Parallel : State::Original;
}

bool helen::CityPhysX::Select(bool parallel) noexcept {
    const State state = Read();
    if (state != State::Original && state != State::Parallel) { return false; }
    if (parallel == (state == State::Parallel)) { return true; }
    const DWORD token = ((Last[Echo] >> 16) % 65535) + 1;
    const DWORD command = (token << 16) | (parallel ? 0x200u : 0x100u);
    if (InterlockedCompareExchange(reinterpret_cast<volatile LONG*>(View + Request),
                                   static_cast<LONG>(command), 0)) { return false; }
    Pending = command;
    Deadline = GetTickCount64() + 2000;
    return true;
}
