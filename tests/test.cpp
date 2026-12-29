// Checks the plugin without a DAW: sounds, outputs, grooves, MIDI files, saving, and pictures of the window.
#include "../Source/Editor.h"
#include <iostream>
static int failed = 0;
#define CHECK(x) do { const bool ok = (x); if (! ok) ++failed; std::cout << (ok ? "ok    " : "FAIL  ") << #x << std::endl; } while (0)
static float db (float x) { return juce::Decibels::gainToDecibels (x, -120.f); }
struct Head : juce::AudioPlayHead { double bpm = 100, ppq = 0; bool roll = false; juce::Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (bpm); i.setPpqPosition (ppq); i.setPpqPositionOfLastBarStart (std::floor (ppq / 4) * 4); i.setIsPlaying (roll); return i; } };
static juce::AudioBuffer<float> run (BedreProcessor& p, std::vector<std::pair<int, int>> notes, double secs, int vel = 120, int block = 512)
{
    const double sr = p.getSampleRate(); juce::AudioBuffer<float> all (p.getTotalNumOutputChannels(), (int) (secs * sr)); all.clear();
    for (int at = 0; at < all.getNumSamples(); at += block)
    {
        const int n = juce::jmin (block, all.getNumSamples() - at); juce::AudioBuffer<float> b (all.getNumChannels(), n); juce::MidiBuffer m;
        for (auto& e : notes) if (e.first >= at && e.first < at + n) m.addEvent (juce::MidiMessage::noteOn (10, e.second, (juce::uint8) vel), e.first - at);
        b.clear(); p.processBlock (b, m); for (int c = 0; c < b.getNumChannels(); ++c) all.copyFrom (c, at, b, c, 0, n);
    }
    return all;
}
static float peak (const juce::AudioBuffer<float>& b, int ch, int from = 0, int n = -1) { return b.getMagnitude (ch, from, n < 0 ? b.getNumSamples() - from : n); }
static void pump (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); }
int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 1 && juce::String (argv[1]) == "--updates")             // asks the real GitHub; a busy build machine can be told to wait (403 or 429)
    {
        Updates u; int status = 0; const auto v = u.ask (status); std::cout << "GitHub said " << status << ", newest version " << (v.isEmpty() ? "none" : v) << std::endl;
        return (status == 200 && v.isNotEmpty()) || status == 403 || status == 429 ? 0 : 1;
    }
    const juce::File shots (argc > 1 ? argv[1] : "/tmp/shots"); shots.createDirectory();
    auto t0 = juce::Time::getMillisecondCounterHiRes(); BedreProcessor p; std::cout << "start-up ms " << juce::Time::getMillisecondCounterHiRes() - t0 << std::endl;
    CHECK (p.library->families.size() == 137);
    for (int k = 0; k < numKits; ++k) for (int s = 0; s < numSlots; ++s) if (p.library->bank()->kits[k][s].empty()) { ++failed; std::cout << "FAIL no sound " << k << " " << s << std::endl; }
    p.setRateAndBufferSizeDetails (44100, 512); p.prepareToPlay (44100, 512);
    CHECK (p.getTotalNumOutputChannels() == 16);

    const int notes[] = { 36, 38, 42, 46, 43, 45, 48, 49, 51, 37, 39 };
    for (int k = 0; k < numKits; ++k) { p.load ("k" + juce::String (k), false); std::cout << kitName (k).paddedRight (' ', 13); for (int n : notes) { auto b = run (p, { { 100, n } }, .8); const float x = db (peak (b, 0)); std::cout << juce::String (x, 1).paddedLeft (' ', 7); if (x < -40 || x > 0) { ++failed; std::cout << " FAIL"; } } std::cout << std::endl; }
    p.load ("k2", false);
    { auto b = run (p, { { 1000, 36 } }, .5); int on = 0; while (std::abs (b.getSample (0, on)) < .02f) ++on; std::cout << "onset " << on << std::endl; CHECK (on >= 1000 && on < 1900); }
    { auto a = db (peak (run (p, { { 0, 36 } }, .5, 127), 0)), c = db (peak (run (p, { { 0, 36 } }, .5, 40), 0)); std::cout << "loud " << a << " soft " << c << std::endl; CHECK (a - c > 9); }
    // closed hat cuts open hat
    { auto a = run (p, { { 0, 46 } }, .6), b = run (p, { { 0, 46 }, { 8000, 42 } }, .6); CHECK (db (peak (b, 0, 18000, 4000)) < db (peak (a, 0, 18000, 4000)) - 10); }
    // the outputs
    { p.set (p.multi, 1); auto b = run (p, { { 0, 36 }, { 0, 38 }, { 0, 42 }, { 0, 48 }, { 0, 49 }, { 0, 37 } }, .5); bool all = true; for (int i = 1; i <= 6; ++i) all = all && peak (b, i * 2) > .005f; CHECK (all); CHECK (peak (b, 0) == 0); CHECK (peak (b, 14) == 0);
      auto k = run (p, { { 0, 36 } }, .5); CHECK (peak (k, 2) > .1f && peak (k, 4) == 0); p.set (p.fx[fxMuch], .6f); k = run (p, { { 20000, 38 } }, 2); std::cout << "reverb out " << db (peak (k, 14)) << std::endl; CHECK (peak (k, 14) > .005f); p.set (p.multi, 0); p.set (p.fx[fxMuch], 0); run (p, {}, 3); }
    // every setting at its extremes stays finite and changes the sound
    p.set (p.fx[fxAlive], 0); auto base = run (p, { { 0, 38 } }, .6);
    auto differs = [&] (juce::RangedAudioParameter* q, float v, const char* n) { const float old = p.get (q); run (p, {}, .5); p.set (q, v); pump (5); auto b = run (p, { { 0, 38 } }, .6); float d = 0, m = 0; for (int i = 0; i < b.getNumSamples(); ++i) { d = juce::jmax (d, std::abs (b.getSample (0, i) - base.getSample (0, i)) + std::abs (b.getSample (1, i) - base.getSample (1, i))); m = juce::jmax (m, std::abs (b.getSample (0, i))); } const bool ok = std::isfinite (m) && m < 3 && d > .004f; if (! ok) ++failed; std::cout << (ok ? "ok    " : "FAIL  ") << n << " " << v << " peak " << juce::String (db (m), 1) << " change " << juce::String (d, 3) << std::endl; p.set (q, old); pump (5); };
    for (int i = 0; i < numFx - 1; ++i) differs (p.fx[i], 1, fxParams[i].name);
    for (int i = 0; i < numDrumParams; ++i) { const auto& q = drumParams[i]; if (i != dDyn) { if (q.min < 0) differs (p.dp[snare][i], q.min, q.name); if (q.def != q.max) differs (p.dp[snare][i], q.max, q.name); else differs (p.dp[snare][i], .2f, q.name); } }
    { p.set (p.dp[snare][dTime], -30); pump (30); CHECK (p.getLatencySamples() == 1323); p.set (p.dp[snare][dTime], 0); pump (30); CHECK (p.getLatencySamples() == 0); }
    // each kit's drum keeps its own tuning
    { p.set (p.dp[snare][dPitch], 5); p.setKit (snare, 4); CHECK (p.get (p.dp[snare][dPitch]) == 0); p.setKit (snare, 2); CHECK (p.get (p.dp[snare][dPitch]) == 5); CHECK (p.current == "mix" && p.mixFrom() == "Skumji"); }
    p.locked[kick] = true; p.load ("k6", false); CHECK (p.kit[kick]->getIndex() == 2 && p.kit[snare]->getIndex() == 6 && p.kept() == 1); p.locked[kick] = false; p.load ("mix", false); CHECK (p.kit[snare]->getIndex() == 2);
    // the song remembers it all
    { p.family = 40; p.variation = 1; juce::MemoryBlock m; p.getStateInformation (m); BedreProcessor q; q.setStateInformation (m.getData(), (int) m.getSize()); CHECK (q.get (q.dp[snare][dPitch]) == 5 && q.current == "mix" && q.family == 40 && q.variation == 1 && q.kit[snare]->getIndex() == 2); pump (20); CHECK (q.get (q.dp[snare][dPitch]) == 5); }
    p.set (p.dp[snare][dPitch], 0); p.set (p.fx[fxAlive], .2f);
    // grooves
    { Head h; p.setPlayHead (&h); int bad = 0, count = 0; for (size_t f = 0; f < p.library->families.size(); ++f) { p.family = (int) f; for (int s = 0; s < 6; ++s) for (int v = 0; p.block (s, v); ++v) { ++count; const auto m = p.midi (s, v); juce::MemoryInputStream in (m, false); juce::MidiFile file; const auto* b = p.block (s, v); int ons = 0; juce::String sig; if (! file.readFrom (in) || file.getNumTracks() != 1) { ++bad; continue; } for (auto* e : *file.getTrack (0)) { ons += e->message.isNoteOn(); if (e->message.isTimeSignatureMetaEvent()) { int n = 0, d = 0; e->message.getTimeSignatureInfo (n, d); sig = juce::String (n) + "/" + juce::String (d); } } if (ons != (int) b->notes.size() || file.getLastTimestamp() != b->length || sig != p.library->families[f].signature() || b->length != b->bars * (sig == "4/4" ? 384 : 288)) ++bad; const auto& name = p.library->families[f].name; if ((name == "Slow Dance" || name == "Slow Six") ? sig != "6/8" : name.contains ("Waltz") ? sig != "3/4" : sig != "4/4") ++bad; } }
      std::cout << count << " blocks, bad " << bad << std::endl; CHECK (count == 4293 && bad == 0);
      p.family = 0; p.section = 1; p.variation = 0; p.startGroove(); auto b = run (p, {}, 6); CHECK (p.isPlaying() && peak (b, 0) > .1f); std::cout << "groove peak " << db (peak (b, 0)) << std::endl; p.stopGroove(); run (p, {}, .1); CHECK (! p.isPlaying());
      auto f = p.writeBlock (1, 0); CHECK (f.hasFileExtension ("mid") && f.getSize() > 50); std::cout << f.getFullPathName() << std::endl;
      p.library->settings.setValue ("drag", "audio"); t0 = juce::Time::getMillisecondCounterHiRes(); f = p.writeBlock (1, 0); std::cout << f.getFileName() << " " << f.getSize() << " bytes, ms " << juce::Time::getMillisecondCounterHiRes() - t0 << std::endl; CHECK (f.getSize() > 1000000); p.library->settings.setValue ("drag", "midi"); p.setPlayHead (nullptr); }
   #if JUCE_LINUX
    CHECK (dragName (juce::File (juce::String::fromUTF8 ("/tmp/Bedre/Bedre Guļa+1.mid"))) == "file:///tmp/Bedre/Bedre%20Gu%C4%BCa%2B1.mid");
   #endif
    // your own sounds
    { auto dir = Library::soundsFolder().getChildFile (kitName (2)).getChildFile ("Snare"); if (! dir.getChildFile ("x.wav").exists()) { dir.createDirectory(); auto w = dir.getChildFile ("x.wav"); { juce::AudioBuffer<float> b (1, 4410); for (int i = 0; i < 4410; ++i) b.setSample (0, i, .5f * std::sin (i * .1f)); std::unique_ptr<juce::OutputStream> os = w.createOutputStream(); auto wr = juce::WavAudioFormat().createWriterFor (os, juce::AudioFormatWriterOptions{}.withSampleRate (44100).withNumChannels (1).withBitsPerSample (16)); wr->writeFromAudioSampleBuffer (b, 0, 4410); }
      p.reloadSounds(); pump (50); CHECK (p.library->replaced == 1 && p.library->bank()->kits[2][sSnare].size() == 1); w.deleteFile(); p.reloadSounds(); pump (50); CHECK (p.library->replaced == 0 && p.library->bank()->kits[2][sSnare].size() == 4); } }
    // speed
    { p.set (p.fx[fxMuch], .4f); p.set (p.fx[fxSmash], .4f); p.startGroove(); t0 = juce::Time::getMillisecondCounterHiRes(); run (p, {}, 20, 100, 128); std::cout << "cpu % of one core " << (juce::Time::getMillisecondCounterHiRes() - t0) / 200 << std::endl; p.stopGroove(); run (p, {}, .1); p.set (p.fx[fxMuch], 0); p.set (p.fx[fxSmash], 0); }
    // the update notice
    { auto& s = p.library->settings; for (auto* k : { "latest", "skipped", "updates" }) s.removeValue (k); s.setValue ("lastCheck", juce::String (juce::Time::currentTimeMillis() / 1000));
      CHECK (Updates::later ("1.0.10", "1.0.9") && Updates::later ("1.1", "1.0.9") && ! Updates::later ("1.0.2", "1.0.2") && ! Updates::later ("1.0.1", "1.0.2") && ! Updates::later ("junk", "1.0.2") && ! Updates::later ("", "1.0.2"));
      const auto json = [] (const char* tag, const char* state) { return juce::String (R"({"tag_name":")") + tag + R"(","assets":[{"name":"Bedre.Setup.exe","state":")" + state + R"("},{"name":"Bedre.pkg","state":")" + state + R"("},{"name":"Bedre.1.0.2.Linux.tar.gz","state":")" + state + R"("}]})"; };
      CHECK (Updates::versionIn (json ("v9.1.0", "uploaded")) == "9.1.0" && Updates::versionIn (json ("9.1.0", "uploaded")) == "9.1.0"); CHECK (Updates::versionIn (json ("v9.1.0", "starter")).isEmpty() && Updates::versionIn (json ("beta", "uploaded")).isEmpty() && Updates::versionIn ("<html>").isEmpty() && Updates::versionIn ({}).isEmpty());
      CHECK (Updates::offered (s).isEmpty()); s.setValue ("latest", "9.1.0"); CHECK (Updates::offered (s) == "9.1.0"); Updates::skip (s); CHECK (Updates::offered (s).isEmpty() && Updates::available (s) == "9.1.0"); s.setValue ("latest", "9.2.0"); CHECK (Updates::offered (s) == "9.2.0");
      s.setValue ("updates", false); CHECK (Updates::available (s).isEmpty()); s.setValue ("updates", true); s.removeValue ("latest"); s.removeValue ("skipped"); }
    // pictures
    p.load ("k2", false); for (size_t i = 0; i < p.library->families.size(); ++i) if (p.library->families[i].name == "Sad") p.family = (int) i; p.section = 1; p.variation = 0;
    { std::unique_ptr<juce::AudioProcessorEditor> ed (p.createEditor()); auto& e = *dynamic_cast<BedreEditor*> (ed.get()); auto shot = [&] (const char* n) { pump (120); auto f = shots.getChildFile (n); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (e.createComponentSnapshot (e.getLocalBounds(), true, 1.5f), o); };
      shot ("main.png"); e.open (Panel::drum, snare); shot ("drum.png"); e.open (Panel::kits); shot ("kits.png"); e.open (Panel::grooves); shot ("grooves.png"); { const int was = p.family; for (size_t i = 0; i < p.library->families.size(); ++i) if (p.library->families[i].name == "Slow Six") p.family = (int) i; e.query = "/8"; e.open (Panel::grooves); shot ("signatures.png"); p.family = was; e.query = {}; e.open (Panel::grooves); } e.open (Panel::settings); shot ("settings.png"); p.set (p.multi, 1); e.open (Panel::settings); shot ("settings2.png"); p.set (p.multi, 0); e.close(); pump (50); p.setKit (hat, 7); shot ("mix.png"); e.open (Panel::kits); shot ("kits2.png"); e.close(); pump (50);
      auto& s = p.library->settings; s.setValue ("latest", "9.1.0"); e.showUpdate(); shot ("update.png"); e.open (Panel::settings); shot ("update-settings.png"); p.set (p.multi, 1); e.open (Panel::settings); shot ("update-settings2.png"); p.set (p.multi, 0); e.close(); pump (50); Updates::skip (s); e.showUpdate(); shot ("update-skipped.png"); s.removeValue ("latest"); s.removeValue ("skipped"); }
    std::cout << (failed ? "FAILED " : "ALL OK ") << failed << std::endl; return failed != 0;
}
