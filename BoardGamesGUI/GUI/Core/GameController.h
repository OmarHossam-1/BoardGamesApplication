#pragma once

#include "GameSession.h"
#include <atomic>
#include <memory>
#include <string>
#include <thread>

namespace bv {

    class AudioManager;

    class GameController {
    public:
        explicit GameController(AudioManager* audio = nullptr);
        ~GameController();

        void set_notification_target(void* hwnd, unsigned int msgId);

        bool start_match(const GameSetupConfig& config, std::string& outError);
        bool restart_match(std::string& outError);
        void end_match();

        bool submit_human_move(int r, int c, char extraChar = '\0', int extraInt = 0, int fromR = -1, int fromC = -1);
        void trigger_ai_if_needed();
        void on_ai_worker_complete();

        bool has_session() const { return session_ != nullptr; }
        const IGameSession* session() const { return session_.get(); }
        const GameSetupConfig& config() const { return config_; }
        bool is_ai_thinking() const { return aiThinking_.load(); }
        const std::wstring& feedback_banner() const { return feedbackBanner_; }
        bool feedback_is_error() const { return feedbackIsError_; }
        void clear_feedback() { feedbackBanner_.clear(); feedbackIsError_ = false; }

    private:
        void join_ai_thread();
        void handle_post_move_audio();

        AudioManager* audio_ = nullptr;
        void* notifyHwnd_ = nullptr;
        unsigned int notifyMsg_ = 0;

        GameSetupConfig config_{};
        std::unique_ptr<IGameSession> session_;
        std::thread aiThread_;
        std::atomic<bool> aiThinking_{ false };
        std::atomic<bool> cancelRequested_{ false };
        bool lastAiOk_ = false;
        uint64_t matchGeneration_ = 0;

        std::wstring feedbackBanner_;
        bool feedbackIsError_ = false;
    };

} // namespace bv
