#pragma once

#include "GameMetadata.h"
#include <optional>
#include <string>
#include <vector>

namespace bv {

    enum class CategoryFilter {
        All,
        Individual,
        Group,
        Classic
    };

    class GameRegistry {
    public:
        static const GameRegistry& instance();

        const std::vector<GameInfo>& all_games() const { return games_; }
        const GameInfo* find_by_id(GameId id) const;
        const GameInfo* find_by_key(const std::string& key) const;

        std::vector<const GameInfo*> filter_games(
            CategoryFilter category,
            const std::wstring& searchQuery,
            bool favoritesOnly,
            const std::vector<std::string>& favoriteKeys) const;

        std::vector<const GameInfo*> featured_games() const;

        int count_all() const { return static_cast<int>(games_.size()); }
        int count_category(GameCategory cat) const;

    private:
        GameRegistry();
        std::vector<GameInfo> games_;
    };

} // namespace bv
