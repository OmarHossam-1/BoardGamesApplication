#include "GameController.h"
#include "AudioManager.h"
#include "GameFactory.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <chrono>

namespace bv {

    GameController::GameController(AudioManager* audio)
        : audio_(audio) {
    }

    GameController::~GameController() {
        end_match();
    }

    void GameController::set_notification_target(void* hwnd, unsigned int msgId) {
        notifyHwnd_ = hwnd;
        notifyMsg_ = msgId;
    }

    void GameController::join_ai_thread() {
        cancelRequested_.store(true);
        if (aiThread_.joinable()) {
            aiThread_.join();
        }
        aiThinking_.store(false);
        cancelRequested_.store(false);
    }

    bool GameController::start_match(const GameSetupConfig& config, std::string& outError) {
        join_ai_thread();
        ++matchGeneration_;
        session_.reset();
        feedbackBanner_.clear();
        feedbackIsError_ = false;

        auto created = GameFactory::create_session(config, outError);
        if (!created) return false;

        config_ = config;
        session_ = std::move(created);
        if (audio_) audio_->play_sfx(SfxId::StartMatch);

        trigger_ai_if_needed();
        return true;
    }

    bool GameController::restart_match(std::string& outError) {
        bool ok = start_match(config_, outError);
        if (ok && audio_) audio_->play_sfx(SfxId::Restart);
        return ok;
    }

    void GameController::end_match() {
        join_ai_thread();
        ++matchGeneration_;
        session_.reset();
        feedbackBanner_.clear();
    }

    void GameController::handle_post_move_audio() {
        if (!session_ || !audio_) return;
        auto st = session_->status();
        if (st == bgf::GameStatus::WIN || st == bgf::GameStatus::LOSE) {
            audio_->play_sfx(SfxId::Victory);
        }
        else if (st == bgf::GameStatus::DRAW) {
            audio_->play_sfx(SfxId::Draw);
        }
        else {
            audio_->play_sfx(SfxId::ValidMove);
        }
    }

    bool GameController::submit_human_move(int r, int c, char extraChar, int extraInt, int fromR, int fromC) {
        if (!session_ || aiThinking_.load()) return false;
        if (session_->status() != bgf::GameStatus::IN_PROGRESS) return false;

        int turn = session_->current_turn();
        if (session_->player_type(turn) != bgf::PlayerType::HUMAN) return false;

        if (!session_->submit_human_move(r, c, extraChar, extraInt, fromR, fromC)) {
            feedbackBanner_ = L"Invalid move - please choose a valid cell.";
            feedbackIsError_ = true;
            if (audio_) audio_->play_sfx(SfxId::InvalidMove);
            return false;
        }

        if (session_->was_last_move_wasted()) {
            feedbackBanner_ = L"Cell already occupied - turn wasted!";
            feedbackIsError_ = true;
            if (audio_) audio_->play_sfx(SfxId::InvalidMove);
        }
        else {
            feedbackBanner_.clear();
            feedbackIsError_ = false;
            handle_post_move_audio();
        }

        trigger_ai_if_needed();
        return true;
    }

    void GameController::trigger_ai_if_needed() {
        if (!session_ || aiThinking_.load()) return;
        if (session_->status() != bgf::GameStatus::IN_PROGRESS) return;

        int turn = session_->current_turn();
        if (session_->player_type(turn) == bgf::PlayerType::HUMAN) return;

        if (aiThread_.joinable()) {
            aiThread_.join();
        }

        aiThinking_.store(true);
        cancelRequested_.store(false);
        uint64_t gen = matchGeneration_;

        IGameSession* sessPtr = session_.get();
        void* hwndRaw = notifyHwnd_;
        unsigned int msgId = notifyMsg_;

        aiThread_ = std::thread([this, sessPtr, gen, hwndRaw, msgId]() {
            // Brief natural pacing pause so AI moves remain visually readable
            for (int i = 0; i < 6; ++i) {
                if (cancelRequested_.load()) return;
                std::this_thread::sleep_for(std::chrono::milliseconds(45));
            }
            if (cancelRequested_.load()) return;

            bool ok = sessPtr->step_ai();
            lastAiOk_ = ok;

            if (!cancelRequested_.load() && hwndRaw && msgId != 0) {
                PostMessageW(static_cast<HWND>(hwndRaw), msgId, static_cast<WPARAM>(gen), 0);
            }
        });
    }

    void GameController::on_ai_worker_complete() {
        if (aiThread_.joinable()) {
            aiThread_.join();
        }
        aiThinking_.store(false);

        if (!session_) return;

        if (!lastAiOk_) {
            feedbackBanner_ = L"Computer could not find a valid move.";
            feedbackIsError_ = true;
            return;
        }

        if (session_->was_last_move_wasted()) {
            feedbackBanner_ = L"Computer selected an occupied cell - turn wasted!";
            feedbackIsError_ = true;
        }
        else {
            feedbackBanner_.clear();
            feedbackIsError_ = false;
        }

        handle_post_move_audio();

        // Support Computer vs Computer matches cleanly
        if (session_->status() == bgf::GameStatus::IN_PROGRESS) {
            trigger_ai_if_needed();
        }
    }

} // namespace bv
