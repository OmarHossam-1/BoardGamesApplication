#pragma once

#include <string>
#include <vector>

namespace bv {

    enum class GameId {
        SUS = 0,
        FourInARow,
        FiveByFiveXO,
        WordXO,
        MisereXO,
        DiamondXO,
        FourByFourXO,
        PyramidXO,
        NumericalXO,
        InfinityXO,
        MemoryXO,
        ClassicXO
    };

    enum class GameCategory {
        Individual,
        Group,
        Classic
    };

    enum class BoardLayoutKind {
        Grid3x3,
        Grid6x7,
        Grid5x5,
        Diamond5x5,
        Grid4x4Slide,
        Pyramid3x5
    };

    struct GameInstructions {
        std::wstring objective;
        std::wstring dimensions;
        std::vector<std::wstring> rules;
        std::wstring winCondition;
    };

    struct GameInfo {
        GameId id;
        std::string key;
        std::wstring title;
        std::wstring categoryLabel;
        GameCategory category;
        BoardLayoutKind layout;
        std::wstring shortDescription;
        std::wstring playerCountLabel;
        std::wstring imageAssetRelPath;

        bool supportsRandom = true;
        bool supportsSmartAI = false;
        bool supportsDifficultyDepth = false;
        int defaultDepth = 4;
        bool supportsSymbolChoice = false; // SUS allows P1 to pick S or U
        bool usesLetterInput = false;      // WordXO requires A-Z letter
        bool usesNumberInput = false;      // NumericalXO requires odd/even 1-9
        bool isPieceSliding = false;       // 4x4 Tic-Tac-Toe
        bool isHiddenBoard = false;        // MemoryXO
        bool isFeatured = false;

        GameInstructions instructions;
    };

} // namespace bv
