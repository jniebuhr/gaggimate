#ifndef FSUTIL_H
#define FSUTIL_H

#include <ArduinoJson.h>
#include <FS.h>

namespace fs_util {

// Restore an interrupted FAT swap, falling back to reading the retained original in place.
String jsonReadPath(fs::FS &store, const String &path);
bool removeJson(fs::FS &store, const String &path);

// Verify a staged JSON file before replacing the previous version on LittleFS or FAT.
bool saveJson(fs::FS &store, const String &path, const JsonDocument &doc);

// True for dot-files like macOS "._x.json" / ".DS_Store"; GaggiMate never writes those.
bool isHiddenPath(const String &path);

// True when the root holds nothing but hidden entries and OS bookkeeping folders.
bool isEmptyVolume(fs::FS &fs);

// Recursively copies non-hidden files under dir from src to dst, overwriting existing files.
bool copyTree(fs::FS &src, fs::FS &dst, const String &dir = "/");

} // namespace fs_util

#endif
