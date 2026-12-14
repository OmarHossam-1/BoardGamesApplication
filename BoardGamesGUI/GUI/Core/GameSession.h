#pragma once

#include "BoardGame_Framework.h"
#include "GameMetadata.h"
#include <array>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace bv {

    struct GameSetupConfig {
        GameId gameId = GameId::ClassicXO;
        std::string player1Name = "Player 1";
        bgf::PlayerType player1Type = bgf::PlayerType::HUMAN;
        std::string player2Name = "Player 2";
        bgf::PlayerType player2Type = bgf::PlayerType::AI;
        char susPlayer1Symbol = 'S';
        int aiDepth = 4;
    };

    class IGameSession {
    public:
        virtual ~IGameSession() = default;

        virtual GameId game_id() const = 0;
        virtual bgf::GameStatus status() const = 0;
        virtual std::string status_message() const = 0;
        virtual int current_turn() const = 0;
        virtual int winner_index() const = 0; // 0, 1, or -1 (draw / in-progress)

        virtual std::string player_name(int idx) const = 0;
        virtual bgf::PlayerType player_type(int idx) const = 0;
        virtual std::string player_symbol_label(int idx) const = 0;

        virtual int rows() const = 0;
        virtual int cols() const = 0;
        virtual int move_count() const = 0;

        virtual std::vector<std::vector<std::string>> display_matrix() const = 0;
        virtual bool is_cell_interactive(int r, int c) const = 0;
        virtual std::vector<std::pair<int, int>> valid_destinations(int fromR, int fromC) const = 0;
        virtual std::vector<int> available_numbers() const = 0;
        virtual std::pair<int, int> live_scores() const = 0;
        virtual bool was_last_move_wasted() const = 0;

        virtual bool submit_human_move(int r, int c, char extraChar, int extraInt, int fromR, int fromC) = 0;
        virtual bool step_ai() = 0;
    };

} // namespace bv
