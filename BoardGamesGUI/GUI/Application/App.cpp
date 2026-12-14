#include "App.h"
#include "Core/GameRegistry.h"

#include <dwmapi.h>
#include <windowsx.h>
#include <algorithm>

namespace bv {

    App::App() : controller_(&audio_) {}

    App::~App() {
        controller_.end_match();
        audio_.shutdown();
        assets_.release_device_resources();
        d2d_.discard_device_resources();
    }

    bool App::create(HINSTANCE hInst, int nCmdShow) {
        profile_.load();
        audio_.set_music_enabled(profile_.settings().musicEnabled);
        audio_.set_music_volume(profile_.settings().musicVolume);
        audio_.set_sfx_enabled(profile_.settings().sfxEnabled);
        audio_.set_sfx_volume(profile_.settings().sfxVolume);

        if (!d2d_.init_factories()) return false;
        if (!assets_.initialize_wic()) return false;
        assets_.prepare_load_queue();

        settingsScreen_.sync_from_store(profile_);
        splashScreen_.reset();

        WNDCLASSEXW wc{};
        wc.cbSize = sizeof(WNDCLASSEXW);
        wc.style = CS_HREDRAW | CS_VREDRAW;
        wc.lpfnWndProc = wnd_proc_thunk;
        wc.hInstance = hInst;
        wc.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
        wc.hbrBackground = nullptr;
        wc.lpszClassName = L"BoardVerseMainWindow";
        if (!RegisterClassExW(&wc)) return false;

        int screenW = GetSystemMetrics(SM_CXSCREEN);
        int screenH = GetSystemMetrics(SM_CYSCREEN);
        int winW = std::min(1440, screenW - 60);
        int winH = std::min(880, screenH - 70);
        winW = std::max(winW, 1080);
        winH = std::max(winH, 700);
        int posX = std::max(0, (screenW - winW) / 2);
        int posY = std::max(0, (screenH - winH) / 2);

        hwnd_ = CreateWindowExW(
            WS_EX_APPWINDOW,
            wc.lpszClassName,
            L"BoardVerse — 12 Games. One Universe.",
            WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN,
            posX, posY, winW, winH,
            nullptr, nullptr, hInst, this);

        if (!hwnd_) return false;

        BOOL dark = TRUE;
        DwmSetWindowAttribute(hwnd_, 20 /*DWMWA_USE_IMMERSIVE_DARK_MODE*/, &dark, sizeof(dark));
        MARGINS margins{ 0, 0, 0, 1 };
        DwmExtendFrameIntoClientArea(hwnd_, &margins);

        controller_.set_notification_target(hwnd_, WM_BV_AI_COMPLETE);

        RECT rc{};
        GetClientRect(hwnd_, &rc);
        clientW_ = static_cast<UINT>(std::max<LONG>(1, rc.right - rc.left));
        clientH_ = static_cast<UINT>(std::max<LONG>(1, rc.bottom - rc.top));

        SetWindowPos(hwnd_, nullptr, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER);
        ShowWindow(hwnd_, profile_.settings().startMaximized ? SW_MAXIMIZE : nCmdShow);
        UpdateWindow(hwnd_);

        QueryPerformanceFrequency(&qpcFreq_);
        QueryPerformanceCounter(&lastQpc_);
        SetTimer(hwnd_, TIMER_FRAME, 16, nullptr);
        return true;
    }

    int App::run_message_loop() {
        MSG msg{};
        while (GetMessageW(&msg, nullptr, 0, 0)) {
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
        return static_cast<int>(msg.wParam);
    }

    LRESULT CALLBACK App::wnd_proc_thunk(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
        App* app = nullptr;
        if (msg == WM_NCCREATE) {
            auto* cs = reinterpret_cast<CREATESTRUCTW*>(lParam);
            app = static_cast<App*>(cs->lpCreateParams);
            SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
            app->hwnd_ = hwnd;
        }
        else {
            app = reinterpret_cast<App*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
        }

        if (app) {
            return app->handle_message(msg, wParam, lParam);
        }
        return DefWindowProcW(hwnd, msg, wParam, lParam);
    }

    LRESULT App::handle_message(UINT msg, WPARAM wParam, LPARAM lParam) {
        switch (msg) {
        case WM_NCCALCSIZE: {
            if (wParam == TRUE) {
                auto* params = reinterpret_cast<NCCALCSIZE_PARAMS*>(lParam);
                if (IsZoomed(hwnd_)) {
                    HMONITOR mon = MonitorFromWindow(hwnd_, MONITOR_DEFAULTTONEAREST);
                    MONITORINFO mi{ sizeof(MONITORINFO) };
                    if (GetMonitorInfoW(mon, &mi)) {
                        params->rgrc[0] = mi.rcWork;
                    }
                }
                return 0;
            }
            break;
        }

        case WM_GETMINMAXINFO: {
            auto* mmi = reinterpret_cast<MINMAXINFO*>(lParam);
            mmi->ptMinTrackSize.x = 1040;
            mmi->ptMinTrackSize.y = 660;
            return 0;
        }

        case WM_NCHITTEST: {
            POINT pt{ GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ScreenToClient(hwnd_, &pt);
            RECT rc{};
            GetClientRect(hwnd_, &rc);

            const int border = 6;
            bool left = pt.x < border;
            bool right = pt.x >= rc.right - border;
            bool top = pt.y < border;
            bool bottom = pt.y >= rc.bottom - border;

            if (!IsZoomed(hwnd_)) {
                if (top && left) return HTTOPLEFT;
                if (top && right) return HTTOPRIGHT;
                if (bottom && left) return HTBOTTOMLEFT;
                if (bottom && right) return HTBOTTOMRIGHT;
                if (left) return HTLEFT;
                if (right) return HTRIGHT;
                if (top) return HTTOP;
                if (bottom) return HTBOTTOM;
            }

            float fx = static_cast<float>(pt.x);
            float fy = static_cast<float>(pt.y);
            if (fy < theme::TitleBarHeight) {
                if (minBtnRect_.contains(fx, fy) || maxBtnRect_.contains(fx, fy) || closeBtnRect_.contains(fx, fy)) {
                    return HTCLIENT;
                }
                return HTCAPTION;
            }
            return HTCLIENT;
        }

        case WM_SIZE: {
            clientW_ = LOWORD(lParam);
            clientH_ = HIWORD(lParam);
            d2d_.resize(clientW_, clientH_);
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }

        case WM_TIMER: {
            if (wParam == TIMER_FRAME) {
                LARGE_INTEGER now{};
                QueryPerformanceCounter(&now);
                double dt = static_cast<double>(now.QuadPart - lastQpc_.QuadPart) / static_cast<double>(qpcFreq_.QuadPart);
                lastQpc_ = now;
                dt = std::clamp(dt, 0.001, 0.05);
                totalTime_ += dt;
                update(dt);
                InvalidateRect(hwnd_, nullptr, FALSE);
                return 0;
            }
            break;
        }

        case WM_PAINT: {
            PAINTSTRUCT ps{};
            BeginPaint(hwnd_, &ps);
            render();
            EndPaint(hwnd_, &ps);
            return 0;
        }

        case WM_ERASEBKGND:
            return 1;

        case WM_MOUSEMOVE: {
            float mx = static_cast<float>(GET_X_LPARAM(lParam));
            float my = static_cast<float>(GET_Y_LPARAM(lParam));
            on_mouse_move(mx, my, (wParam & MK_LBUTTON) != 0);
            return 0;
        }

        case WM_LBUTTONDOWN: {
            SetCapture(hwnd_);
            leftMouseDown_ = true;
            float mx = static_cast<float>(GET_X_LPARAM(lParam));
            float my = static_cast<float>(GET_Y_LPARAM(lParam));
            on_mouse_down(mx, my);
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }

        case WM_LBUTTONUP: {
            ReleaseCapture();
            leftMouseDown_ = false;
            on_mouse_up();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }

        case WM_MOUSEWHEEL: {
            short delta = GET_WHEEL_DELTA_WPARAM(wParam);
            on_mouse_wheel(delta);
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }

        case WM_CHAR: {
            on_char(static_cast<wchar_t>(wParam));
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }

        case WM_KEYDOWN: {
            on_key_down(wParam);
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }

        case WM_BV_AI_COMPLETE: {
            controller_.on_ai_worker_complete();
            InvalidateRect(hwnd_, nullptr, FALSE);
            return 0;
        }

        case WM_DESTROY: {
            KillTimer(hwnd_, TIMER_FRAME);
            controller_.end_match();
            PostQuitMessage(0);
            return 0;
        }

        case WM_NCDESTROY: {
            SetWindowLongPtrW(hwnd_, GWLP_USERDATA, 0);
            hwnd_ = nullptr;
            return 0;
        }
        }
        return DefWindowProcW(hwnd_, msg, wParam, lParam);
    }

    void App::update(double dt) {
        if (route_ == AppRoute::Splash) {
            if (d2d_.ensure_render_target(hwnd_, clientW_, clientH_)) {
                assets_.bind_render_target(d2d_.rt());
                splashScreen_.update(dt, assets_, audio_);
                if (splashScreen_.is_finished()) {
                    route_ = AppRoute::Dashboard;
                }
            }
            return;
        }

        if (route_ == AppRoute::Dashboard) {
            homeScreen_.update(dt);
        }
        else if (route_ == AppRoute::Gameplay) {
            bool openRes = false;
            gameplayScreen_.update(dt, controller_, openRes);
            if (openRes) {
                resultScreen_.open();
            }
            resultScreen_.update(dt);
        }
    }

    void App::draw_title_bar(float width) {
        float h = theme::TitleBarHeight;
        d2d_.rt()->FillRectangle(D2D1::RectF(0, 0, width, h), d2d_.brush(theme::TitleBarBg));
        d2d_.rt()->DrawLine(D2D1::Point2F(0, h), D2D1::Point2F(width, h), d2d_.brush(theme::Border), 1.0f);

        if (ID2D1Bitmap* logo = assets_.get_bitmap(L"Images\\Logo\\boardverse_logo.png")) {
            d2d_.rt()->DrawBitmap(logo, D2D1::RectF(14.0f, 10.0f, 38.0f, 34.0f));
        }
        d2d_.draw_text(L"BOARDVERSE", ui::RectF{ 46.0f, 0.0f, 130.0f, h },
            ui::FontStyleId::BodyBold, theme::MainText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);
        d2d_.draw_text(L"12 Games. One Universe.", ui::RectF{ 164.0f, 0.0f, 200.0f, h },
            ui::FontStyleId::Small, theme::SecondaryText, DWRITE_TEXT_ALIGNMENT_LEADING, DWRITE_PARAGRAPH_ALIGNMENT_CENTER, false);

        float bw = 46.0f;
        closeBtnRect_ = ui::RectF{ width - bw, 0.0f, bw, h };
        maxBtnRect_   = ui::RectF{ width - bw * 2.0f, 0.0f, bw, h };
        minBtnRect_   = ui::RectF{ width - bw * 3.0f, 0.0f, bw, h };

        auto draw_cap_btn = [&](const ui::RectF& r, bool isClose) {
            bool hov = r.contains(mouseX_, mouseY_);
            if (hov) {
                d2d_.rt()->FillRectangle(r.d2d(), d2d_.brush(isClose ? theme::DangerRed : theme::CardBg));
            }
        };

        draw_cap_btn(minBtnRect_, false);
        d2d_.rt()->DrawLine(
            D2D1::Point2F(minBtnRect_.x + 17.0f, h * 0.5f),
            D2D1::Point2F(minBtnRect_.x + 29.0f, h * 0.5f),
            d2d_.brush(theme::MainText), 1.4f);

        draw_cap_btn(maxBtnRect_, false);
        d2d_.rt()->DrawRectangle(
            D2D1::RectF(maxBtnRect_.x + 17.0f, h * 0.5f - 6.0f, maxBtnRect_.x + 29.0f, h * 0.5f + 6.0f),
            d2d_.brush(theme::MainText), 1.3f);

        draw_cap_btn(closeBtnRect_, true);
        float cx = closeBtnRect_.x + bw * 0.5f;
        float cy = h * 0.5f;
        d2d_.rt()->DrawLine(D2D1::Point2F(cx - 5.5f, cy - 5.5f), D2D1::Point2F(cx + 5.5f, cy + 5.5f), d2d_.brush(theme::MainText), 1.5f);
        d2d_.rt()->DrawLine(D2D1::Point2F(cx + 5.5f, cy - 5.5f), D2D1::Point2F(cx - 5.5f, cy + 5.5f), d2d_.brush(theme::MainText), 1.5f);
    }

    void App::render() {
        if (inRender_ || !hwnd_ || clientW_ == 0 || clientH_ == 0) return;
        inRender_ = true;

        if (!d2d_.ensure_render_target(hwnd_, clientW_, clientH_)) {
            inRender_ = false;
            return;
        }
        assets_.bind_render_target(d2d_.rt());

        float w = static_cast<float>(clientW_);
        float h = static_cast<float>(clientH_);

        d2d_.rt()->BeginDraw();

        if (route_ == AppRoute::Splash) {
            splashScreen_.draw(d2d_, assets_, w, h, mouseX_, mouseY_);
            draw_title_bar(w);
        }
        else {
            d2d_.rt()->Clear(theme::MainBg);

            ui::NavTab sidebarTab = homeScreen_.nav_tab();
            if (route_ == AppRoute::Settings) sidebarTab = ui::NavTab::Settings;

            sidebar_.draw(d2d_, assets_, h, sidebarTab, mouseX_, mouseY_);

            ui::RectF content{
                theme::SidebarWidth,
                theme::TitleBarHeight,
                std::max(100.0f, w - theme::SidebarWidth),
                std::max(100.0f, h - theme::TitleBarHeight)
            };

            if (route_ == AppRoute::Dashboard) {
                homeScreen_.draw(d2d_, assets_, profile_, content, mouseX_, mouseY_, totalTime_);
            }
            else if (route_ == AppRoute::PlayerSetup) {
                setupScreen_.draw(d2d_, assets_, content, mouseX_, mouseY_, totalTime_);
            }
            else if (route_ == AppRoute::Gameplay && activeGame_) {
                gameplayScreen_.draw(d2d_, *activeGame_, controller_, audio_, content, mouseX_, mouseY_, totalTime_);
                if (resultScreen_.is_open() && controller_.session()) {
                    resultScreen_.draw(d2d_, *activeGame_, *controller_.session(), w, h, mouseX_, mouseY_);
                }
            }
            else if (route_ == AppRoute::Settings) {
                settingsScreen_.draw(d2d_, profile_, audio_, content, mouseX_, mouseY_, totalTime_);
            }

            if (instructionsModal_.is_open()) {
                instructionsModal_.draw(d2d_, w, h);
            }

            draw_title_bar(w);
        }

        HRESULT hr = d2d_.rt()->EndDraw();
        if (hr == D2DERR_RECREATE_TARGET) {
            assets_.release_device_resources();
            d2d_.discard_device_resources();
        }
        inRender_ = false;
    }

    void App::on_mouse_move(float mx, float my, bool leftDown) {
        mouseX_ = mx;
        mouseY_ = my;
        if (instructionsModal_.is_open()) {
            instructionsModal_.on_mouse_move(mx, my);
            return;
        }
        if (route_ == AppRoute::Settings) {
            settingsScreen_.on_mouse_move(mx, my, leftDown, profile_, audio_);
        }
    }

    void App::on_mouse_down(float mx, float my) {
        mouseX_ = mx;
        mouseY_ = my;

        // Titlebar caption buttons
        if (minBtnRect_.contains(mx, my)) {
            ShowWindow(hwnd_, SW_MINIMIZE);
            return;
        }
        if (maxBtnRect_.contains(mx, my)) {
            ShowWindow(hwnd_, IsZoomed(hwnd_) ? SW_RESTORE : SW_MAXIMIZE);
            return;
        }
        if (closeBtnRect_.contains(mx, my)) {
            PostMessageW(hwnd_, WM_CLOSE, 0, 0);
            return;
        }

        if (route_ == AppRoute::Splash) {
            if (splashScreen_.on_mouse_down(mx, my)) {
                audio_.play_sfx(SfxId::Click);
            }
            return;
        }

        if (instructionsModal_.is_open()) {
            if (instructionsModal_.on_mouse_down(mx, my)) {
                audio_.play_sfx(SfxId::Click);
            }
            return;
        }

        // Sidebar navigation
        if (mx < theme::SidebarWidth && my >= theme::TitleBarHeight) {
            ui::NavTab chosen{};
            if (sidebar_.handle_click(mx, my, static_cast<float>(clientH_), chosen)) {
                audio_.play_sfx(SfxId::Navigate);
                if (route_ == AppRoute::Gameplay) {
                    resultScreen_.close();
                    controller_.end_match();
                }
                if (chosen == ui::NavTab::Settings) {
                    settingsScreen_.sync_from_store(profile_);
                    route_ = AppRoute::Settings;
                }
                else {
                    homeScreen_.set_nav_tab(chosen);
                    route_ = AppRoute::Dashboard;
                }
            }
            return;
        }

        if (route_ == AppRoute::Dashboard) {
            auto ev = homeScreen_.on_mouse_down(mx, my, profile_, audio_);
            if (ev.showInstructions) {
                instructionsModal_.open(ev.showInstructions);
            }
            else if (ev.launchGame) {
                navigate_to_setup(ev.launchGame);
            }
            else if (ev.openSettings) {
                settingsScreen_.sync_from_store(profile_);
                route_ = AppRoute::Settings;
            }
        }
        else if (route_ == AppRoute::PlayerSetup) {
            auto ev = setupScreen_.on_mouse_down(mx, my, audio_);
            if (ev.goBack) {
                route_ = AppRoute::Dashboard;
            }
            else if (ev.showInstructions) {
                instructionsModal_.open(setupScreen_.game());
            }
            else if (ev.startMatch) {
                start_configured_match(ev.config);
            }
        }
        else if (route_ == AppRoute::Gameplay && activeGame_) {
            if (resultScreen_.is_open()) {
                auto act = resultScreen_.on_mouse_down(mx, my, audio_);
                if (act == ui::ResultAction::PlayAgain) {
                    resultScreen_.close();
                    std::string err;
                    controller_.restart_match(err);
                    gameplayScreen_.on_match_started(activeGame_);
                }
                else if (act == ui::ResultAction::ChooseAnother) {
                    resultScreen_.close();
                    controller_.end_match();
                    homeScreen_.set_nav_tab(ui::NavTab::AllGames);
                    route_ = AppRoute::Dashboard;
                }
                else if (act == ui::ResultAction::BackHome) {
                    resultScreen_.close();
                    controller_.end_match();
                    homeScreen_.set_nav_tab(ui::NavTab::Home);
                    route_ = AppRoute::Dashboard;
                }
                return;
            }

            auto ev = gameplayScreen_.on_mouse_down(mx, my, *activeGame_, controller_, audio_);
            if (ev.backToGames) {
                resultScreen_.close();
                controller_.end_match();
                route_ = AppRoute::Dashboard;
            }
            else if (ev.showInstructions) {
                instructionsModal_.open(activeGame_);
            }
        }
        else if (route_ == AppRoute::Settings) {
            settingsScreen_.on_mouse_down(mx, my, profile_, audio_);
        }
    }

    void App::on_mouse_up() {
        if (route_ == AppRoute::Settings) {
            settingsScreen_.on_mouse_up(profile_, audio_);
        }
    }

    void App::on_mouse_wheel(short delta) {
        if (route_ == AppRoute::Dashboard && !instructionsModal_.is_open()) {
            homeScreen_.scroll_by(static_cast<float>(delta) * 0.45f);
        }
    }

    void App::on_char(wchar_t ch) {
        if (route_ == AppRoute::Dashboard) {
            homeScreen_.on_char(ch);
        }
        else if (route_ == AppRoute::PlayerSetup) {
            setupScreen_.on_char(ch);
        }
        else if (route_ == AppRoute::Gameplay && activeGame_) {
            gameplayScreen_.on_char(ch, *activeGame_, controller_);
        }
        else if (route_ == AppRoute::Settings) {
            settingsScreen_.on_char(ch, profile_);
        }
    }

    void App::on_key_down(WPARAM vk) {
        if (route_ == AppRoute::Splash) {
            splashScreen_.on_key_down(vk);
            return;
        }
        if (instructionsModal_.is_open() && vk == VK_ESCAPE) {
            instructionsModal_.close();
            return;
        }
        if (route_ == AppRoute::Dashboard) {
            homeScreen_.on_key_down(vk);
        }
        else if (route_ == AppRoute::PlayerSetup) {
            setupScreen_.on_key_down(vk);
        }
        else if (route_ == AppRoute::Settings) {
            settingsScreen_.on_key_down(vk, profile_);
        }
    }

    void App::navigate_to_setup(const GameInfo* game) {
        if (!game) return;
        activeGame_ = game;
        setupScreen_.configure_for_game(game, profile_);
        route_ = AppRoute::PlayerSetup;
    }

    void App::start_configured_match(const GameSetupConfig& cfg) {
        std::string err;
        if (!controller_.start_match(cfg, err)) {
            int wlen = MultiByteToWideChar(CP_UTF8, 0, err.c_str(), static_cast<int>(err.size()), nullptr, 0);
            std::wstring werr(wlen, L'\0');
            if (wlen > 0) {
                MultiByteToWideChar(CP_UTF8, 0, err.c_str(), static_cast<int>(err.size()), werr.data(), wlen);
            }
            MessageBoxW(hwnd_, werr.c_str(), L"BoardVerse — Match Initialization Error", MB_OK | MB_ICONERROR);
            return;
        }
        if (const GameInfo* gi = GameRegistry::instance().find_by_id(cfg.gameId)) {
            activeGame_ = gi;
            profile_.record_recent(gi->key);
        }
        resultScreen_.close();
        gameplayScreen_.on_match_started(activeGame_);
        route_ = AppRoute::Gameplay;
    }

} // namespace bv
