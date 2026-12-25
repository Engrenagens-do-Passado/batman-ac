#include "CityCaptionPreview.h"
#include <HelenHook/CaptionCatalog.h>
#include <HelenHook/CaptionRenderer.h>
#include <HelenHook/CommandDispatcher.h>
#include <HelenHook/D3d9CaptionPanel.h>
#include <HelenHook/Log.h>
#include <wrl/client.h>
#include <system_error>

namespace {
    /** @brief Read only the preview pack's bounded numeric choices. Missing values are configuration errors. */
    int Choice(const helen::CommandDispatcher& settings, const char* key, int minimum, int maximum) {
        const auto value = settings.TryGetInt(key);
        if (!value || *value < minimum || *value > maximum) { throw std::invalid_argument(key); }
        return *value;
    }

    /** @brief Resolve one known, single-phrase event and label it as a preview even when names are hidden. */
    helen::CaptionCue Sample(const std::filesystem::path& file, int language) {
        const char* locale = language == 1 ? "pt-BR" : "en";
        const auto tracks = helen::CaptionCatalog::ReadTriggered(file, "batman-arkham-city", "steam-3718300", locale);
        const auto& lines = tracks.at(L"dialogue:Church_B1_Ch2.upk#4697");
        if (lines.size() != 1 || !lines.front().Speaker) { throw std::runtime_error("Unexpected City sample"); }
        helen::CaptionCue line = lines.front();
        line.Text.insert(0, language == 1 ? L"[PR\u00c9VIA] " : L"[PREVIEW] ");
        return line;
    }

}

helen::CityCaptionPreview::CityCaptionPreview(const std::filesystem::path& database, const CommandDispatcher& settings)
    : Cue(Sample(database, Choice(settings, "city.captionLanguage", 1, 2))),
      Presentation(Choice(settings, "city.size", 0, 5), Choice(settings, "city.background", 0, 4),
                   Choice(settings, "city.names", 0, 1),
                   Choice(settings, "city.names", 0, 1) ? Choice(settings, "city.colors", 0, 1) : 0) {
    if (Session) { throw std::logic_error("Duplicate City preview"); }
    Session = this;
}

helen::CityCaptionPreview::~CityCaptionPreview() {
    Session = nullptr;
}

void helen::CityCaptionPreview::Paint(unsigned width, unsigned height) {
    const HRESULT status = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
    if (FAILED(status) && status != RPC_E_CHANGED_MODE) { throw std::system_error(status, std::system_category()); }
    try {
        CaptionRenderer renderer(width * 4 / 5, height * 3 / 5);
        Panel = renderer.Render(std::span(&Cue, 1), Cue.Start, Presentation.AtHeight(height));
    } catch (...) {
        if (SUCCEEDED(status)) { CoUninitialize(); }
        throw;
    }
    if (SUCCEEDED(status)) { CoUninitialize(); }
    if (!Panel) { throw std::runtime_error("Missing City preview frame"); }
    Width = width;
    Height = height;
}

void helen::CityCaptionPreview::Present(IDirect3DDevice9& device) noexcept {
    if (!Session) { return; }
    CityCaptionPreview& owner = *Session;
    std::lock_guard guard(owner.Gate);
    if (owner.Failed) { return; }
    try {
        Microsoft::WRL::ComPtr<IDirect3DSurface9> back;
        D3DSURFACE_DESC desc{};
        if (FAILED(device.GetBackBuffer(0, 0, D3DBACKBUFFER_TYPE_MONO, &back)) || FAILED(back->GetDesc(&desc))) {
            throw std::runtime_error("City back buffer unavailable");
        }
        const bool refresh = !owner.Panel || desc.Width != owner.Width || desc.Height != owner.Height;
        if (refresh) { owner.Paint(desc.Width, desc.Height); }
        const HRESULT result = D3d9CaptionPanel::Draw(device, *owner.Panel, desc.Width, desc.Height);
        if (FAILED(result)) { throw std::system_error(result, std::system_category()); }
        if (refresh) {
            const CaptionStyle style = owner.Presentation.AtHeight(desc.Height);
            Logf(L"[city-preview] drawn %ux%u em=%.1f opacity=%.2f names=%d colors=%d",
                 desc.Width, desc.Height, style.FontPixels, style.BackgroundOpacity,
                 int(style.SpeakerNames), int(style.SpeakerColors));
        }
    } catch (const std::exception& error) {
        owner.Failed = true;
        Logf(L"[city-preview] failed: %hs", error.what());
    }
}
