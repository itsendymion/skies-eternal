/*
 * skies_script_list_files (scripting.h): the scripts under a folder, in sorted order, so
 * every machine loads them in the same order.
 */

#include "scripting.h"

#include <algorithm>
#include <filesystem>
#include <string>
#include <system_error>
#include <vector>

#ifdef __vita__
#include <psp2/io/dirent.h>
#include <psp2/io/stat.h>
/* std::filesystem asks the card about each file by its path, 9 ms each on the Vita: 40 s of a start with the disc's
 * 1,500 scripts. The folder's own entries say what they are. */
static void list_files(const std::string &root, const std::string &under, const std::string &ending,
                       std::vector<std::pair<std::string, std::string>> &files) {
    const SceUID folder = sceIoDopen((root + "/" + under).c_str());
    if (folder < 0) {
        return;
    }
    std::vector<std::string> folders;
    for (SceIoDirent entry = {}; sceIoDread(folder, &entry) > 0; entry = {}) {
        const std::string name = entry.d_name;
        if (SCE_S_ISDIR(entry.d_stat.st_mode)) {
            if (name != "." && name != "..") {
                folders.push_back(under + name + "/");
            }
        } else if (name.size() >= ending.size() && name.compare(name.size() - ending.size(), ending.size(), ending) == 0) {
            files.emplace_back(root + "/" + under + name, under + name);
        }
    }
    sceIoDclose(folder);
    for (const auto &one : folders) {
        list_files(root, one, ending, files);
    }
}
#endif

extern "C" int skies_script_list_files(const char *folder, const char *suffix,
                                       void (*visit)(void *context, const char *path, const char *relative),
                                       void *context) {
    namespace fs = std::filesystem;
    std::error_code error;
    const fs::path root = fs::path(folder);
    if (!fs::is_directory(root, error)) {
        return 0;
    }
    std::vector<std::pair<std::string, std::string>> files;
    const std::string ending = suffix;
#ifdef __vita__
    list_files(root.string(), "", ending, files);
#else
    for (fs::recursive_directory_iterator it(root, fs::directory_options::skip_permission_denied, error), end;
         !error && it != end; it.increment(error)) {
        if (!it->is_regular_file(error)) {
            continue;
        }
        std::string relative = it->path().lexically_relative(root).generic_string();
        if (relative.size() >= ending.size() &&
            relative.compare(relative.size() - ending.size(), ending.size(), ending) == 0) {
            files.emplace_back(it->path().string(), relative);
        }
    }
#endif
    std::sort(files.begin(), files.end(), [](const auto &a, const auto &b) { return a.second < b.second; });
    for (const auto &file : files) {
        visit(context, file.first.c_str(), file.second.c_str());
    }
    return 1;
}

extern "C" int skies_script_make_folders(const char *folder) {
    std::error_code error;
    std::filesystem::create_directories(std::filesystem::path(folder), error);
    return std::filesystem::is_directory(std::filesystem::path(folder), error) ? 1 : 0;
}

extern "C" int skies_script_list_folders(const char *folder, void (*visit)(void *context, const char *name),
                                         void *context) {
    namespace fs = std::filesystem;
    std::error_code error;
    const fs::path root = fs::path(folder);
    if (!fs::is_directory(root, error)) {
        return 0;
    }
    std::vector<std::string> names;
    for (fs::directory_iterator it(root, fs::directory_options::skip_permission_denied, error), end;
         !error && it != end; it.increment(error)) {
        if (it->is_directory(error)) {
            names.push_back(it->path().filename().generic_string());
        }
    }
    std::sort(names.begin(), names.end());
    for (const auto &name : names) {
        visit(context, name.c_str());
    }
    return 1;
}

extern "C" int skies_script_is_folder(const char *path) {
    std::error_code error;
    return std::filesystem::is_directory(std::filesystem::path(path), error) ? 1 : 0;
}

extern "C" int skies_script_remove_tree(const char *path) {
    std::error_code error;
    std::filesystem::remove_all(std::filesystem::path(path), error);
    return error ? 0 : 1;
}

extern "C" int skies_script_rename(const char *from, const char *to) {
    std::error_code error;
    std::filesystem::rename(std::filesystem::path(from), std::filesystem::path(to), error);
    return error ? 0 : 1;
}
