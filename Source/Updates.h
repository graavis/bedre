// Asks GitHub which Bedre is the newest, at most once a day and only while a window is open. It sends nothing about the
// person or the song, never touches the audio, and says nothing when there is no connection.
#pragma once
#include "Library.h"

class Updates : private juce::Thread
{
public:
    Updates() : Thread ("Bedre updates") {}
    ~Updates() override;

    // message thread only
    void look (juce::PropertiesFile&);                                  // starts the question if it is time for it
    bool collect (juce::PropertiesFile&);                               // true once, when an answer has arrived
    static bool on (juce::PropertiesFile& s) { return s.getBoolValue ("updates", true); }
    void setOn (juce::PropertiesFile&, bool);
    static juce::String available (juce::PropertiesFile&);              // the newer version that is out, or nothing
    static juce::String offered (juce::PropertiesFile&);                // the same, unless the person skipped it
    static void skip (juce::PropertiesFile& s) { s.setValue ("skipped", available (s)); }
    static void openDownload() { juce::URL ("https://github.com/graavis/bedre/releases/latest").launchInDefaultBrowser(); }

    static juce::String versionIn (const juce::String& json);           // from GitHub's answer; nothing unless it has an installer
    static bool later (const juce::String& a, const juce::String& b);   // is a newer than b?
    juce::String ask (int& status);                                     // waits for the answer

private:
    void run() override;
    juce::CriticalSection lock; juce::WebInputStream* stream = nullptr; juce::String answer; std::atomic<bool> done { false };
};
