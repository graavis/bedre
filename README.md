<div align="center">

# Bedre

**A drum plugin for lo-fi, indie, sad pop and other garbage.**

*Bedre* is Latvian for "pit". You go in for one snare and come out three hours later.

![Bedre playing a groove while its drums are swapped between kits](docs/bedre.gif)

[**Download**](#install) · [**Hear the kits**](#the-kits) · [**Turn the knobs**](#the-knobs) · [**Who let this happen**](#who-let-this-happen)

</div>

## Why

I'm Dāvis. I write sad songs and I'm bad at writing drums. I also kept finding drum kits I loved, except for the snare, so I'd load the same plugin twice to get one decent beat.

Bedre fixes both. Every drum can come from a different kit, and the beats are already written. You drag them into your song and take the credit.

## The kits

There are twelve. Use them whole, or take the kick from one and the snare from another. Every link below is Bedre itself playing one of its own grooves. GitHub will make you press play on a separate page, sorry.

| Kit | In English | What you get | |
|---|---|---|---|
| **Mauss** | no comment | Boxy, steady, lo-fi. Sounds like a drum machine with a cold. | [Listen](docs/audio/kit-mauss.mp3) |
| **Guļamistaba** | Bedroom | Bone-dry bedroom pop. The neighbours are asleep. | [Listen](docs/audio/kit-gulamistaba.mp3) |
| **Skumji** | Sadly | One dry snare, slow and sorry for itself. The kit Bedre opens with, obviously. | [Listen](docs/audio/kit-skumji.mp3) |
| **Garāža** | Garage | Punk kick, bright snare, no car. | [Listen](docs/audio/kit-garaza.mp3) |
| **Demo** | Demo | Dark, with a punchy synth kick. For the demo that stays better than the final version. | [Listen](docs/audio/kit-demo.mp3) |
| **Ļoti sūdīgs** | Very shitty | A long 808 and clicky taps. The name is a compliment. | [Listen](docs/audio/kit-loti-sudigs.mp3) |
| **Rūsa** | Rust | A huge Polish kit from the 1980s. | [Listen](docs/audio/kit-rusa.mp3) |
| **Slotiņas** | Little brooms | Played with brushes, for when you own a turtleneck. | [Listen](docs/audio/kit-slotinas.mp3) |
| **Plate** | Vinyl record | Old, one-mic 70s feel. | [Listen](docs/audio/kit-plate.mp3) |
| **Pagrabs** | Basement | A live jazz club. Mind your head. | [Listen](docs/audio/kit-pagrabs.mp3) |
| **Traks** | Crazy | Every drum is a snare. Yes, the kick too. | [Listen](docs/audio/kit-traks.mp3) |
| **Studija** | Studio | Clean modern rock, for people who have their life together. | [Listen](docs/audio/kit-studija.mp3) |

**Can't decide? Press Dice.** It picks a random kit for every drum. Put a padlock on the ones you like and roll again. [Here are nine mixes in 22 seconds](docs/audio/dice.mp3).

## The grooves

![The groove browser, with filters for style and tempo](docs/grooves.png)

137 of them, each with intros, verses, choruses, fills, breaks and endings. That makes 4,293 blocks. Click one to hear it, then drag it onto a track as MIDI or audio. There were more, but I asked for the duplicates to go so you wouldn't have to scroll past fifty waltzes. Three waltzes survived.

96 of the 137 come from real drummers playing real drums, which is why they sound like someone is in the room. The rest were written for Bedre.

A few of them as little songs: [sad](docs/audio/sad.mp3) · [bedroom pop](docs/audio/bedroom-pop.mp3) · [garage punk](docs/audio/garage-punk.mp3) · [trip-hop, six kits mixed](docs/audio/trip-hop-mixed-kits.mp3)

## The knobs

The names are silly. The small print under each one says what it does.

| Knob | What it does |
|---|---|
| **Bedre** | Darker, dirtier, deeper. The big one in the middle. [Hear it go from 0 to 100](docs/audio/knob-bedre.mp3) |
| **Too Much** | Reverb. Named after a file of mine called "just a kick with too much reverb". [Hear it go from 0 to 100](docs/audio/knob-too-much.mp3) |
| **Smash** | Compression |
| **Dark** | Cuts the highs |
| **Chop** | Shortens the tails |
| **Dirt** | Hiss and noise, free of charge |
| **Layer** | Extra texture on top |
| **Alive** | Human timing, for a computer |

Every drum also has its own window. The left and middle parts are sensible: length, pitch, tone, volume, pan. The right part is called Goofy, and has Drunk (random pitch), Stutter, Dive, Crunch and Backwards. [This is what a drunk kit sounds like](docs/audio/knob-drunk.mp3).

![The window of one drum, with its sound, mix and goofy settings](docs/drum.png)

**For grown-ups:** there are 8 stereo outputs, so every drum can have its own channel and the reverb gets one too. You can save your own kits, and swap any drum for [your own samples](#your-own-sounds).

## Who let this happen

I know nothing about coding, and barely anything about vibe-coding. Claude, an AI, wrote the code. I said things like "smaller", "way too much reverb" and "this snare sounds like shit" until it stopped being true.

So yes, a robot was involved. But this was meant to be as little slop as possible, and genuine thought was attempted:

- **The sounds** started from measuring drums in my own songs and favourites. I went through them by ear, and kicks and snares got sent back more than once.
- **The window** went through a pile of designs before this one. The circle in the middle is a pit seen from above.
- **The boring parts** got done too. Mac, Windows and Linux versions are tested every time the code changes, it has an uninstaller, and everyone whose drums are in here is credited.

If you can actually code, the [source](Source) is right there. Please be gentle. If you can actually drum, I'm sorry.

## Install

| | Mac | Windows | Linux |
|---|---|---|---|
| Download | [The `.pkg` on the Releases page](../../releases/latest) | [The `Setup.exe` on the Releases page](../../releases/latest) | [The `Linux.tar.gz` on the Releases page](../../releases/latest) |
| Format | Audio Unit and VST®3 | VST®3 | VST®3 |
| Works in | Music apps that load either format, such as Logic Pro, Ableton Live, Cubase and Bitwig Studio | 64-bit music apps that load VST3, such as Cubase, Ableton Live and Reason | 64-bit music apps that load VST3, such as REAPER, Bitwig Studio and Ardour |
| Needs | macOS 11 or later, Apple silicon or Intel | 64-bit Windows 10 or 11 | A 64-bit Intel or AMD computer and glibc 2.35 or later, such as Ubuntu 22.04, Debian 12 or Fedora 36 |

<img src="docs/vst-compatible-logo.png" alt="VST Compatible" width="110">

The Mac and Windows installers are not signed, because the certificates cost money and this plugin is free. Your computer will warn you the first time, as if it had heard the kits.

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

For people who know what these words mean.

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
