# Bedre

A drum plugin for lo-fi, indie, sad pop and other things. 12 kits you can mix drum by drum, 137 grooves you drag into your DAW as MIDI, a master effects rack with silly names, Dice, and 8 stereo outputs.

Free to use, change and share.

## Install

Get the installer from the [Releases page](https://github.com/graavis/bedre/releases).

**Windows** (Cubase, Ableton Live, Reason and other VST3 hosts): run `Bedre 1.0.2 Setup.exe`. Windows warns about it because it isn't signed: press "More info", then "Run anyway". If your DAW doesn't show Bedre, let it rescan its VST3 plugins.

**Mac** (Logic Pro, and any VST3 host): open `Bedre 1.0.2.pkg`. macOS blocks it because it isn't signed: go to System Settings, Privacy & Security, and press "Open Anyway".

## Grooves in 3/4 and 6/8

Bedre shows the time signature next to the tempo when a groove isn't in 4/4, and writes it into the MIDI file. Your DAW may still keep the project's own time signature when you drop the file in. The hits are in the right place either way, but the bar lines aren't until the project is in 3/4 or 6/8 too.

In Cubase, set it in the Signature track. To let dropped files set it, turn off "Ignore Master Track Events on Merge" in Preferences, MIDI, MIDI File. Dropped files can then change the project's tempo track too.

## Your own sounds

In Bedre, go to Settings, Open folder. Drop WAV, AIFF or FLAC files into a drum's folder and press Reload. The READ ME in that folder explains file names.

## Build it yourself

You need CMake 3.22 or newer, a C++20 compiler and an internet connection the first time, since JUCE is downloaded.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target Bedre_All

- `Source/Library`: drum sounds, grooves and saved kits. `Engine`: everything that makes sound. `Processor`: parameters, kits, dragging, saving. `Editor`: the window.
- `assets/factory.zip`: the drum hits, made by `tools/pack_sounds.py`. `assets/grooves.bin`: the grooves, made by `tools/pack_grooves.py`.
- Mac installer: `installer/build-mac.sh`. Windows installer: `installer/windows.nsi`.
- Every push to `main` builds, tests and packages both (`.github/workflows/build.yml`).
- Tests: configure with `-DBEDRE_TESTS=ON`, build `BedreTest`, run it with a folder for pictures of the window.

## Licences

- **Code**: [GNU AGPL v3](LICENSE), the open licence of JUCE, which Bedre is built with. If you share a changed version, share its code too.
- **Sounds and grooves**: see [SOUNDS.md](SOUNDS.md). Music you make with Bedre is yours.
