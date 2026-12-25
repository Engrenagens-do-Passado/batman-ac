#pragma once
#include <windows.h>
#include <array>

namespace helen {
    /** @brief UnhobbleX 0.0.2 public Live v1 client restricted to the current City process on Proton. */
    class CityPhysX final {
        /** @brief A successful request never changes the CPU worker count or selects experimental effects. */
        static constexpr DWORD Size = 80;
        /** @brief Stable snapshots contain 20 little-endian words including the documented request slot. */
        using Snapshot = std::array<DWORD, Size / sizeof(DWORD)>;
        /** @brief Live v1 offsets from the release's public par_live.h and unhobblex_live.py. */
        enum Field { Sequence, Magic, Version, Bytes, Process, High, Low, Game, Hook, Processor,
                     Locked, Mode, Highest, Threads, Limit, Frames, Calls, Echo, Result, Request };
        /** @brief Exclusive mapping of the local game's public control view, never another process's channel. */
        volatile DWORD* View{};
        /** @brief The last consistent publication for the current live session. */
        Snapshot Last{};
        /** @brief Monotonic time of the last new sequence. Stale views cannot accept requests. */
        ULONGLONG Updated{};
        /** @brief Nonzero only while waiting for the loader to acknowledge our own request. */
        DWORD Pending{};
        /** @brief Deadline for reporting a delayed request without retrying a possibly pending change. */
        ULONGLONG Deadline{};

    public:
        /** @brief Explicit states prevent a missing, stale or locked controller from appearing as Original. */
        enum class State { Unavailable, Original, Parallel, Applying, Unconfirmed, Rejected };
        /** @brief No system resources are acquired until the menu requests live information. */
        CityPhysX() = default;
        /** @brief The loader owns the section, this client owns only its mapped view. */
        ~CityPhysX();
        /** @brief A writable control view has exactly one owner. */
        CityPhysX(const CityPhysX&) = delete;
        /** @brief Disallow transferring a view with pending requests by assignment. */
        CityPhysX& operator=(const CityPhysX&) = delete;
        /** @brief Poll one publication without waiting on the game or simulation threads. */
        State Read() noexcept;
        /** @brief Submit Off or Exact only if the loader advertises both modes and the channel is idle. */
        bool Select(bool parallel) noexcept;

    private:
        /** @brief Bind only a unique live file for the current PID in Wine's numeric runtime directory. */
        bool Connect() noexcept;
    };
}
