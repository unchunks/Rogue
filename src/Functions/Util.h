#pragma once
#include <stdio.h>
#include <stdlib.h>
#include <string>

inline std::string resource_path(const char* filename) {
    const char* appdir = getenv("APPDIR");
    std::string path;

    if (appdir) {
        // AppImage内で実行されている場合
        path = std::string(appdir) + "/usr/share/rogue/assets/";
    } else {
        // 通常の実行の場合
        path = "assets/";
    }
<<<<<<< HEAD

    return path + filename;
=======
    // NOTE: 以前はここで return しておらず、戻り値が未定義だった（重大バグ）。
    return path + relative_path;
>>>>>>> unchunks/Rogueをポケダンに
}

inline std::string output_path(const std::string& filename) {
    const char* tmpdir = getenv("TMPDIR");
    if (!tmpdir || std::string(tmpdir).find("..") != std::string::npos || std::string(tmpdir).find("/") != 0) {
        tmpdir = "/tmp";
    }
    std::string path = tmpdir;
    if (!path.empty() && path.back() != '/') {
        path += "/";
    }
    return path + filename;
}
