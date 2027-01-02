# Bedre

A drum plugin for lo-fi, indie, sad pop and other things, with grooves you drag into your DAW. *Bedre* is Latvian for "pit".

![The Bedre window](docs/window.png)

- **12 kits you can mix drum by drum:** keep the kick from one kit and take the snare from another, so one Bedre is enough. A padlock keeps a drum in place while you change the rest.
- **137 grooves:** each has intros, verses, choruses, fills, breaks and endings, 4,293 blocks in all. Click a block to hear it, then drag it onto a track as MIDI or audio.
- **Master effects rack:** Bedre (darker, dirtier, deeper), Too Much (reverb), Smash, Dark, Chop, Dirt, Layer and Alive.
- **Every drum has its own window:** length, pitch, tone and volume, plus goofier things like Drunk, Stutter, Dive and Backwards.
- **Dice:** rolls a new mix of kits for you.
- **8 stereo outputs:** one for each drum if you want to mix them yourself, and one for the reverb.
- **Your own sounds:** swap any drum for your own samples.

**Listen:** [sad](docs/audio/sad.mp3) · [bedroom pop](docs/audio/bedroom-pop.mp3) · [garage punk](docs/audio/garage-punk.mp3) · [trip-hop, six kits mixed](docs/audio/trip-hop-mixed-kits.mp3)

| Pick a groove | Bend a drum |
|---|---|
| ![The groove browser, with filters for style and tempo](docs/grooves.png) | ![The window of one drum, with its sound, mix and goofy settings](docs/drum.png) |

## Install

| | Mac | Windows | Linux |
|---|---|---|---|
| Download | [The `.pkg` on the Releases page](../../releases/latest) | [The `Setup.exe` on the Releases page](../../releases/latest) | [The `Linux.tar.gz` on the Releases page](../../releases/latest) |
| Format | Audio Unit and VST®3 | VST®3 | VST®3 |
| Works in | Music apps that load either format, such as Logic Pro, Ableton Live, Cubase and Bitwig Studio | 64-bit music apps that load VST3, such as Cubase, Ableton Live and Reason | 64-bit music apps that load VST3, such as REAPER, Bitwig Studio and Ardour |
| Needs | macOS 11 or later, Apple silicon or Intel | 64-bit Windows 10 or 11 | A 64-bit Intel or AMD computer and glibc 2.35 or later, such as Ubuntu 22.04, Debian 12 or Fedora 36 |

<img src="docs/vst-compatible-logo.png" alt="VST Compatible" width="110">

The Mac and Windows installers are not signed, so your computer will warn you the first time.

- **Mac:** close your music app and open the `.pkg`. If macOS blocks it, go to System Settings > Privacy & Security and choose Open Anyway.
- **Windows:** close your music app and open the `.exe`. If Windows says it protected your PC, choose More info, then Run anyway.
- **Linux:** close your music app and unpack the download. In a terminal in that folder, run `./install.sh`. It puts Bedre in `~/.vst3` and needs no administrator rights. `./install.sh remove` takes it out again.

To update, run the new installer: it removes older copies of Bedre wherever they are, and keeps your settings, saved kits and sounds.

Bedre is then under instruments, by the maker internetadraugi. If it doesn't show up, let your music app rescan its plugins.

## New versions

When a newer Bedre is out, the bottom line of its window says so, with a link to the Releases page. To check, Bedre asks GitHub for the newest version number, at most once a day and only while its window is open. It sends nothing about you or your music, and you can turn it off in Settings.

## Your own sounds

In Bedre, go to Settings and press Open folder. Drop WAV, AIFF or FLAC files into a drum's folder and press Reload. The READ ME in that folder explains the file names.

## Grooves in 3/4 and 6/8

Most grooves are in 4/4. Sad Waltz, Indie Waltz and Waltz Rock are in 3/4, and Slow Dance and Slow Six are in 6/8.

Your music app may keep the project's own time signature when you drop one in. The hits are in the right place either way, but the bar lines aren't until you set the project to 3/4 or 6/8 too. In Cubase, that is in the Signature track.

## What has been tested

Every version is built and tested on Windows, Mac and Linux [by GitHub](../../actions). That includes Bedre's own tests, Apple's `auval` for the Audio Unit, and pluginval on all three systems.

On Linux, GitHub also drags grooves into REAPER. The other music apps in the table are not part of these tests. If Bedre misbehaves in yours, please [open an issue](../../issues).

## Build

You need CMake 3.22 or newer, a C++20 compiler and an internet connection the first time, since JUCE is downloaded.

    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
    cmake --build build --config Release --target Bedre_All

The Mac installer is made by `installer/build-mac.sh`, the Windows one from `installer/windows.nsi`, and the Linux download by `installer/build-linux.sh`, which lists the packages it needs. For the tests, configure with `-DBEDRE_TESTS=ON`, build `BedreTest`, and run it with a folder for its pictures of the window.

## Where things are

| Folder | What is in it |
|---|---|
| `Source/` | `Library`: drum sounds, grooves and saved kits. `Engine`: everything that makes sound. `Processor`: parameters, kits, dragging, saving. `Editor`: the window |
| `assets/` | The drum hits, the grooves and the typeface |
| `installer/` | Mac, Windows and Linux installer files, and the full credits |
| `tests/` | The test program |
| `tools/` | Scripts that pack the sounds and grooves |
| `docs/` | Pictures and sound examples for this page |

## Licence

Bedre is free to use, change and share. Music you make with it is yours.

- **Code:** [GNU AGPL v3](LICENSE), the open licence of [JUCE](https://juce.com), which Bedre is built with. If you share a changed version, share its code too.
- **Sounds and grooves:** they keep their own terms, listed in [SOUNDS.md](SOUNDS.md). Many grooves come from the [Groove MIDI Dataset](https://magenta.tensorflow.org/datasets/groove) by Google LLC, and some drums from [Naked Drums](https://github.com/sfzinstruments/WilkinsonAudio.NakedDrums) by Wilkinson Audio. Both are [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/) and edited here.
- **Typeface:** Montserrat, under the [SIL Open Font License](assets/OFL.txt).
- **The VST Compatible logo** belongs to Steinberg.

VST is a registered trademark of Steinberg Media Technologies GmbH. Bedre is not affiliated with or endorsed by Apple, Steinberg, Microsoft, Google or the makers of the music apps named here.
