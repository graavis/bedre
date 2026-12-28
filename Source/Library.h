// The drum sounds, the groove library and the kits the person saved.
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include <juce_dsp/juce_dsp.h>

inline juce::String U (const char* s) { return juce::String::fromUTF8 (s); }

enum Drum { kick, snare, hat, tom, cym, perc, numDrums };
enum Slot { sKick, sSnare, sHatClosed, sHatOpen, sTomLow, sTomMid, sTomHigh, sCrash, sRide, sStick, sPerc, numSlots };
constexpr int numKits = 12, numFx = 8, numPairs = 8;
constexpr Drum slotDrum[numSlots] = { kick, snare, hat, hat, tom, tom, tom, cym, cym, perc, perc };

juce::String kitName (int kit);
juce::String kitInfo (int kit);
juce::String drumName (int drum);      // "Hats"
juce::String drumId (int drum);        // "hat"
int slotForNote (int midiNote);        // General MIDI and Roland e-drum notes, -1 for anything else

struct Sample
{
    juce::AudioBuffer<float> audio;    // one or two channels
    double rate = 44100;
    int loudEnd = 0;                   // where the hit has faded, so it can start here when played backwards
};

struct Bank
{
    using Takes = std::vector<std::shared_ptr<const Sample>>;
    std::array<std::array<Takes, numSlots>, numKits> kits;
};

struct Note { int tick; juce::uint8 note, vel; };
struct Block { int section = 0, bars = 1, length = 384; std::vector<Note> notes; };       // 96 ticks to a beat
struct Family
{
    juce::String name; int group = 0, bpm = 120, beats = 4, unit = 4;     // beats / unit is the time signature
    std::array<std::vector<Block>, 6> parts;
    juce::String signature() const { return juce::String (beats) + "/" + juce::String (unit); }
};
extern const char* const sectionNames[6];

struct Preset
{
    juce::String name;
    std::array<int, numDrums> kit {};
    std::array<float, numFx> fx {};
    bool hasMix = false;                                                // volumes and the Mix and Goofy settings too
    std::array<std::array<float, 10>, numDrums> mix {};
};

// One copy for every Bedre in the project.
class Library : public juce::ChangeBroadcaster
{
public:
    Library();

    std::shared_ptr<const Bank> bank() const;
    void reloadSounds();                                                // reads the person's own sounds again
    static juce::File soundsFolder();
    static void prepareSoundsFolder();                                  // makes the folders a person can drop files into
    int replaced = 0;                                                   // drums that use the person's own files

    std::vector<Family> families;
    juce::StringArray groups;

    std::vector<Preset> saved;
    void savePresets();
    juce::PropertiesFile settings;                                      // the ones that belong to the person, not the song

private:
    void loadFactory();
    void loadGrooves();
    void loadPresets();
    std::shared_ptr<const Bank> factory, current;
    mutable juce::CriticalSection lock;
};
