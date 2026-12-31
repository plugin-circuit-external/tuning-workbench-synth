/*
    What the engine (module.wasm) tells the editor (ui.wasm) beside parameters and states, which hold the tuning. Both have a complete
    TuningworkbenchsynthAudioProcessor, but the editor's never plays.

        held   module -> UI   HeldNotes::Bits: the notes the engine has, when they have changed
*/

#pragma once

#include "../Source/PluginProcessor.h"
#include "held_notes.h"

#include <wclap_juce/protocol.h>

namespace tws_sync
{
constexpr uint8_t kHeld = juce::webclap::protocol::firstPluginType;
} // namespace tws_sync
