/*
    Tuning Workbench Synth as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. TWS_HEADLESS leaves out the
    editor, which is ui.wasm (editor.cpp). sync.h lists what the module tells it.
*/

#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

#include <optional>

namespace
{
struct Page final : wclap_juce::PageExtension
{
    void opened() override { isNew = true; }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        auto& notes = static_cast<TuningworkbenchsynthAudioProcessor&> (processor).heldNotes;
        if (std::exchange (isNew, false))
        {
            notes.get(); // those played while there was no page
            sent.reset();
        }

        const auto held = notes.get();
        if (sent == held)
            return;

        sent = held;
        send (tws_sync::kHeld, held.data(), sizeof (held));
    }

private:
    std::optional<HeldNotes::Bits> sent;
    bool isNew = true;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_INSTRUMENT, CLAP_PLUGIN_FEATURE_SYNTHESIZER, CLAP_PLUGIN_FEATURE_STEREO, nullptr };

    static const PluginInfo info {
        "org.surge-synth-team.tuning-workbench-synth", // as the original's own CLAP
        JucePlugin_Name,
        JucePlugin_Manufacturer,
        "https://github.com/surge-synthesizer/tuning-workbench-synth",
        JucePlugin_VersionString,
        "Synthesiser for trying out microtonal scales and keyboard mappings",
        features,
        "/ui/index.html",
        784,
        742
    };

    return info;
}
