#pragma once

#include "GameSession.h"
#include <memory>
#include <string>

namespace bv {

    class GameFactory {
    public:
        static std::unique_ptr<IGameSession> create_session(
            const GameSetupConfig& config,
            std::string& outError);

        static std::string resolve_dictionary_path();
    };

} // namespace bv
