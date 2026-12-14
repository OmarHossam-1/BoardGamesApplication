#pragma once

#include "Components/D2DHelpers.h"
#include "Components/Dialogs.h"
#include "Components/Sidebar.h"
#include "Core/AssetManager.h"
#include "Core/AudioManager.h"
#include "Core/GameController.h"
#include "Core/GameMetadata.h"
#include "Core/UserProfileStore.h"
#include "Screens/GameplayScreen.h"
#include "Screens/HomeScreen.h"
#include "Screens/PlayerSetupScreen.h"
#include "Screens/ResultScreen.h"
#include "Screens/SettingsScreen.h"
#include "Screens/SplashScreen.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

namespace bv {

    enum class AppRoute {
        Splash,
        Dashboard,
        PlayerSetup,
        Gameplay,
        Settings
    };

    class App {
    public:
        App();
        ~App();

        bool create(HINSTANCE hInst, int nCmdShow);
        int run_message_loop();

    private:
        static LRESULT CALLBACK wnd_proc_thunk(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);
        LRESULT handle_message(UINT msg, WPARAM wParam, LPARAM lParam);

        void update(double dt);
        void render();
        void draw_title_bar(float width);

        void on_mouse_move(float mx, float my, bool leftDown);
        void on_mouse_down(float mx, float my);
        void on_mouse_up();
        void on_mouse_wheel(short delta);
        void on_char(wchar_t ch);
        void on_key_down(WPARAM vk);

        void navigate_to_setup(const GameInfo* game);
        void start_configured_match(const GameSetupConfig& cfg);

        static constexpr UINT WM_BV_AI_COMPLETE = WM_APP + 101;
        static constexpr UINT_PTR TIMER_FRAME = 1;

        HWND hwnd_ = nullptr;
        UINT clientW_ = 1360;
        UINT clientH_ = 820;
        float mouseX_ = -1.0f;
        float mouseY_ = -1.0f;
        bool leftMouseDown_ = false;
        bool inRender_ = false;
        double totalTime_ = 0.0;
        LARGE_INTEGER qpcFreq_{};
        LARGE_INTEGER lastQpc_{};

        ui::D2DContext d2d_;
        AssetManager assets_;
        AudioManager audio_;
        UserProfileStore profile_;
        GameController controller_;

        AppRoute route_ = AppRoute::Splash;
        const GameInfo* activeGame_ = nullptr;

        ui::Sidebar sidebar_;
        ui::InstructionsModal instructionsModal_;
        ui::SplashScreen splashScreen_;
        ui::HomeScreen homeScreen_;
        ui::PlayerSetupScreen setupScreen_;
        ui::GameplayScreen gameplayScreen_;
        ui::ResultScreen resultScreen_;
        ui::SettingsScreen settingsScreen_;

        // Title bar button rects
        ui::RectF minBtnRect_{};
        ui::RectF maxBtnRect_{};
        ui::RectF closeBtnRect_{};
    };

} // namespace bv
