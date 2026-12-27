// Everything that makes sound: voices, one channel per drum, the master effects and the groove player.
#pragma once
#include "Library.h"

enum Fx { fxBedre, fxMuch, fxSmash, fxDark, fxChop, fxDirt, fxLayer, fxAlive };

struct DrumSettings
{
    int kit = 2, pair = 0;                                       // pair: which stereo output it leaves through
    float vol = .7f, pan = 0, rev = 0, dyn = .5f, time = 0;      // time in ms
    float drunk = 0, stutter = 0, dive = 0, crush = 0; bool back = false;
    float len = 1, pitch = 0, att = 0, tone = 0, body = 0;       // pitch in semitones
};

struct EngineSettings
{
    std::array<DrumSettings, numDrums> drum;
    std::array<float, numFx> fx { 0, 0, 0, 0, 0, 0, 0, .2f };
    int verbPair = 0;
    bool clean = false, hatChoke = true;
};

class Engine
{
public:
    void prepare (double sampleRate);
    void reset();
    void setBank (std::shared_ptr<const Bank> b) { swapBank (b); }
    void swapBank (std::shared_ptr<const Bank>&);                 // not while process() runs; hands the old one back

    void hit (int slot, float velocity, int samplesFromNow);     // from process()'s thread only

    // The groove player. ticksPerSample is read on every call to process().
    void play (const Block*, double startTick, bool loop);
    void stop() { block = nullptr; }
    const Block* playing() const { return block; }
    double position() const { return tick; }

    // Fills the given stereo pairs. A drum sent to a missing pair (nullptr) comes out of pair 0.
    void process (float* const* out, int numSamples, const EngineSettings&, double ticksPerSample, int latency);

    bool silent() const;
    std::array<std::atomic<int>, numDrums> hits {};               // counts up on every hit, for the lights

private:
    static constexpr int chunk = 32;
    struct Pending { juce::int64 time; int slot; float vel; bool again, raw; };
    struct Voice
    {
        const Sample* s = nullptr; int drum = 0; bool open = false, back = false;
        double pos = 0, rate = 1; float dive = 0, gain = 0, env = 1; int age = 0, delay = 0, attack = 0, end = 0;
        int cutAt = 0, lenAt = 0; float cutK = 1, lenK = 1; bool choked = false;
    };
    struct Burst                                                  // the noise that Layer adds
    {
        bool on = false; int drum = 0, delay = 0; float amp = 0, k = 1;
        float b0 = 0, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1 = 0, z2 = 0;
    };
    struct Biquad
    {
        float b0 = 1, b1 = 0, b2 = 0, a1 = 0, a2 = 0, z1[2] {}, z2[2] {};
        void low (double f, double q, double sr); void shelf (bool high, double f, double dB, double sr);
        float run (int c, float x) { const float y = b0 * x + z1[c]; z1[c] = b1 * x - a1 * y + z2[c]; z2[c] = b2 * x - a2 * y; return y; }
        void clear() { z1[0] = z1[1] = z2[0] = z2[1] = 0; }
    };
    struct Channel { float gain = 0, left = 1, right = 1, rev = 0, tone = 0, body = 0; int quiet = 1 << 20; Biquad lp, hi, lo; };
    struct Strip { float reduction = 0, pre = 1, wet = 0, cutoff = 18000; bool fresh = true; int quiet = 1 << 20; Biquad lp; };

    void start (const Pending&, int offset, const EngineSettings&);
    void renderVoice (Voice&, float* l, float* r, int n);
    void processStrip (Strip&, float* l, float* r, int n, const EngineSettings&, bool effects);
    void addBurst (int drum, int type, float f, float dec, float amp, float q, int offset);
    float rnd() { return random.nextFloat() - .5f; }

    double sr = 44100;
    std::shared_ptr<const Bank> bank;
    std::array<Voice, 64> voices;
    std::array<Burst, 24> bursts;
    std::array<Pending, 512> pending; int numPending = 0;
    std::array<Channel, numDrums> channels;
    std::array<Strip, numPairs> strips; Strip verb;
    std::array<int, numSlots> takes {};
    juce::dsp::Convolution reverb { juce::dsp::Convolution::NonUniform { 1024 } };
    juce::AudioBuffer<float> send, wet;
    juce::Random random;
    juce::int64 now = 0;
    float much = 0, bedLevel = 0, outGain = .62f; int bedHold = 0, reverbTail = 0; Biquad bedLp;
    const Block* block = nullptr; double tick = 0; size_t nextNote = 0; bool looping = true;
};
