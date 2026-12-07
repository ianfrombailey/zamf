// what each platform layer gives the neutral port code (src/Port/Java, src/Port/Android).
#pragma once

#include <string>

namespace port {

// the folder holding the apk's assets (data.blpk, data_load.blpk, the sounds).
std::string AssetsDir();
// the folder for the game's own files (android's files dir) and its cache.
std::string FilesDir();
std::string CacheDir();

// an ios style language code ("en", "fr", "zh-Hans") and a two letter country code.
std::string Language();
std::string Country();

// shows the frame drawn so far.
void Present();
void ShowAlert(const std::string& title, const std::string& message, const std::string& button);
void OpenUrl(const std::string& url);
void SetClipboard(const std::string& text);
void Quit();

// text entry for the game's keyboard requests: the platform shows or hides its keyboard and sends typed text with
// KeyboardType/KeyboardBackspace/KeyboardEnter.
void ShowKeyboard(bool visible);
void KeyboardType(const std::string& text);
void KeyboardBackspace();
void KeyboardEnter();
bool KeyboardActive();
// for a platform keyboard that edits the whole text: the text so far, its longest length, and the edited text.
std::string KeyboardText();
int KeyboardMaxLength();
void KeyboardReplace(const std::string& text);

// runs the game's pending audio callbacks on the game thread.
void PumpSound();

}
