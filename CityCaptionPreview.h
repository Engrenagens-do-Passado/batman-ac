#pragma once
#include <HelenHook/CaptionCue.h>
#include <HelenHook/CaptionFrame.h>
#include <HelenHook/ArkhamCaptionStyle.h>
#include <d3d9.h>
#include <filesystem>
#include <mutex>
#include <optional>

namespace helen {
    class CommandDispatcher;

    /** @brief Opt-in City visual test. Never substitutes or suppresses a live gameplay subtitle. */
    class CityCaptionPreview final {
        /** @brief The callback runs on the render thread after the verified pack has been prepared. */
        inline static CityCaptionPreview* Session{};
        /** @brief Serialize multiple swap chains and retain only one rendered image. */
        std::mutex Gate;
        /** @brief One explicitly labeled test line from the local City catalog. */
        CaptionCue Cue;
        /** @brief Apply the same reference size, opacity and identity policy as the gameplay panels. */
        ArkhamCaptionStyle Presentation;
        /** @brief One frame per viewport, owned independently of the device and the COM apartment. */
        std::optional<CaptionFrame> Panel;
        /** @brief Back buffer width used by the cached frame. */
        unsigned Width{};
        /** @brief Back buffer height used by the cached frame. */
        unsigned Height{};
        /** @brief Disable a broken preview after reporting its first error. */
        bool Failed{};

    public:
        /** @brief Validate all five choices and the event identity before publishing a callback target. */
        CityCaptionPreview(const std::filesystem::path& database, const CommandDispatcher& settings);
        /** @brief Detach only after the D3D9 hooks are removed. */
        ~CityCaptionPreview();
        /** @brief Refresh the test frame on a resolution change and draw it on the real back buffer. */
        static void Present(IDirect3DDevice9& device) noexcept;

    private:
        /** @brief Keep the DirectWrite renderer on the calling thread and balance COM for this frame. */
        void Paint(unsigned width, unsigned height);
    };
}
