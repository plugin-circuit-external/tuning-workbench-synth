# Tuning Workbench Synth

A WCLAP port of [Tuning Workbench Synth](https://github.com/surge-synthesizer/tuning-workbench-synth) by the Surge Synth Team (Paul Walker and
TheWaveWarden, GPL-3.0, commit ddf9cef of the branch main, version 0.9.0; the original only has nightly builds). It is not an official build.

Build: `scripts/build-port.sh ../tuning-workbench-synth` in `circuit-forge`. It needs the submodules `lib/tuning-library` and
`lib/surgesynthteam_tuningui`, not `lib/JUCE`.

The sound is the same to the bit as the original's with JUCE 7.0.5, for all notes below the sample rate.

## What was changed

- **Real time:** the delay lines are allocated before playing, not with the first note. The voices get the frequencies of a new tuning between
  two blocks (`Source/Frequencies.h`). The original replaces the tuning while they read it.
- **Extreme tunings:** a scale can have notes below 1 Hz, for which the pluck's delay line was too short (it was read and written behind its end),
  and notes above the sample rate, whose phase grew without limit.
- **Mappings** with numbers above 10000 are refused. They could keep the program busy for minutes.
- **State:** a saved state says if it has the standard mapping. The original keeps the mapping it had when it loads such a state. Old
  presets and those of the original load as they do there. A value that is no number gets the default.
- **Bugs of the original:** "Load" on the tab "KBM File" loaded the file as a scale. The preset "Facets 15" was read with the length of another one.
  An oscillator that a note had switched on wasn't in the state, so that a saved session was silent.
- A reset by the host or another sample rate ends the notes and clears the delay. A very low plucked note
  read outside its delay line after a change to a lower rate, and could stay at full level for good.
- `TWS_HEADLESS` leaves out the editor in the module. The notes the table shows come to the page from the module.
- Menus and file dialogs don't block. The "Advanced Scale Editor" has its button for closing on the left, because its window is wider than the page.
- Two files of the submodules are changed while building, see `wclap/CMakeLists.txt`: the menu and the CSV export of the table, and how a
  line of a scale is read. The latter is from a gist without a licence; `wclap/shim/getline.h` is written anew.
- The editor writes with DejaVu Sans, the original with the system's font. JUCE 8.0.18 in place of 7.0.5.

## As in the original

- "Help" does nothing.
- If all oscillators are off, a note switches on the first one, but only while the editor is open.
- Its sounds have an offset (DC), about -23 dB with the first sound.

Two labels are cut: "ti…" (time, Delay) and "m…" (mod, Filter Envelope).

## What doesn't work

- Dropping scale files and presets onto the editor. Use "Load" and "Presets".

Many voices with unison at high sample rates need much computing time.

## What works

Tested in Chromium, WebKit and Firefox: notes, whose frequencies were measured in several scales, sliders and switches, presets (built in, saved
and loaded), loading, exporting, typing and resetting scales and mappings, a damaged scale, the table and its menu, "Advanced", "Generate" and
"About", sessions, and a knob and a scale while the audio is stopped.

## Not tested

The page in a native host, and touch.
