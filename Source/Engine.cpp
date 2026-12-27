#include "Engine.h"

using juce::jlimit; using juce::jmax; using juce::jmin;

// ---------- filters (RBJ cookbook) ----------
void Engine::Biquad::low (double f, double q, double rate)
{
    const double w = juce::MathConstants<double>::twoPi * jmin (f, rate * .45) / rate, c = std::cos (w), a = std::sin (w) / (2 * q), n = 1 / (1 + a);
    b0 = b2 = (float) ((1 - c) / 2 * n); b1 = (float) ((1 - c) * n); a1 = (float) (-2 * c * n); a2 = (float) ((1 - a) * n);
}
void Engine::Biquad::shelf (bool high, double f, double dB, double rate)
{
    const double A = std::pow (10., dB / 40), w = juce::MathConstants<double>::twoPi * f / rate, c = high ? -std::cos (w) : std::cos (w), a = std::sin (w) * std::sqrt (.5), s = 2 * std::sqrt (A) * a, n = 1 / ((A + 1) + (A - 1) * c + s), m = high ? -1 : 1;
    b0 = (float) (A * ((A + 1) - (A - 1) * c + s) * n); b1 = (float) (m * 2 * A * ((A - 1) - (A + 1) * c) * n); b2 = (float) (A * ((A + 1) - (A - 1) * c - s) * n);
    a1 = (float) (m * -2 * ((A - 1) + (A + 1) * c) * n); a2 = (float) (((A + 1) + (A - 1) * c - s) * n);
}

// ---------- set-up ----------
void Engine::prepare (double rate)
{
    sr = rate;
    // The room: 2.4 seconds of dark noise that fades away.
    const int n = (int) (sr * 2.4);
    juce::AudioBuffer<float> ir (2, n);
    juce::Random r (7);
    const float k = 1.f - std::pow (1.f - .18f, (float) (44100. / sr));
    double power = 0;
    std::array<float, 3> z {};
    for (int i = 0; i < n; ++i)
    {
        std::array<float, 3> x;
        for (size_t c = 0; c < 3; ++c) { z[c] += ((r.nextFloat() * 2 - 1) - z[c]) * k; x[c] = z[c] * std::pow (1.f - (float) i / (float) n, 2.2f); }
        const float l = .8f * x[0] + .6f * x[1], q = .8f * x[0] + .6f * x[2];      // mostly mono, like the reference recordings
        ir.setSample (0, i, l); ir.setSample (1, i, q); power += (l * l + q * q) * .5;
    }
    ir.applyGain ((float) (.00125 * 44100. / sr / std::sqrt (power / n)));
    reverb.loadImpulseResponse (std::move (ir), sr, juce::dsp::Convolution::Stereo::yes, juce::dsp::Convolution::Trim::no, juce::dsp::Convolution::Normalise::no);
    reverb.prepare ({ sr, (juce::uint32) chunk, 2 });
    send.setSize (2, chunk); wet.setSize (2, chunk);
    bedLp.low (3200, .707, sr);
    reset();
}

void Engine::reset()
{
    for (auto& v : voices) v.s = nullptr;
    for (auto& b : bursts) b.on = false;
    numPending = 0; now = 0; much = 0; bedLevel = 0; bedHold = 0; reverbTail = 0;
    for (auto& c : channels) c = {};
    for (auto& s : strips) s = {};
    verb = {}; reverb.reset(); bedLp.clear();
}

void Engine::swapBank (std::shared_ptr<const Bank>& b)
{
    for (auto& v : voices) v.s = nullptr;
    bank.swap (b);
}

bool Engine::silent() const
{
    if (block != nullptr || numPending > 0 || reverbTail > 0) return false;
    for (auto& v : voices) if (v.s != nullptr) return false;
    return true;
}

void Engine::play (const Block* b, double startTick, bool loop)
{
    block = b; looping = loop; tick = startTick; nextNote = 0;
    if (b != nullptr) while (nextNote < b->notes.size() && b->notes[nextNote].tick < startTick) ++nextNote;
}

// ---------- hits ----------
void Engine::hit (int slot, float vel, int delay)
{
    if (numPending < (int) pending.size()) pending[(size_t) numPending++] = { now + delay, slot, vel, false, true };
}

void Engine::addBurst (int drum, int type, float f, float dec, float amp, float q, int offset)
{
    for (auto& b : bursts)
        if (! b.on)
        {
            const double w = juce::MathConstants<double>::twoPi * jmin ((double) f, sr * .45) / sr, c = std::cos (w), s = std::sin (w);
            const double a = s / (2 * (type == 2 ? q : std::pow (10., q / 20))), n = 1 / (1 + a);
            if (type == 0)      { b.b0 = b.b2 = (float) ((1 - c) / 2 * n); b.b1 = (float) ((1 - c) * n); }
            else if (type == 1) { b.b0 = b.b2 = (float) ((1 + c) / 2 * n); b.b1 = (float) (-(1 + c) * n); }
            else                { b.b0 = (float) (a * n); b.b1 = 0; b.b2 = -b.b0; }
            b.a1 = (float) (-2 * c * n); b.a2 = (float) ((1 - a) * n); b.z1 = b.z2 = 0;
            b.on = true; b.drum = drum; b.delay = offset; b.amp = amp;
            b.k = (float) std::pow (.0008 / jmax (.001f, amp), 1. / (jmax (.012f, dec) * sr));
            return;
        }
}

void Engine::start (const Pending& p, int offset, const EngineSettings& set)
{
    if (bank == nullptr) return;
    const int d = slotDrum[p.slot]; const auto& q = set.drum[(size_t) d];
    const auto& list = bank->kits[(size_t) q.kit][(size_t) p.slot];
    if (list.empty()) return;
    const float alive = set.fx[fxAlive], bedre = set.fx[fxBedre];
    const int take = alive > .02f ? takes[(size_t) p.slot]++ % (int) list.size() : 0;
    const Sample* s = list[(size_t) take].get();

    Voice* v = &voices[0];                                        // a free voice, or the oldest
    for (auto& x : voices) { if (x.s == nullptr) { v = &x; break; } if (x.age > v->age) v = &x; }
    const bool hats = d == hat, closed = p.slot == sHatClosed;
    if (hats && set.hatChoke) for (auto& x : voices) if (x.s != nullptr && x.open) x.choked = true;

    const double deep = hats || d == cym ? 1. : 1. - bedre * .22;
    const auto secs = [this] (double t) { return (int) (t * sr); };
    const auto fall = [this] (double tau) { return (float) std::exp (-1. / (tau * sr)); };
    const double rate = s->rate / sr * deep * std::pow (2., (q.pitch + rnd() * 14. * q.drunk) / 12.);
    const double size = (q.back ? s->loudEnd : s->audio.getNumSamples()) / s->rate;
    *v = {};
    v->s = s; v->drum = d; v->open = p.slot == sHatOpen; v->back = q.back; v->rate = rate; v->delay = offset;
    v->end = q.back ? s->loudEnd : s->audio.getNumSamples();
    v->dive = q.dive > 0 ? (float) std::pow (2., -q.dive * 2. / (.35 * sr)) : 0;
    v->gain = std::pow (p.vel, q.dyn * 2.8f) * (1 + rnd() * .5f * alive);
    const double soft = q.att * q.att * .12;
    v->attack = secs (soft);
    const float cut = jmax (set.fx[fxChop], closed ? .85f : 0.f);
    v->cutAt = v->lenAt = std::numeric_limits<int>::max();
    if (cut > 0) { const double h = .02 + .12 * (1 - cut); v->cutAt = secs (h); v->cutK = fall (h); }
    if (q.len < 1) { const double z = q.len * q.len * jmin (size, 2.7); v->lenAt = secs (jmax (soft, .01 + z * .8)); v->lenK = fall (.012 + z * .12); }

    if (! p.again)
    {
        const int repeats = juce::roundToInt (q.stutter);
        float vel = p.vel;
        for (int r = 1; r <= repeats && numPending < (int) pending.size(); ++r) { vel *= .82f; pending[(size_t) numPending++] = { now + offset + (juce::int64) (r * .065 * sr), p.slot, vel, true, false }; }
        ++hits[(size_t) d];
    }
    bedHold = secs (1.5);

    const float x = set.fx[fxLayer] * 2; if (x <= 0) return;
    static constexpr float kickClick[] = { .3f, .3f, .3f, .8f, .6f, .3f, .6f, .3f, .9f, .5f, .5f, 1 };
    static constexpr float snareF[] = { 1800, 2600, 2200, 3800, 1500, 3000, 3000, 2000, 4200, 1600, 2600, 3400 }, snareT[] = { .16f, .07f, .34f, .22f, .12f, .06f, .2f, .3f, .14f, .26f, .18f, .1f }, snareA[] = { .7f, .6f, .6f, 1, .8f, .9f, .8f, .7f, .9f, .6f, 1, .7f };
    static constexpr float hatF[] = { 6000, 7000, 9500, 7500, 5000, 4200, 8200, 6800, 10000, 5600, 9000, 7800 }, hatT[] = { .05f, .03f, .07f, .09f, .04f, .02f, .06f, .08f, .04f, .1f, .05f, .03f };
    static constexpr float cymF[] = { 4500, 5200, 7500, 4800, 3600, 3000, 6000, 5000, 7000, 4200, 6500, 5600 }, cymT[] = { .7f, .4f, 1.6f, 1.3f, .5f, .3f, 1.4f, 1.8f, .9f, 1.1f, 2, .7f };
    const float g = v->gain * x, chop = 1 - set.fx[fxChop] * .8f, wob = 1 + rnd() * .25f * alive;
    const auto k = (size_t) q.kit;
    if (d == kick)       addBurst (d, 0, 2400 * wob, .018f, kickClick[k] * .5f * g, .7f, offset);
    else if (d == snare) addBurst (d, 2, snareF[k] * wob, snareT[k] * 2 * chop, snareA[k] * .3f * g, .5f, offset);
    else if (d == hat)   addBurst (d, 1, hatF[k] * wob, hatT[k] * 2 * chop, .08f * g, .7f, offset);
    else if (d == cym)   addBurst (d, 1, cymF[k] * wob, cymT[k] * 2 * chop, .08f * g, .7f, offset);
    else                 addBurst (d, 2, 1500 * wob, .05f, .2f * g, .7f, offset);
}

void Engine::renderVoice (Voice& v, float* l, float* r, int n)
{
    const auto& a = v.s->audio; const float* L = a.getReadPointer (0); const float* R = a.getReadPointer (a.getNumChannels() - 1);
    const int len = a.getNumSamples();
    const float choke = (float) std::exp (-1. / (.01 * sr));
    const int diveEnd = (int) (.35 * sr);
    const auto at = [len] (const float* p, double pos)            // four-point Hermite
    {
        const int i = (int) std::floor (pos); const float t = (float) (pos - i);
        const auto g = [p, len] (int j) { return j < 0 || j >= len ? 0.f : p[j]; };
        const float y0 = g (i - 1), y1 = g (i), y2 = g (i + 1), y3 = g (i + 2);
        const float c1 = .5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - .5f * y3, c3 = .5f * (y3 - y0) + 1.5f * (y1 - y2);
        return ((c3 * t + c2) * t + c1) * t + y1;
    };
    for (int i = v.delay; i < n; ++i)
    {
        if (v.pos >= v.end) { v.s = nullptr; return; }
        float g = v.gain * v.env;
        if (v.age < v.attack) g *= (float) v.age / (float) v.attack;
        else if (v.back && v.age < 64) g *= (float) v.age / 64.f;
        const double pos = v.back ? v.end - 1 - v.pos : v.pos;
        l[i] += g * at (L, pos); r[i] += g * (L == R ? at (L, pos) : at (R, pos));
        v.pos += v.rate;
        if (v.dive > 0 && v.age < diveEnd) v.rate *= v.dive;
        if (v.age >= v.cutAt) v.env *= v.cutK;
        if (v.age >= v.lenAt) v.env *= v.lenK;
        if (v.choked) v.env *= choke;
        ++v.age;
    }
    v.delay = 0;
    if (v.env < 1e-4f) v.s = nullptr;
}

// ---------- the master effects on one output ----------
void Engine::processStrip (Strip& s, float* l, float* r, int n, const EngineSettings& set, bool effects)
{
    const float bedre = effects ? set.fx[fxBedre] : 0, smash = effects ? jmin (1.f, set.fx[fxSmash] + bedre * .3f) : 0, dark = effects ? set.fx[fxDark] : 0;
    const float T = -smash * 42, slope = 1.f / (1 + smash * 14) - 1, knee = 30;
    const auto reduce = [=] (float dB) { const float o = dB - T; return o <= 0 ? 0.f : o < knee ? slope * o * o / (2 * knee) : slope * (o - knee / 2); };
    const float makeup = -.6f * reduce (0);
    const float att = 1 - (float) std::exp (-1. / (.003 * sr)), rel = 1 - (float) std::exp (-1. / (.25 * sr));
    const float preTo = .5f + smash * 1.8f + bedre * .6f, wetTo = jmin (1.f, smash * 10);
    const float cut = 18000.f * std::pow (.05f, jmin (1.1f, dark * .75f + bedre * .5f));
    if (s.fresh) { s.pre = preTo; s.wet = wetTo; s.cutoff = cut; s.fresh = false; }
    const float ease = 1 - (float) std::exp (-1. / (.02 * sr));
    s.cutoff += (cut - s.cutoff) * jmin (1.f, ease * (float) n);
    s.lp.low (s.cutoff, 1.1, sr);
    const float lpTo = dark > 0 || bedre > 0 || s.cutoff < 17900 ? 1.f : 0.f;
    for (int i = 0; i < n; ++i)
    {
        s.pre += (preTo - s.pre) * ease; s.wet += (wetTo - s.wet) * ease;
        float x = l[i], y = r[i];
        if (s.wet > 1e-4f)
        {
            const float peak = jmax (std::abs (x), std::abs (y)), to = peak > 1e-5f ? reduce (20 * std::log10 (peak)) : 0.f;
            s.reduction += (to - s.reduction) * (to < s.reduction ? att : rel);
            const float g = std::pow (10.f, (s.reduction + makeup) * .05f) * s.pre;
            x += s.wet * (std::tanh (2 * jlimit (-1.f, 1.f, x * g)) - x);
            y += s.wet * (std::tanh (2 * jlimit (-1.f, 1.f, y * g)) - y);
        }
        const float a = s.lp.run (0, x), b = s.lp.run (1, y);
        l[i] = lpTo > 0 ? a : x; r[i] = lpTo > 0 ? b : y;
    }
}

// ---------- one block of audio ----------
void Engine::process (float* const* out, int total, const EngineSettings& set, double ticksPerSample, int latency)
{
    const auto pairOf = [&] (int p) { return out[p * 2] != nullptr ? p : 0; };
    const float alive = set.fx[fxAlive];
    const auto shift = [&] (int slot) { return latency + (int) ((set.drum[(size_t) slotDrum[slot]].time + random.nextFloat() * 16 * alive) * .001 * sr); };
    for (int c = 0; c < numPairs * 2; ++c) if (out[c] != nullptr) juce::FloatVectorOperations::clear (out[c], total);
    for (int i = 0; i < numPending; ++i)                          // what hit() handed over gets its drum's own timing
        if (auto& p = pending[(size_t) i]; p.raw) { p.raw = false; p.time = jmax (now, p.time + shift (p.slot)); }

    std::array<float, chunk> dl, dr, bl[numPairs], br[numPairs];
    for (int pos = 0; pos < total; pos += chunk)
    {
        const int n = jmin (chunk, total - pos);

        if (block != nullptr)                                     // the groove player
        {
            const double end = tick + n * ticksPerSample;
            while (nextNote < block->notes.size() && block->notes[nextNote].tick < end)
            {
                const auto& e = block->notes[nextNote++]; const int slot = slotForNote (e.note);
                if (slot >= 0 && numPending < (int) pending.size())
                    pending[(size_t) numPending++] = { jmax (now, now + (juce::int64) (jmax (0., e.tick - tick) / ticksPerSample) + shift (slot)), slot, e.vel / 127.f, false, false };
            }
            tick = end;
            if (tick >= block->length) { if (looping) { tick -= block->length; nextNote = 0; } else block = nullptr; }
        }
        for (int i = 0; i < numPending;)                          // start what is due
        {
            const auto p = pending[(size_t) i];
            if (p.time < now + n) { pending[(size_t) i] = pending[(size_t) --numPending]; start (p, (int) std::max<juce::int64> (0, p.time - now), set); }
            else ++i;
        }

        // the drums, each through its own channel
        bool used[numPairs] {}; bool sending = false;
        send.clear(); auto* sendL = send.getWritePointer (0); auto* sendR = send.getWritePointer (1);
        const float glide = 1 - (float) std::exp (-n / (.012 * sr)), k = 1 - (float) std::exp (-1. / (.008 * sr));
        const float muchFrom = much; much += (set.fx[fxMuch] * set.fx[fxMuch] * 3 - much) * glide;
        const float muchStep = (much - muchFrom) / (float) n;
        for (int d = 0; d < numDrums; ++d)
        {
            auto& c = channels[(size_t) d]; const auto& q = set.drum[(size_t) d];
            dl.fill (0); dr.fill (0); bool active = false;
            for (auto& v : voices) if (v.s != nullptr && v.drum == d) { renderVoice (v, dl.data(), dr.data(), n); active = true; }
            for (auto& b : bursts)
                if (b.on && b.drum == d)
                {
                    active = true;
                    for (int i = b.delay; i < n; ++i)
                    {
                        const float x = random.nextFloat() * 2 - 1, y = b.b0 * x + b.z1; b.z1 = b.b1 * x - b.a1 * y + b.z2; b.z2 = b.b2 * x - b.a2 * y;
                        dl[(size_t) i] += y * b.amp; dr[(size_t) i] += y * b.amp; b.amp *= b.k;
                    }
                    b.delay = 0; if (b.amp < .0008f) b.on = false;
                }
            const bool wasQuiet = c.quiet > sr * .3;
            c.quiet = active ? 0 : jmin (1 << 24, c.quiet + n);
            const float halfPi = juce::MathConstants<float>::halfPi;
            const float gainTo = (q.vol / .7f) * (q.vol / .7f), revTo = q.rev * q.rev * 2, leftTo = q.pan > 0 ? std::cos (q.pan * halfPi) : 1, rightTo = q.pan < 0 ? std::cos (q.pan * halfPi) : 1;
            if (wasQuiet) { c.gain = gainTo; c.left = leftTo; c.right = rightTo; c.rev = revTo; c.tone = q.tone; c.body = q.body; c.lp.clear(); c.hi.clear(); c.lo.clear(); }
            if (c.quiet > sr * .3) continue;
            c.tone += (q.tone - c.tone) * glide; c.body += (q.body - c.body) * glide;
            const bool lp = c.tone < -.002f, hi = c.tone > .002f, lo = std::abs (c.body) > .002f;
            if (lp) c.lp.low (20000 * std::pow (.03, (double) -c.tone), 1.1, sr);
            if (hi) c.hi.shelf (true, 5000, c.tone * 14, sr);
            if (lo) c.lo.shelf (false, 180, c.body * 12, sr);
            const float steps = q.crush > 0 ? std::round (22 - q.crush * 19) : 0;
            const auto crunch = [steps] (float x) { const float a = std::round (std::sqrt (jmin (1.f, std::abs (x))) * steps) / steps; return x < 0 ? -a * a : a * a; };
            const auto pair = (size_t) pairOf (q.pair);
            if (! used[pair]) { used[pair] = true; bl[pair].fill (0); br[pair].fill (0); }
            for (int i = 0; i < n; ++i)
            {
                const auto j = (size_t) i;
                c.gain += (gainTo - c.gain) * k; c.left += (leftTo - c.left) * k; c.right += (rightTo - c.right) * k; c.rev += (revTo - c.rev) * k;
                float x = dl[j] * c.gain, y = dr[j] * c.gain;
                if (steps > 0) { x = crunch (x); y = crunch (y); }
                if (lp) { x = c.lp.run (0, x); y = c.lp.run (1, y); }
                if (hi) { x = c.hi.run (0, x); y = c.hi.run (1, y); }
                if (lo) { x = c.lo.run (0, x); y = c.lo.run (1, y); }
                x *= c.left; y *= c.right;
                bl[pair][j] += x; br[pair][j] += y;
                const float s = c.rev + muchFrom + muchStep * (float) i;
                sendL[i] += x * s; sendR[i] += y * s;
            }
            if (c.rev > 1e-5f || much > 1e-5f) sending = true;
        }

        // the master effects, once per output so the drums stay apart
        const auto verbPair = (size_t) pairOf (set.verbPair);
        for (size_t p = 0; p < numPairs; ++p)
        {
            if (out[p * 2] == nullptr) continue;
            auto& s = strips[p]; s.quiet = used[p] ? 0 : jmin (1 << 24, s.quiet + n);
            if (s.quiet > sr) { s = {}; continue; }
            if (! used[p]) { bl[p].fill (0); br[p].fill (0); used[p] = true; }
            processStrip (s, bl[p].data(), br[p].data(), n, set, ! (set.clean && p != verbPair));
        }
        if (sending) reverbTail = (int) (sr * 2.5);
        if (reverbTail > 0)
        {
            reverbTail -= n;
            juce::dsp::AudioBlock<float> in (send), o (wet);
            auto a = in.getSubBlock (0, (size_t) n), b = o.getSubBlock (0, (size_t) n);
            reverb.process (juce::dsp::ProcessContextNonReplacing<float> (a, b));
            auto* wl = wet.getWritePointer (0); auto* wr = wet.getWritePointer (1);
            const float cut = 18000.f * std::pow (.05f, jmin (1.1f, set.fx[fxDark] * .75f + set.fx[fxBedre] * .5f));
            verb.lp.low (cut, 1.1, sr);
            if (! used[verbPair]) { bl[verbPair].fill (0); br[verbPair].fill (0); used[verbPair] = true; }
            for (int i = 0; i < n; ++i)
            {
                bl[verbPair][(size_t) i] += verb.lp.run (0, std::tanh (2 * jlimit (-1.f, 1.f, wl[i])));
                br[verbPair][(size_t) i] += verb.lp.run (1, std::tanh (2 * jlimit (-1.f, 1.f, wr[i])));
            }
            if (reverbTail <= 0) { reverb.reset(); verb.lp.clear(); }
        }
        // Dirt: hiss that breathes in while the drums play and out when they stop
        bedHold = jmax (0, bedHold - n);
        const float bedTo = bedHold > 0 ? set.fx[fxDirt] * set.fx[fxDirt] * .09f : 0;
        if (bedTo > 0 || bedLevel > 1e-6f)
        {
            const float slow = 1 - (float) std::exp (-1. / ((bedTo > bedLevel ? .03 : .25) * sr));
            if (! used[0]) { bl[0].fill (0); br[0].fill (0); used[0] = true; }
            for (size_t i = 0; i < (size_t) n; ++i)
            {
                bedLevel += (bedTo - bedLevel) * slow;
                const float x = bedLp.run (0, random.nextFloat() * 2 - 1) * bedLevel * 1.41f;
                bl[0][i] += x; br[0][i] += x;
            }
        }
        for (size_t p = 0; p < numPairs; ++p)
            if (used[p] && out[p * 2] != nullptr)
                for (int i = 0; i < n; ++i) { out[p * 2][pos + i] = bl[p][(size_t) i] * outGain; out[p * 2 + 1][pos + i] = br[p][(size_t) i] * outGain; }
        now += n;
    }
}
