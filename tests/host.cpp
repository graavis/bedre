// A tiny DAW for checking an installed Bedre from the outside.
//   BedreHost names <Bedre.vst3> <maker>     every maker name inside the VST3 itself, as a DAW reads them
//   BedreHost save <plugin> <song>           changes every setting and saves them the way a DAW saves a song
//   BedreHost open <plugin> <song>           opens that song: same plugin ID, same settings
#include <juce_audio_processors/juce_audio_processors.h>
#include <pluginterfaces/base/ipluginbase.h>
#include <iostream>
#if JUCE_MAC
 #include <CoreFoundation/CoreFoundation.h>
#endif
using namespace juce;
static bool fine (bool ok, const String& s) { std::cout << (ok ? "ok    " : "FAIL  ") << s << std::endl; return ok; }

static int names (const File& plugin, const String& maker)
{
   #if JUCE_WINDOWS
    const auto lib = plugin.getChildFile ("Contents/x86_64-win/Bedre.vst3");
   #elif JUCE_MAC
    const auto lib = plugin.getChildFile ("Contents/MacOS/Bedre");
   #else
    const auto lib = plugin.getChildFile ("Contents/x86_64-linux/Bedre.so");
   #endif
    DynamicLibrary l; if (! fine (l.open (lib.getFullPathName()), "opens " + lib.getFullPathName())) return 1;
    auto* get = (Steinberg::IPluginFactory* (PLUGIN_API*)()) l.getFunction ("GetPluginFactory"); if (! fine (get != nullptr, "has a factory")) return 1;
    auto* f = get(); bool ok = true; Steinberg::PFactoryInfo fi; f->getFactoryInfo (&fi); ok &= fine (maker == String::fromUTF8 (fi.vendor), "factory: " + String::fromUTF8 (fi.vendor));
    Steinberg::IPluginFactory3* f3 = nullptr; const Steinberg::TUID iid = INLINE_UID (0x4555A2AB, 0xC1234E57, 0x9B122910, 0x36878931);
    if (! fine (f->queryInterface (iid, (void**) &f3) == Steinberg::kResultOk && f3 != nullptr, "has Unicode names")) return 1;
    for (int i = 0; i < f3->countClasses(); ++i)
    {
        Steinberg::PClassInfo2 a; Steinberg::PClassInfoW w; ok &= fine (f3->getClassInfo2 (i, &a) == Steinberg::kResultOk && f3->getClassInfoUnicode (i, &w) == Steinberg::kResultOk, "class " + String (i));
        const String u (CharPointer_UTF16 ((const CharPointer_UTF16::CharType*) w.vendor)), n (CharPointer_UTF16 ((const CharPointer_UTF16::CharType*) w.name));
        ok &= fine (maker == String::fromUTF8 (a.vendor), "  plain:   " + String::fromUTF8 (a.vendor)); ok &= fine (maker == u, "  Unicode: " + u); ok &= fine (n == "Bedre", "  plugin:  " + n);
    }
    return ok ? 0 : 1;
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; if (argc < 4) return 2;
    const String what { CharPointer_UTF8 (argv[1]) }; const auto at = [&] (int i) { return File::getCurrentWorkingDirectory().getChildFile (String (CharPointer_UTF8 (argv[i]))); }; const auto plugin = at (2);
    if (what == "names") return names (plugin, String (CharPointer_UTF8 (argv[3])));
    OwnedArray<PluginDescription> found; VST3PluginFormat vst3; AudioPluginFormat* format = &vst3;
   #if JUCE_MAC
    AudioUnitPluginFormat au; if (plugin.hasFileExtension ("component")) format = &au;
   #endif
    format->findAllTypesForFile (found, plugin.getFullPathName()); if (! fine (found.size() == 1, "one plugin in " + plugin.getFullPathName())) return 1;
    auto& d = *found[0]; String error; auto p = format->createInstanceFromDescription (d, 44100, 512, error); if (! fine (p != nullptr, "loads " + d.manufacturerName + " " + d.name + " " + d.version + " " + error)) return 1;
    const auto song = at (3); Array<AudioProcessorParameter*> ps; for (auto* x : p->getParameters()) if (! x->getName (40).startsWith ("MIDI CC")) ps.add (x); const auto pump = [] { MessageManager::getInstance()->runDispatchLoopUntil (300); };
    if (what == "save")
    {
        Random r (7); for (auto* x : ps) x->setValue (r.nextFloat());
        p->prepareToPlay (44100, 512); { AudioBuffer<float> b (jmax (p->getTotalNumInputChannels(), p->getTotalNumOutputChannels()), 512); MidiBuffer m; for (int i = 0; i < 20; ++i) { b.clear(); p->processBlock (b, m); } } pump();
        MemoryBlock m; p->getStateInformation (m); XmlElement x ("SONG"); x.setAttribute ("id", String::toHexString (d.uniqueId)); x.setAttribute ("state", m.toBase64Encoding());
        p->setStateInformation (m.getData(), (int) m.getSize()); pump(); // what this version itself reads back: a switch set to 0.3 becomes 0
        String v; for (auto* q : ps) v << String (q->getValue(), 5) << " "; x.setAttribute ("values", v.trim()); x.setAttribute ("version", d.version);
        return fine (m.getSize() > 500 && x.writeTo (song), "saved " + String (ps.size()) + " settings") ? 0 : 1;
    }
    auto x = parseXML (song); if (! fine (x != nullptr, "song")) return 1;
    bool ok = fine (x->getStringAttribute ("id") == String::toHexString (d.uniqueId), "same plugin ID as in " + x->getStringAttribute ("version"));
    const auto v = StringArray::fromTokens (x->getStringAttribute ("values"), " ", ""); ok &= fine (v.size() == ps.size(), String (v.size()) + " settings in the song, " + String (ps.size()) + " here");
    MemoryBlock m; m.fromBase64Encoding (x->getStringAttribute ("state")); int before = 0, after = 0;
    for (int i = 0; i < jmin (v.size(), ps.size()); ++i) before += std::abs (ps[i]->getValue() - v[i].getFloatValue()) > .002f;
    p->setStateInformation (m.getData(), (int) m.getSize()); pump();
    for (int i = 0; i < jmin (v.size(), ps.size()); ++i) if (std::abs (ps[i]->getValue() - v[i].getFloatValue()) > .002f) { ++after; std::cout << "  " << ps[i]->getName (40) << " " << v[i] << " " << ps[i]->getValue() << std::endl; }
    ok &= fine (before > 20 && after == 0, String (before) + " settings differed before opening the song, " + String (after) + " after"); return ok ? 0 : 1;
}
