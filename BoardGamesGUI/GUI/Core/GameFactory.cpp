#include "GameFactory.h"
#include "GameRegistry.h"
#include "DiamondBoard.h"
#include "FiveByFiveXO.h"
#include "FourByFour_Game.h"
#include "FourInARow.h"
#include "InfinityTicTacToe.h"
#include "MemoryXO.h"
#include "MisereBoard.h"
#include "NumericalXO.h"
#include "Pyramid_Game.h"
#include "SUS_Game.h"
#include "WordXO.h"
#include "XO_Game.h"

#include <array>
#include <filesystem>
#include <fstream>

namespace bv {

    // Defined in GameSession.cpp
    std::unique_ptr<IGameSession> make_char_session(
        GameId id,
        std::shared_ptr<bgf::Board<char>> board,
        std::array<std::shared_ptr<bgf::Player<char>>, 2> players);

    std::unique_ptr<IGameSession> make_numerical_session(
        std::shared_ptr<bgf::Board<int>> board,
        std::array<std::shared_ptr<bgf::Player<int>>, 2> players);

    std::shared_ptr<bgf::Board<char>> make_misere_board_adapter();

    std::string GameFactory::resolve_dictionary_path() {
        namespace fs = std::filesystem;
        std::vector<fs::path> candidates = {
            fs::current_path() / "dic.txt",
            fs::current_path() / "Board-Games-Application" / "dic.txt",
            fs::current_path().parent_path() / "Board-Games-Application" / "dic.txt",
            fs::current_path().parent_path().parent_path() / "Board-Games-Application" / "dic.txt"
        };
        for (const auto& p : candidates) {
            std::error_code ec;
            if (fs::exists(p, ec) && fs::is_regular_file(p, ec)) {
                return p.string();
            }
        }
        return "dic.txt";
    }

    namespace {
        std::string safe_name(const std::string& raw, const std::string& fallback) {
            for (char ch : raw) {
                if (!std::isspace(static_cast<unsigned char>(ch))) return raw;
            }
            return fallback;
        }
    }

    std::unique_ptr<IGameSession> GameFactory::create_session(
        const GameSetupConfig& config,
        std::string& outError) {

        const GameInfo* info = GameRegistry::instance().find_by_id(config.gameId);
        if (!info) {
            outError = "Unknown game selected.";
            return nullptr;
        }

        if (!info->supportsSmartAI &&
            (config.player1Type == bgf::PlayerType::AI || config.player2Type == bgf::PlayerType::AI)) {
            outError = "Smart AI is not supported for this game.";
            return nullptr;
        }

        std::string p1Name = safe_name(config.player1Name, "Player 1");
        std::string p2Name = safe_name(config.player2Name, "Player 2");

        switch (config.gameId) {
        case GameId::SUS: {
            auto board = std::make_shared<SUS_Board>();
            char s1 = (config.susPlayer1Symbol == 'U') ? 'U' : 'S';
            char s2 = (s1 == 'S') ? 'U' : 'S';
            auto makeP = [&](const std::string& name, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                if (t == bgf::PlayerType::AI)     return std::make_shared<SUS_SmartAI>(name, sym, board);
                return std::make_shared<SUS_Player>(name, sym, bgf::PlayerType::HUMAN);
            };
            return make_char_session(config.gameId, board, { makeP(p1Name, s1, config.player1Type), makeP(p2Name, s2, config.player2Type) });
        }

        case GameId::FourInARow: {
            auto board = std::make_shared<FourInARowBoard>();
            auto makeP = [&](const std::string& name, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                if (t == bgf::PlayerType::AI)     return std::make_shared<FourInARowSmartAI>(name, sym, board);
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            };
            return make_char_session(config.gameId, board, { makeP(p1Name, 'X', config.player1Type), makeP(p2Name, 'O', config.player2Type) });
        }

        case GameId::FiveByFiveXO: {
            auto board = std::make_shared<FiveByFiveBoard>();
            auto makeP = [&](const std::string& name, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                if (t == bgf::PlayerType::AI)     return std::make_shared<FiveByFiveSmartAI>(name, sym, board);
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            };
            return make_char_session(config.gameId, board, { makeP(p1Name, 'X', config.player1Type), makeP(p2Name, 'O', config.player2Type) });
        }

        case GameId::WordXO: {
            std::string dictPath = resolve_dictionary_path();
            {
                std::ifstream test(dictPath);
                if (!test.is_open()) {
                    outError = "Could not locate dic.txt dictionary file for Word Tic-Tac-Toe.";
                    return nullptr;
                }
            }
            auto board = std::make_shared<WordBoard>(dictPath);
            auto makeP = [&](const std::string& name, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, 'A');
                if (t == bgf::PlayerType::AI)     return std::make_shared<WordSmartAI>(name, 'A', board);
                return std::make_shared<bgf::Player<char>>(name, 'A', bgf::PlayerType::HUMAN);
            };
            return make_char_session(config.gameId, board, { makeP(p1Name, config.player1Type), makeP(p2Name, config.player2Type) });
        }

        case GameId::MisereXO: {
            auto board = make_misere_board_adapter();
            auto makeP = [&](const std::string& name, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                if (t == bgf::PlayerType::AI)     return std::make_shared<MisereMinimaxPlayer>(name, sym);
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            };
            return make_char_session(config.gameId, board, { makeP(p1Name, 'X', config.player1Type), makeP(p2Name, 'O', config.player2Type) });
        }

        case GameId::DiamondXO: {
            auto board = std::make_shared<DiamondBoard>();
            auto makeP = [&](const std::string& name, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                if (t == bgf::PlayerType::AI)     return std::make_shared<DiamondMinimaxPlayer>(name, sym);
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            };
            return make_char_session(config.gameId, board, { makeP(p1Name, 'X', config.player1Type), makeP(p2Name, 'O', config.player2Type) });
        }

        case GameId::FourByFourXO: {
            auto board = std::make_shared<FourByFourBoard>();
            int depth = std::clamp(config.aiDepth, 2, 6);
            auto makeP = [&](const std::string& name, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                if (t == bgf::PlayerType::AI)     return std::make_shared<FourByFourAIPlayer>(name, sym, depth);
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            };
            return make_char_session(config.gameId, board, { makeP(p1Name, 'X', config.player1Type), makeP(p2Name, 'O', config.player2Type) });
        }

        case GameId::PyramidXO: {
            auto board = std::make_shared<PyramidBoard>();
            auto makeP = [&](const std::string& name, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                if (t == bgf::PlayerType::AI)     return std::make_shared<PyramidAIPlayer>(name, sym);
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            };
            return make_char_session(config.gameId, board, { makeP(p1Name, 'X', config.player1Type), makeP(p2Name, 'O', config.player2Type) });
        }

        case GameId::NumericalXO: {
            auto board = std::make_shared<NumericalBoard>();
            auto makeP = [&](const std::string& name, int sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<int>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<int>>(name, sym);
                return std::make_shared<bgf::Player<int>>(name, sym, bgf::PlayerType::HUMAN);
            };
            return make_numerical_session(board, { makeP(p1Name, 1, config.player1Type), makeP(p2Name, 2, config.player2Type) });
        }

        case GameId::InfinityXO: {
            auto board = std::make_shared<InfinityBoard>();
            auto makeP = [&](const std::string& name, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            };
            return make_char_session(config.gameId, board, { makeP(p1Name, 'X', config.player1Type), makeP(p2Name, 'O', config.player2Type) });
        }

        case GameId::MemoryXO: {
            auto board = std::make_shared<MemoryXOBoard>();
            auto makeP = [&](const std::string& name, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            };
            return make_char_session(config.gameId, board, { makeP(p1Name, 'X', config.player1Type), makeP(p2Name, 'O', config.player2Type) });
        }

        case GameId::ClassicXO: {
            auto board = std::make_shared<XOBoard>();
            auto makeP = [&](const std::string& name, char sym, bgf::PlayerType t) -> std::shared_ptr<bgf::Player<char>> {
                if (t == bgf::PlayerType::RANDOM) return std::make_shared<bgf::RandomPlayer<char>>(name, sym);
                if (t == bgf::PlayerType::AI)     return std::make_shared<XOMinimaxPlayer>(name, sym);
                return std::make_shared<bgf::Player<char>>(name, sym, bgf::PlayerType::HUMAN);
            };
            return make_char_session(config.gameId, board, { makeP(p1Name, 'X', config.player1Type), makeP(p2Name, 'O', config.player2Type) });
        }
        }

        outError = "Unsupported game.";
        return nullptr;
    }

} // namespace bv
