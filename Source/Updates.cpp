#include "Updates.h"
using juce::String;

static juce::Array<int> numbers (const String& v)                       // "1.0.2", or nothing if it is anything else
{
    juce::Array<int> r; const auto parts = juce::StringArray::fromTokens (v, ".", "");
    if (parts.size() < 2 || parts.size() > 4) return {};
    for (auto& t : parts) { if (t.isEmpty() || t.length() > 4 || ! t.containsOnly ("0123456789")) return {}; r.add (t.getIntValue()); }
    while (r.size() < 4) r.add (0);
    return r;
}
bool Updates::later (const String& a, const String& b)
{
    const auto x = numbers (a), y = numbers (b); if (x.isEmpty() || y.isEmpty()) return false;
    for (int i = 0; i < 4; ++i) if (x[i] != y[i]) return x[i] > y[i];
    return false;
}
String Updates::versionIn (const String& json)
{
   #if JUCE_WINDOWS
    const String installer = ".exe";
   #elif JUCE_LINUX
    const String installer = "Linux.tar.gz";
   #else
    const String installer = ".pkg";
   #endif
    const auto r = juce::JSON::parse (json); const auto v = r["tag_name"].toString().trimCharactersAtStart ("v"); if (numbers (v).isEmpty()) return {};
    if (auto* files = r["assets"].getArray()) for (auto& f : *files) if (f["name"].toString().endsWithIgnoreCase (installer) && f["state"].toString() == "uploaded") return v;
    return {};
}
String Updates::ask (int& status)
{
    juce::WebInputStream s (juce::URL ("https://api.github.com/repos/graavis/bedre/releases/latest"), false); s.withConnectionTimeout (10000).withExtraHeaders ("Accept: application/vnd.github+json");
    { const juce::ScopedLock l (lock); stream = &s; }
    String text; status = 0;
    if (! threadShouldExit() && s.connect (nullptr) && (status = s.getStatusCode()) == 200) { juce::MemoryBlock m; s.readIntoMemoryBlock (m, 1 << 18); text = m.toString(); }
    { const juce::ScopedLock l (lock); stream = nullptr; }
    return versionIn (text);
}
void Updates::run() { int status = 0; const auto v = ask (status); if (threadShouldExit()) return; { const juce::ScopedLock l (lock); answer = v; } done = true; }
Updates::~Updates() { signalThreadShouldExit(); { const juce::ScopedLock l (lock); if (stream != nullptr) stream->cancel(); } stopThread (15000); }

void Updates::look (juce::PropertiesFile& s)
{
    const auto age = juce::Time::currentTimeMillis() / 1000 - s.getValue ("lastCheck").getLargeIntValue();
    if (on (s) && ! isThreadRunning() && ! done && (age < 0 || age >= 86400)) startThread();
}
bool Updates::collect (juce::PropertiesFile& s)
{
    if (! done.exchange (false)) return false;
    s.setValue ("lastCheck", String (juce::Time::currentTimeMillis() / 1000)); const juce::ScopedLock l (lock); if (answer.isNotEmpty()) s.setValue ("latest", answer);
    return true;
}
void Updates::setOn (juce::PropertiesFile& s, bool yes)
{
    s.setValue ("updates", yes); if (! yes) return;
    s.removeValue ("skipped"); s.removeValue ("lastCheck"); look (s);
}
String Updates::available (juce::PropertiesFile& s) { const auto v = s.getValue ("latest"); return on (s) && later (v, JucePlugin_VersionString) ? v : String(); }
String Updates::offered (juce::PropertiesFile& s) { const auto v = available (s); return v == s.getValue ("skipped") ? String() : v; }
