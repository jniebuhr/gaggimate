#include "FsUtil.h"
#include <Arduino.h>
#include <algorithm>
#include <array>
#include <esp32-hal-psram.h>
#include <esp_log.h>
#include <mutex>

namespace fs_util {

namespace {

constexpr const char *LOG_TAG = "FsUtil";
constexpr size_t COPY_CHUNK = 4096;

std::mutex &jsonMutex() {
    static std::mutex mutex;
    return mutex;
}

String baseName(const String &path) { return path.substring(path.lastIndexOf('/') + 1); }

String joinPath(const String &dir, const String &name) { return dir.endsWith("/") ? dir + name : dir + "/" + name; }

bool copyFile(fs::FS &src, fs::FS &dst, const String &path, uint8_t *buf) {
    File in = src.open(path, "r");
    if (!in)
        return false;
    File out = dst.open(path, "w");
    if (!out) {
        in.close();
        return false;
    }
    bool ok = true;
    size_t n;
    while ((n = in.read(buf, COPY_CHUNK)) > 0) {
        if (out.write(buf, n) != n) {
            ok = false;
            break;
        }
    }
    out.close();
    in.close();
    return ok;
}

bool copyDir(fs::FS &src, fs::FS &dst, const String &dir, uint8_t *buf) {
    File root = src.open(dir);
    if (!root || !root.isDirectory()) {
        if (root)
            root.close();
        return false;
    }
    if (dir != "/" && !dst.exists(dir) && !dst.mkdir(dir)) {
        root.close();
        return false;
    }
    // Names only: openNextFile() would fopen every entry against the 10-file SD_MMC limit.
    bool ok = true;
    bool isDir = false;
    for (String name = root.getNextFileName(&isDir); !name.isEmpty(); name = root.getNextFileName(&isDir)) {
        if (isHiddenPath(name))
            continue;
        const String path = joinPath(dir, baseName(name));
        if (!(isDir ? copyDir(src, dst, path, buf) : copyFile(src, dst, path, buf))) {
            ESP_LOGE(LOG_TAG, "Failed to copy %s", path.c_str());
            ok = false;
        }
        delay(1); // keep the idle task fed on large shot histories
    }
    root.close();
    return ok;
}

bool verifyFile(fs::FS &store, const String &temp, const String &text) {
    File file = store.open(temp, FILE_READ);
    if (!file || file.size() != text.length())
        return false;
    std::array<uint8_t, 128> buffer;
    for (size_t offset = 0; offset < text.length(); offset += buffer.size()) {
        const size_t count = std::min<size_t>(buffer.size(), text.length() - offset);
        if (file.read(buffer.data(), count) != count || memcmp(buffer.data(), text.c_str() + offset, count) != 0)
            return false;
    }
    return true;
}

bool replaceFile(fs::FS &store, const String &temp, const String &path) {
    if (store.rename(temp, path))
        return true;

    // FAT cannot rename over an existing file. Keep the original until the swap succeeds.
    const String backup = path + ".bak";
    if (backup.length() != path.length() + 4 || !store.exists(path) || (store.exists(backup) && !store.remove(backup)) ||
        !store.rename(path, backup))
        return false;
    if (!store.rename(temp, path)) {
        if (!store.rename(backup, path))
            ESP_LOGE(LOG_TAG, "Original file retained at %s", backup.c_str());
        return false;
    }
    store.remove(backup);
    return true;
}

} // namespace

String jsonReadPath(fs::FS &store, const String &path) {
    std::lock_guard<std::mutex> lock(jsonMutex());
    if (store.exists(path))
        return path;
    // A FAT swap may have stopped after moving the original. Never promote unverified staging data.
    const String backup = path + ".bak";
    if (backup.length() == path.length() + 4 && store.exists(backup) && !store.rename(backup, path))
        return backup;
    return path;
}

bool removeJson(fs::FS &store, const String &path) {
    std::lock_guard<std::mutex> lock(jsonMutex());
    const String backup = path + ".bak";
    if (backup.length() != path.length() + 4)
        return false;
    const bool exists = store.exists(path);
    if (store.exists(backup)) {
        if (!store.remove(backup))
            return false;
        if (!exists)
            return true;
    }
    return store.remove(path);
}

bool saveJson(fs::FS &store, const String &path, const JsonDocument &doc) {
    // Writers share a deterministic staging path per destination.
    std::lock_guard<std::mutex> lock(jsonMutex());
    String text;
    const size_t expected = measureJson(doc);
    if (path.isEmpty() || doc.overflowed() || serializeJson(doc, text) != expected || text.length() != expected)
        return false;
    const String temp = path + ".tmp";
    if (temp.length() != path.length() + 4)
        return false;
    File file = store.open(temp, FILE_WRITE);
    if (!file)
        return false;
    const size_t written = file.print(text);
    file.close();
    // close() cannot report deferred write errors. Check the persisted bytes before replacing the original.
    if (written != expected || !verifyFile(store, temp, text) || !replaceFile(store, temp, path)) {
        store.remove(temp);
        return false;
    }
    return true;
}

bool isHiddenPath(const String &path) { return baseName(path).startsWith("."); }

bool isEmptyVolume(fs::FS &fs) {
    File root = fs.open("/");
    if (!root || !root.isDirectory()) {
        if (root)
            root.close();
        return false;
    }
    bool empty = true;
    for (String name = root.getNextFileName(); !name.isEmpty(); name = root.getNextFileName()) {
        if (!isHiddenPath(name) && baseName(name) != "System Volume Information") {
            empty = false;
            break;
        }
    }
    root.close();
    return empty;
}

bool copyTree(fs::FS &src, fs::FS &dst, const String &dir) {
    auto *buf = static_cast<uint8_t *>(ps_malloc(COPY_CHUNK));
    if (buf == nullptr)
        return false;
    const bool ok = copyDir(src, dst, dir, buf);
    free(buf);
    return ok;
}

} // namespace fs_util
