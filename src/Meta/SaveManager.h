#pragma once

#include <filesystem>

#include "Meta/Profile.h"

/// @brief メタプロフィールの永続化（テキスト key=value 形式）
class SaveManager
{
public:
    /// @brief 実行ファイル横のデフォルトセーブパスを返す
    static std::filesystem::path getDefaultSavePath();

    /// @brief プロフィールをファイルに保存する
    static bool save(const Profile& _profile, const std::filesystem::path& _filePath);

    /// @brief ファイルからプロフィールを読み込む（存在しない・破損時は初期状態にして false）
    static bool load(Profile& _profile, const std::filesystem::path& _filePath);
};
