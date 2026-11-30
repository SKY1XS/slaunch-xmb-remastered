// Quick Settings: hold R on HOME and a black-and-white panel slides in from the
// right. Status (clock, battery, temperature), the menu music player, music /
// sound effect / brightness sliders, Airplane mode, Wi-Fi, Bluetooth, and
// Sleep / Restart / Power off / Hekate.
#include <sl/menu/ui/Menu.hpp>
#include <sl/menu/qext/Sys.hpp>
#include <sl/menu/ui/Locale.hpp>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <algorithm>
#include <cmath>
#include <functional>
#include <cstdio>
#include <cstring>
#include <ctime>
#include "Menu_Internal.hpp"

namespace sl::menu::ui {

    namespace {
        // Focus ids, top to bottom.
        enum {
            QF_Temp = 0,                                           // status card: temperature (row 0)
            QF_Prev, QF_Play, QF_Next, QF_Repeat, QF_Shuffle,      // music controls (row 1)
            QF_MainVol, QF_MusicVol, QF_SfxVol, QF_Bright,         // sliders (rows 2-5)
            QF_Airplane, QF_Wifi, QF_Bt,                           // switches (rows 6-8)
            QF_Sleep, QF_Restart, QF_Power, QF_Hekate,             // power row (row 9)
            QF_Count
        };
        constexpr int kMusicRow = 1, kPowerRow = 9, kRows = 10;
        int RowOf(int f) {
            if (f == QF_Temp) return 0;
            if (f <= QF_Shuffle) return kMusicRow;
            if (f <= QF_Bt) return f - QF_MainVol + 2;             // 2..8
            return kPowerRow;
        }
        constexpr int kMusicDefault = 40, kSfxDefault = 60;   // a balanced mix under the main volume
        constexpr int kMainVolDefault = 8;                      // of 15: about half
        int FirstOfRow(int r) {
            if (r == 0) return QF_Temp;
            if (r == kMusicRow) return QF_Play;
            if (r == kPowerRow) return QF_Sleep;
            return QF_MainVol + (r - 2);
        }

        // Temperature sensors the status card can show, in order, and where
        // each sits in Horizon-OC's sensor list.
        constexpr int kSensors = 6;
        const char *const kSensorName[kSensors] = { "System", "CPU", "GPU", "Memory", "Board", "Battery" };
        constexpr int kHocIndex[kSensors] = { 0, 5, 6, 7, 1, 3 };
        // Warm / hot from here on, per sensor (C).
        constexpr int kWarmAt[kSensors] = { 55, 60, 60, 60, 50, 40 };
        constexpr int kHotAt[kSensors]  = { 70, 80, 80, 80, 60, 45 };

        constexpr int   kPW = 440, kPH = 688, kPY = 16;
        constexpr Uint32 kOpenMs = 300;
        const SDL_Color kWhite{ 255, 255, 255, 255 };
        const SDL_Color kGrey{ 154, 154, 154, 255 };
        const SDL_Color kDark{ 46, 46, 46, 255 };      // tracks, button faces
        const SDL_Color kDarker{ 20, 20, 20, 255 };    // cards
        const SDL_Color kPressed{ 48, 48, 48, 255 };   // a card under a finger
        const SDL_Color kKnobOff{ 138, 138, 138, 255 };
        const SDL_Color kBlack{ 0, 0, 0, 255 };

        // y of the cubic Bezier (0,0) (.25,.1) (.25,1) (1,1) at x = t.
        float EaseCurve(float t) {
            if (t <= 0) return 0;
            if (t >= 1) return 1;
            auto bx = [](float u) { return 3 * (1 - u) * (1 - u) * u * 0.25f + 3 * (1 - u) * u * u * 0.25f + u * u * u; };
            auto by = [](float u) { return 3 * (1 - u) * (1 - u) * u * 0.1f + 3 * (1 - u) * u * u * 1.0f + u * u * u; };
            float lo = 0, hi = 1, u = t;
            for (int k = 0; k < 24; k++) { u = (lo + hi) / 2; if (bx(u) < t) lo = u; else hi = u; }
            return by(u);
        }

        // The console volume for the active output: applied now, and saved
        // to system settings like the volume buttons do (so a restart keeps it).
        void SetConsoleVolume(AudioTarget tgt, int v) {
            audctlSetTargetVolume(tgt, v);
            const SetSysAudioDevice dev = tgt == AudioTarget_Headphone ? SetSysAudioDevice_Headphone
                                        : (tgt == AudioTarget_Tv ? SetSysAudioDevice_Tv : SetSysAudioDevice_Console);
            if (R_SUCCEEDED(setsysInitialize())) {
                SetSysAudioVolume cur{};
                if (R_SUCCEEDED(setsysGetAudioVolume(dev, &cur))) {
                    cur.volume = (u8)std::clamp(v, 0, 15);
                    setsysSetAudioVolume(dev, &cur);
                }
                setsysExit();
            }
        }

        SDL_Color Mix(SDL_Color a, SDL_Color b, float t) {
            t = std::clamp(t, 0.0f, 1.0f);
            auto l = [&](Uint8 x, Uint8 y) { return (Uint8)std::lround(x + (y - x) * t); };
            return SDL_Color{ l(a.r, b.r), l(a.g, b.g), l(a.b, b.b), l(a.a, b.a) };
        }
        SDL_Color A(SDL_Color c, float a) { c.a = (Uint8)(c.a * std::clamp(a, 0.0f, 1.0f)); return c; }

        std::string Clock12() {
            time_t now = time(nullptr);
            struct tm tm; localtime_r(&now, &tm);
            char b[16];
            int h = tm.tm_hour % 12; if (h == 0) h = 12;
            snprintf(b, sizeof(b), "%d:%02d %s", h, tm.tm_min, tm.tm_hour < 12 ? "AM" : "PM");
            return b;
        }
        std::string MinSec(double s) {
            if (s < 0) s = 0;
            const int t = (int)s;
            char b[16]; snprintf(b, sizeof(b), "%d:%02d", t / 60, t % 60);
            return b;
        }
    }

    bool Menu::TryOpenQuick() {
        if (m_qs_open) { QuickClose(); return true; }
        if (m_screen == Screen::Oobe || m_screen == Screen::Keyboard || m_dialog != Dialog::None) return false;
        m_qs_open = true;
        m_qs_closing = false;
        if (FILE *f = fopen("sdmc:/slaunch/cache/qs_open", "w")) fclose(f);   // tells the in-game trigger to stand down
        m_qs_focus = QF_Play;
        m_qs_press = m_qs_drag = -1;
        m_qs_touchmode = false;
        // Everything slow happens before the clock starts, so the slide's
        // first frames are not lost to it.
        QuickBoost(true);
        QuickPoll(true);
        QuickPollVolume(true);
        m_qs_knob[0] = m_qs_airplane ? 1.0f : 0.0f;
        m_qs_knob[1] = m_qs_wifi ? 1.0f : 0.0f;
        m_qs_knob[2] = m_qs_bt ? 1.0f : 0.0f;
        m_qs_last_draw = 0;
        m_qs_tex_ok = false;
        m_qs_ring_set = false;
        m_qs_ring[2] = 0;
        m_qs_tick = SDL_GetTicks();
        m_sfx.Play(audio::Sfx::Click);
        return true;
    }

    void Menu::QuickClose() {
        if (!m_qs_open) return;
        m_qs_open = false;
        m_qs_press = m_qs_drag = -1;
        m_qs_closing = true;
        remove("sdmc:/slaunch/cache/qs_open");
        QuickBoost(true);   // for the slide out
        m_qs_tex_ok = false;
        m_qs_tick = SDL_GetTicks();
        m_qs_write_durations = true;   // after the slide-out, not during it
    }


    // Atmosphere's sm defers (blocks) a GetService for a service that is not
    // registered, so ask first whether Horizon-OC is running at all: if it
    // ever fails to start, the menu must not hang waiting for it.
    static bool HocRunning() {
        static bool ok = false;
        if (ok) return true;
        SmServiceName name = smEncodeName("hoc:clk");
        u8 has = 0;
        const Result rc = hosversionAtLeast(12, 0, 0)
            ? tipcDispatchInOut(smGetServiceSessionTipc(), 65100, name, has)
            : serviceDispatchInOut(smGetServiceSession(), 65100, name, has);
        ok = R_SUCCEEDED(rc) && has != 0;
        return ok;
    }

    void Menu::QuickPoll(bool force) {
        const u64 now = armGetSystemTick();
        if (!force && m_qs_poll && now - m_qs_poll < armGetSystemTickFreq()) return;
        m_qs_poll = now;

        // Temperatures: Horizon-OC reports every sensor; without it, the
        // console's own ts service still gives SoC and board.
        {
            bool hoc = false;
            Service srv;
            if (HocRunning() && R_SUCCEEDED(smGetService(&srv, "hoc:clk"))) {
                // HocClkContext starts with a layout that never changes:
                // freqs[5], realFreqs[5], overrideFreqs[5], temps[11] (milli-C), ...
                static u8 ctx[0x500];
                if (R_SUCCEEDED(serviceDispatch(&srv, 2,
                        .buffer_attrs = { SfBufferAttr_HipcAutoSelect | SfBufferAttr_Out },
                        .buffers = { { ctx, sizeof(ctx) } }))) {
                    const s32 *temps = reinterpret_cast<const s32 *>(ctx + 15 * 4);
                    for (int i = 0; i < kSensors; i++) {
                        const s32 mc = temps[kHocIndex[i]];
                        m_qs_temps[i] = (mc > 0 && mc < 150000) ? (int)std::lround(mc / 1000.0) : -1;
                    }
                    hoc = true;
                }
                serviceClose(&srv);
            }
            if (!hoc && R_SUCCEEDED(tsInitialize())) {
                TsSession s;
                float t = 0;
                if (R_SUCCEEDED(tsOpenSession(&s, TsDeviceCode_LocationExternal))) {   // the main chip
                    if (R_SUCCEEDED(tsSessionGetTemperature(&s, &t))) m_qs_temps[0] = (int)std::lround(t);
                    tsSessionClose(&s);
                }
                if (R_SUCCEEDED(tsOpenSession(&s, TsDeviceCode_LocationInternal))) {   // the board
                    if (R_SUCCEEDED(tsSessionGetTemperature(&s, &t))) m_qs_temps[4] = (int)std::lround(t);
                    tsSessionClose(&s);
                }
                tsExit();
            }
            m_qs_soc = m_qs_temps[0];
        }
        // Brightness.
        if (!m_qs_lbl) m_qs_lbl = R_SUCCEEDED(lblInitialize());
        if (m_qs_lbl) {
            float b = 0;
            if (R_SUCCEEDED(lblGetCurrentBrightnessSetting(&b))) m_qs_bright = (int)std::lround(b * 100.0f);
        }
        // Wi-Fi and Bluetooth radios.
        bool wl = true;
        if (R_SUCCEEDED(nifmIsWirelessCommunicationEnabled(&wl))) m_qs_wifi = wl;
        if (!m_qs_btm) m_qs_btm = R_SUCCEEDED(btmsysInitialize());
        if (m_qs_btm) {
            bool on = true;
            if (R_SUCCEEDED(btmsysGetRadioOnOff(&on))) m_qs_bt = on;
        }
        m_qs_airplane = !m_qs_wifi && !m_qs_bt;
    }

    // The console volume the volume buttons change, for the active output
    // (speaker, headphones, TV...). Read often so the slider follows the buttons.
    void Menu::QuickPollVolume(bool force) {
        const u64 now = armGetSystemTick();
        if (!force && m_qs_volpoll && now - m_qs_volpoll < armGetSystemTickFreq() / 8) return;
        m_qs_volpoll = now;
        if (!m_qs_aud) {
            m_qs_aud = R_SUCCEEDED(audctlInitialize());
            if (m_qs_aud) { s32 mx = 15; if (R_SUCCEEDED(audctlGetTargetVolumeMax(&mx)) && mx > 0) m_qs_volmax = mx; }
        }
        if (!m_qs_aud) return;
        AudioTarget tgt = AudioTarget_Speaker;
        audctlGetActiveOutputTarget(&tgt);
        s32 v = 0;
        if (R_SUCCEEDED(audctlGetTargetVolume(&v, tgt))) m_qs_vol = v;
    }

    // While the panel slides, ask Horizon-OC for Nintendo's stock maximum
    // clocks (the HOME menu otherwise runs at 1020 MHz CPU / 307 MHz GPU, too
    // slow to draw the menu and the panel inside one frame), then hand the
    // clocks back to the normal profile once it has settled.
    void Menu::QuickBoost(bool on) {
        if (on == m_qs_boosted) return;
        Service srv;
        if (!HocRunning() || R_FAILED(smGetService(&srv, "hoc:clk"))) return;
        struct { u32 module, hz; } args;
        const u32 hz[3] = { 1785000000u, 614400000u, 1600000000u };   // CPU, GPU, MEM
        for (u32 m = 0; m < 3; m++) {
            args.module = m;
            args.hz = on ? hz[m] : 0;   // 0 removes the override
            serviceDispatchIn(&srv, 8, args);
        }
        serviceClose(&srv);
        m_qs_boosted = on;
    }

    void Menu::QuickCycleSensor(int d) {
        for (int k = 0; k < kSensors; k++) {
            m_qs_sensor = (m_qs_sensor + d + kSensors) % kSensors;
            if (m_qs_temps[m_qs_sensor] >= 0) return;
        }
    }

    Menu::Action Menu::OnButtonQuick(Btn b) {
        auto docked = [] { return appletGetOperationMode() == AppletOperationMode_Console; };
        const int row = RowOf(m_qs_focus);
        if (m_qs_touchmode && b != Btn::B && b != Btn::R) {   // first press after touching: just show where focus is
            m_qs_touchmode = false;
            if (b != Btn::A) return Action::None;
        }

        if (b == Btn::B || b == Btn::R) { QuickClose(); m_sfx.Play(audio::Sfx::Back); return Action::None; }
        const int focus_before = m_qs_focus;
        struct MoveSound {
            Menu *m; const int &f; int before;
            ~MoveSound() { if (f != before) m->m_sfx.Play(audio::Sfx::Move); }
        } move_sound{ this, m_qs_focus, focus_before };
        if (b == Btn::Up || b == Btn::Down) {
            int r = row + (b == Btn::Down ? 1 : -1);
            if (r < 0) r = kRows - 1;
            if (r >= kRows) r = 0;
            // keep the column between the two button rows
            if ((row == kMusicRow || row == kPowerRow) && (r == kMusicRow || r == kPowerRow)) {
                const int col = row == kMusicRow ? m_qs_focus - QF_Prev : m_qs_focus - QF_Sleep;
                m_qs_focus = r == kMusicRow ? std::min(QF_Prev + col, (int)QF_Shuffle) : std::min(QF_Sleep + col, (int)QF_Hekate);
            } else {
                m_qs_focus = FirstOfRow(r);
            }
            return Action::None;
        }

        // Left/Right: move along the button rows, adjust the sliders.
        if (b == Btn::Left || b == Btn::Right) {
            const int d = b == Btn::Right ? 1 : -1;
            if (row == 0) { QuickCycleSensor(d); m_sfx.Play(audio::Sfx::Move); }
            else if (row == kMusicRow) m_qs_focus = std::clamp(m_qs_focus + d, (int)QF_Prev, (int)QF_Shuffle);
            else if (row == kPowerRow) m_qs_focus = std::clamp(m_qs_focus + d, (int)QF_Sleep, (int)QF_Hekate);
            else if (m_qs_focus == QF_MainVol && m_qs_aud && m_qs_vol >= 0) {
                QuickPollVolume(true);
                m_qs_vol = std::clamp(m_qs_vol + d, 0, m_qs_volmax);
                AudioTarget tgt = AudioTarget_Speaker;
                audctlGetActiveOutputTarget(&tgt);
                SetConsoleVolume(tgt, m_qs_vol);
                m_sfx.Play(audio::Sfx::Move);
            }
            else if (m_qs_focus == QF_MusicVol) { m_music.SetVolume(m_music.Volume() + 10 * d); m_sfx.Play(audio::Sfx::Move); }
            else if (m_qs_focus == QF_SfxVol)   { m_sfx.SetVolume(m_sfx.Volume() + 10 * d); SaveSettings(); m_sfx.Play(audio::Sfx::Move); }
            else if (m_qs_focus == QF_Bright && m_qs_lbl) {
                m_qs_bright = std::clamp(m_qs_bright + 10 * d, 0, 100);
                lblSetCurrentBrightnessSetting(m_qs_bright / 100.0f);
                lblApplyCurrentBrightnessSettingToBacklight();
                m_sfx.Play(audio::Sfx::Move);
            }
            return Action::None;
        }

        if (b != Btn::A) return Action::None;
        if (m_qs_focus < QF_Sleep) m_sfx.Play(audio::Sfx::Click);
        switch (m_qs_focus) {
            case QF_Temp: QuickCycleSensor(1); break;
            case QF_MainVol:
                if (m_qs_aud) {
                    AudioTarget tgt = AudioTarget_Speaker;
                    audctlGetActiveOutputTarget(&tgt);
                    m_qs_vol = std::min(kMainVolDefault, m_qs_volmax);
                    SetConsoleVolume(tgt, m_qs_vol);
                }
                break;
            case QF_MusicVol: m_music.SetVolume(kMusicDefault); break;   // A: back to normal
            case QF_SfxVol:   m_sfx.SetVolume(kSfxDefault); SaveSettings(); break;
            case QF_Prev:    m_music.Prev(); break;
            case QF_Next:    m_music.Next(); break;
            case QF_Play:    m_music.SetEnabled(!m_music.Enabled()); break;
            case QF_Repeat:  m_music.CycleRepeat(); break;
            case QF_Shuffle: m_music.ToggleShuffle(); break;
            case QF_Wifi:
                if (R_SUCCEEDED(nifmSetWirelessCommunicationEnabled(!m_qs_wifi))) m_qs_wifi = !m_qs_wifi;
                m_qs_airplane = !m_qs_wifi && !m_qs_bt;
                break;
            case QF_Bt:
                if (m_qs_bt && docked()) { SetStatus(T("Bluetooth can only be turned off in handheld mode")); break; }
                if (m_qs_btm && R_SUCCEEDED(m_qs_bt ? btmsysDisableRadio() : btmsysEnableRadio())) m_qs_bt = !m_qs_bt;
                m_qs_airplane = !m_qs_wifi && !m_qs_bt;
                break;
            case QF_Airplane: {
                const bool on = !m_qs_airplane;
                if (on && docked()) { SetStatus(T("Airplane mode is handheld only")); break; }
                if (R_SUCCEEDED(nifmSetWirelessCommunicationEnabled(!on))) m_qs_wifi = !on;
                if (m_qs_btm && R_SUCCEEDED(on ? btmsysDisableRadio() : btmsysEnableRadio())) m_qs_bt = !on;
                m_qs_airplane = !m_qs_wifi && !m_qs_bt;
                break;
            }
            case QF_Sleep:
                QuickClose();
                return Action::PowerSleep;
            case QF_Restart:
                QuickClose();
                if (Locked()) return Action::PowerReboot;   // no dialog over the lock screen
                AskPower(Action::PowerReboot, "Restart the console?");
                break;
            case QF_Power:
                QuickClose();
                if (Locked()) return Action::PowerShutdown;
                AskPower(Action::PowerShutdown, "Turn the console off?");
                break;
            case QF_Hekate: {
                QuickClose();
                // Mariko (Picofly etc.) cannot reboot into a payload - trying hangs
                // the console. Its modchip starts Hekate on every boot, so a plain
                // restart lands in Hekate. Erista still chainloads the payload.
                u64 hw = 0;
                bool mariko = true;
                if (R_SUCCEEDED(splInitialize())) {
                    if (R_SUCCEEDED(splGetConfig(SplConfigItem_HardwareType, &hw))) mariko = hw >= 2;
                    splExit();
                }
                const Action act = mariko ? Action::PowerReboot : Action::PowerPayload;
                m_payload_path = "sdmc:/bootloader/update.bin";
                if (Locked()) return act;
                AskPower(act, "Reboot to Hekate?");
                break;
            }
            default: break;
        }
        return Action::None;
    }

    void Menu::DrawQuick() {
        // Warm-up: draw the whole panel once off the right edge of the screen
        // (nothing shows) so fonts, glyphs and texts exist before it opens.
        const bool warm = !m_qs_open && !m_qs_closing && m_qs_prewarm && !m_qs_warmed;
        if (!m_qs_open && !m_qs_closing && !warm) return;
        if (warm) { QuickPoll(true); QuickPollVolume(true); }
        const Uint32 el = (Uint32)(SDL_GetTicks() - m_qs_tick);
        // The standard "ease" curve (cubic Bezier .25,.1,.25,1): a gentle
        // start, a glide, and a soft landing - no jump on the first frame.
        const float t = std::min(1.0f, el / (float)kOpenMs);
        const float e = EaseCurve(t);
        float show = m_qs_open ? e : 1.0f - e;
        if (m_qs_open && t >= 1.0f && el > kOpenMs + 100) QuickBoost(false);   // open and settled
        if (m_qs_closing && t >= 1.0f) {
            m_qs_closing = false;
            QuickBoost(false);
            if (m_qs_write_durations) { m_qs_write_durations = false; m_music.WriteDurations(); }
            return;
        }
        if (m_qs_open) { QuickPoll(false); QuickPollVolume(false); }

        // Animations: switch knobs slide, pressed cards light up.
        const u64 now_ms = SDL_GetTicks();
        const float dt = m_qs_last_draw ? std::min(0.1f, (now_ms - m_qs_last_draw) / 1000.0f) : 0.016f;
        m_qs_last_draw = now_ms;
        const float ks = std::min(1.0f, dt * 16.0f), ps = std::min(1.0f, dt * 22.0f);
        const bool on3[3] = { m_qs_airplane, m_qs_wifi, m_qs_bt };
        for (int i = 0; i < 3; i++) m_qs_knob[i] += ((on3[i] ? 1.0f : 0.0f) - m_qs_knob[i]) * ks;
        for (int i = 0; i < QF_Count && i < 32; i++) {
            const bool down = (m_qs_press == i && !m_qs_press_out) || m_qs_drag == i;
            m_qs_pressfx[i] += ((down ? 1.0f : 0.0f) - m_qs_pressfx[i]) * ps;
        }

        const int W = gfx::Gfx::Width;
        // Dim the menu behind.
        if (!warm) m_gfx->FillRect(0, 0, W, gfx::Gfx::Height, SDL_Color{ 0, 0, 0, (Uint8)(110 * show) });

        const int pxLive = W - (int)std::lround((kPW + 18) * show);
        const int pxOpen = W - (kPW + 18);
        // The whole panel, drawn with its left edge at px.
        auto drawPanel = [&](const int px) {
        const int py = kPY;
        m_qs_px = (float)px; m_qs_py = (float)py;
        m_qs_hits.clear();
        auto hit = [&](int id, float x, float y, float w, float h, float tx = 0, float tw = 0) {
            m_qs_hits.push_back({ id, x, y, w, h, tx, tw });
        };
        auto rr = [&](float x, float y, float w, float h, float r, SDL_Color c) {
            gfx::Gfx::CardStyle cs;
            cs.radius = r; cs.shadow = 0.0f; cs.fill = c;
            if (!m_gfx->Card(nullptr, x, y, w, h, cs)) m_gfx->FillRect((int)x, (int)y, (int)w, (int)h, c);
        };
        auto card = [&](float x, float y, float w, float h, float r, int id) {
            const float p = id >= 0 && id < 32 ? m_qs_pressfx[id] : 0.0f;
            rr(x, y, w, h, r, Mix(kDarker, kPressed, p));
        };
        // The focus ring glides from control to control: this only records
        // where it should be; it is drawn (animated) under the cards below.
        auto focus = [&](float x, float y, float w, float h, float r, int id) {
            if (m_qs_focus != id || !m_qs_open || m_qs_touchmode) return;
            m_qs_ring_to[0] = x - px; m_qs_ring_to[1] = y; m_qs_ring_to[2] = w; m_qs_ring_to[3] = h; m_qs_ring_to[4] = r;
            m_qs_ring_set = true;
        };
        // Same type, sizes and colours as the in-game quick settings overlay:
        // Roboto from the SD card (the console font if it is missing).
        // Sizes are em sizes in pixels, the same unit the overlay uses.
        auto face = [&](bool medium, int px) -> TTF_Font * {
            const int pt = std::max(6, px);   // the overlay sizes are em sizes too
            return m_gfx->Face(medium ? "sdmc:/slaunch/fonts/qs/Roboto-Medium.ttf"
                                      : "sdmc:/slaunch/fonts/qs/Roboto-Regular.ttf", pt);
        };
        auto fsize = [](int px) { return px >= 30 ? FontSize::Large : (px >= 22 ? FontSize::Normal : FontSize::Small); };
        // Text with its baseline at y, like the overlay.
        // Two passes: every card (a GPU shader quad) first, then all text and
        // vector strokes on top. Interleaving them flushed the GPU pipeline
        // about a hundred times a frame - the slide's stutter.
        std::vector<std::function<void()>> layer2;
        auto drawText = [&](TTF_Font *f, int x, int y, SDL_Color c, const char *str) {
            layer2.push_back([this, f, x, y, c, t = std::string(str)] { m_gfx->Text(f, x, y, c, t.c_str()); });
        };
        auto drawTextFs = [&](FontSize fs, int x, int y, SDL_Color c, const char *str) {
            layer2.push_back([this, fs, x, y, c, t = std::string(str)] { m_gfx->Text(fs, x, y, c, t.c_str()); });
        };
        auto strokeQ = [&](float ax, float ay, float bx, float by, float w, SDL_Color c) {
            layer2.push_back([this, ax, ay, bx, by, w, c] { m_gfx->Stroke(ax, ay, bx, by, w, c); });
        };
        auto text = [&](bool medium, int px, float x, float y, SDL_Color c, const char *str) -> float {
            if (TTF_Font *f = face(medium, px)) {
                drawText(f, (int)std::lround(x), (int)std::lround(y - TTF_GetFontAscent(f)), c, str);
                return (float)m_gfx->TextWidth(f, str);
            }
            const FontSize fs = fsize(px);
            drawTextFs(fs, (int)x, (int)(y - m_gfx->LineHeight(fs) * 0.8f), c, str);
            return (float)m_gfx->TextWidth(fs, str);
        };
        auto measure = [&](bool medium, int px, const char *str) -> float {
            if (TTF_Font *f = face(medium, px)) return (float)m_gfx->TextWidth(f, str);
            return (float)m_gfx->TextWidth(fsize(px), str);
        };
        auto fit = [&](const std::string &str, int px, float maxw) -> std::string {
            if (measure(false, px, str.c_str()) <= maxw) return str;
            std::string t = str;
            while (!t.empty() && measure(false, px, (t + "\xE2\x80\xA6").c_str()) > maxw) t.pop_back();
            return t + "\xE2\x80\xA6";
        };
        const SDL_Color kOn{ 242, 242, 242, 255 };     // text
        const SDL_Color kMuted{ 154, 154, 154, 255 };
        const SDL_Color kLow{ 20, 20, 20, 255 };       // cards
        const SDL_Color kHigh{ 46, 46, 46, 255 };      // tracks, button faces
        (void)kGrey; (void)kDark; (void)kDarker;

        // Panel.
        rr(px - 1.5f, py - 1.5f, kPW + 3, kPH + 3, 31.5f, SDL_Color{ 58, 58, 58, 255 });
        rr(px, py, kPW, kPH, 30, SDL_Color{ 10, 10, 10, 250 });
        // (the focus ring is drawn last, on top - see below)
        const float x0 = px + 20, x1 = px + kPW - 20, cw = x1 - x0;
        const float top = py;
        char b[64];

        // ---- alignment ------------------------------------------------------
        // Everything is placed by its visible middle: text by the middle of
        // its capitals / digits (from the font's own glyph metrics), icons by
        // their centre, so a dot, an icon and a number on one line share it.
        auto capH = [&](bool medium, int pxs) -> float {
            if (TTF_Font *f = face(medium, pxs)) {
                int a, b2, c, d, e;
                if (TTF_GetGlyphMetrics(f, '0', &a, &b2, &c, &d, &e)) return (float)d;
            }
            return pxs * 0.711f;
        };
        auto textMid = [&](bool medium, int pxs, float x, float cy, SDL_Color c, const char *str) -> float {
            if (TTF_Font *f = face(medium, pxs)) {   // the digits' ink, measured, centred on cy
                drawText(f, (int)std::lround(x), (int)std::lround(cy - m_gfx->InkMid(f)), c, str);
                return (float)m_gfx->TextWidth(f, str);
            }
            return text(medium, pxs, x, cy + capH(medium, pxs) / 2.0f, c, str);
        };
        auto textMidR = [&](bool medium, int pxs, float right, float cy, SDL_Color c, const char *str) -> float {
            const float w = measure(medium, pxs, str);
            textMid(medium, pxs, right - w, cy, c, str);
            return w;
        };
        auto textMidC = [&](bool medium, int pxs, float cx, float cy, SDL_Color c, const char *str) {
            textMid(medium, pxs, cx - measure(medium, pxs, str) / 2.0f, cy, c, str);
        };
        // A smooth stroke along a circle (screen angles, degrees, clockwise).
        auto arc = [&](float cx, float cy, float r, float a0, float a1, float w, SDL_Color c) {
            const int n = std::max(8, (int)(std::fabs(a1 - a0) / 8.0f));
            float lx = cx + r * cosf(a0 * 0.0174533f), ly = cy + r * sinf(a0 * 0.0174533f);
            for (int k = 1; k <= n; k++) {
                const float a = (a0 + (a1 - a0) * k / n) * 0.0174533f;
                const float nx = cx + r * cosf(a), ny = cy + r * sinf(a);
                strokeQ(lx, ly, nx, ny, w, c);
                lx = nx; ly = ny;
            }
        };
        auto tri = [&](float ax, float ay, float bx, float by, float cx2, float cy2, SDL_Color c) {
            layer2.push_back([this, ax, ay, bx, by, cx2, cy2, c] { m_gfx->FillTriangleAA(ax, ay, bx, by, cx2, cy2, c); });
        };
        auto disc = [&](float cx, float cy, float r, SDL_Color c) { rr(cx - r, cy - r, 2 * r, 2 * r, r, c); };
        // A crescent: the strip between a circle and a smaller one shifted
        // right, meeting at the two tips. Centred on (cx, cy) by its bounds.
        auto crescent = [&](float cx, float cy, float r, SDL_Color c) {
            const float d = 0.55f * r;
            const float ri = std::sqrt((0.342f * r - d) * (0.342f * r - d) + (0.940f * r) * (0.940f * r));
            const float shift = 0.18f * r;   // the shape's bounds are left-heavy
            const int n = 28;
            float px0 = 0, py0 = 0, qx0 = 0, qy0 = 0;
            for (int k = 0; k <= n; k++) {
                const float t = (float)k / n;
                const float ao = (70.0f + 220.0f * t) * 0.0174533f, ai = (102.5f + 155.0f * t) * 0.0174533f;
                const float pxx = cx + shift + cosf(ao) * r, pyy = cy - sinf(ao) * r;
                const float qx = cx + shift + d + cosf(ai) * ri, qy = cy - sinf(ai) * ri;
                if (k) {
                    m_gfx->FillTriangle((int)px0, (int)py0, (int)pxx, (int)pyy, (int)qx0, (int)qy0, c);
                    m_gfx->FillTriangle((int)pxx, (int)pyy, (int)qx, (int)qy, (int)qx0, (int)qy0, c);
                    strokeQ(px0, py0, pxx, pyy, 1.4f, c);
                    strokeQ(qx0, qy0, qx, qy, 1.0f, c);
                }
                px0 = pxx; py0 = pyy; qx0 = qx; qy0 = qy;
            }
        };

        // Header: title and 12-hour clock on one midline.
        {
            const float mid = top + 37;
            textMid(true, 32, x0, mid, kOn, T("Quick Settings"));
            const std::string c = Clock12();
            textMidR(false, 25, x1, mid, kOn, c.c_str());
        }

        // Status: battery left; the temperature sensor right (left / right or
        // a tap switches sensor).
        {
            const float y = top + 68, h = 42, cy = y + h / 2;
            focus(x0, y, cw, h, 14, QF_Temp);
            rr(x0, y, cw, h, 14, Mix(kLow, kPressed, m_qs_pressfx[QF_Temp]));
            hit(QF_Temp, x0, y, cw, h);
            const u32 pct = sys::BatteryPercent();
            const bool chg = sys::Charging();
            const float bw = 32, bh = 17, bx = x0 + 16, by = cy - bh / 2;
            rr(bx, by, bw, bh, 4.5f, kOn);
            rr(bx + 1.8f, by + 1.8f, bw - 3.6f, bh - 3.6f, 3, kLow);
            rr(bx + 3.4f, by + 3.4f, std::max(1.5f, (bw - 6.8f) * pct / 100.0f), bh - 6.8f, 1.8f, kOn);
            rr(bx + bw + 1.2f, cy - 3.2f, 2.6f, 6.4f, 1.3f, kOn);
            float tx = bx + bw + 14;
            if (chg) {   // a small bolt, centred on the line
                tri(tx + 5, cy - 8, tx, cy + 1, tx + 4, cy + 1, kOn);
                tri(tx + 3, cy - 1, tx + 7, cy - 1, tx + 2, cy + 8, kOn);
                tx += 12;
            }
            snprintf(b, sizeof(b), "%u%%", pct);
            textMid(false, 24, tx, cy, kOn, b);

            const int si = m_qs_sensor;
            const int tc = m_qs_temps[si];
            const char *state = tc < 0 ? "" : (tc < kWarmAt[si] ? T("Optimal") : (tc < kHotAt[si] ? T("Warm") : T("Hot")));
            char tv[24];
            if (tc < 0) snprintf(tv, sizeof(tv), "--");
            else snprintf(tv, sizeof(tv), "%d\xC2\xB0""C", tc);
            float rx = x1 - 16;
            rx -= textMidR(false, 24, rx, cy, kOn, state);
            if (*state) rx -= 10;
            rx -= textMidR(false, 24, rx, cy, kOn, tv);
            rx -= 8;
            rx -= textMidR(false, 18, rx, cy, kMuted, T(kSensorName[si]));
            disc(rx - 12, cy, 3.5f, kOn);
        }

        // Music player.
        {
            const float y = top + 120, h = 150;
            rr(x0, y, cw, h, 18, kLow);
            textMid(false, 18, x0 + 16, y + 22, kMuted, T("System Music"));
            const std::string name = m_music.TrackCount() > 0 ? m_music.CurrentName() : std::string(T("No music in sdmc:/slaunch/music"));
            textMid(false, 24, x0 + 16, y + 49, kOn, fit(name, 24, cw - 32).c_str());

            const float bs = 40, gap = (cw - 32 - 5 * bs) / 4, ccy = y + 93;
            for (int k = 0; k < 5; k++) {
                const int id = QF_Prev + k;
                const float bxx = x0 + 16 + k * (bs + gap);
                const bool main_btn = id == QF_Play;
                const float p = m_qs_pressfx[id], grow = 3.0f * p;
                focus(bxx, ccy - bs / 2, bs, bs, bs / 2.0f, id);
                const SDL_Color bg = main_btn ? Mix(kWhite, SDL_Color{ 200, 200, 200, 255 }, p) : Mix(kHigh, SDL_Color{ 70, 70, 70, 255 }, p);
                disc(bxx + bs / 2, ccy, bs / 2 + grow, bg);
                hit(id, bxx - gap / 2.0f, ccy - bs / 2 - 8, bs + gap, bs + 16);
                const SDL_Color ic = main_btn ? kBlack : kOn;
                const float cx = bxx + bs / 2, cy = ccy;
                switch (id) {
                    case QF_Prev:   // bar + triangle, centred as one shape
                        rr(cx - 7.5f, cy - 7, 2.6f, 14, 1.3f, ic);
                        tri(cx + 7.5f, cy - 7, cx + 7.5f, cy + 7, cx - 4, cy, ic);
                        break;
                    case QF_Next:
                        rr(cx + 4.9f, cy - 7, 2.6f, 14, 1.3f, ic);
                        tri(cx - 7.5f, cy - 7, cx - 7.5f, cy + 7, cx + 4, cy, ic);
                        break;
                    case QF_Play:
                        if (m_music.Enabled()) { rr(cx - 6, cy - 7.5f, 4.5f, 15, 1.6f, ic); rr(cx + 1.5f, cy - 7.5f, 4.5f, 15, 1.6f, ic); }
                        else tri(cx - 4, cy - 8.5f, cx - 4, cy + 8.5f, cx + 8.5f, cy, ic);   // optical centre
                        break;
                    case QF_Repeat: {
                        // A loop: two runs with rounded ends, an arrow on each.
                        const bool off = m_music.RepeatMode() == audio::Music::RepeatOff;
                        const SDL_Color c = off ? kMuted : ic;
                        const float w = 2.0f;
                        strokeQ(cx - 4, cy - 5, cx + 6, cy - 5, w, c);          // top run
                        arc(cx - 4, cy - 1, 4, 180, 270, w, c);                          // top-left corner
                        strokeQ(cx - 8, cy - 1, cx - 8, cy + 0.5f, w, c);
                        tri(cx + 9.5f, cy - 5, cx + 5.5f, cy - 8.5f, cx + 5.5f, cy - 1.5f, c);   // arrow right
                        strokeQ(cx + 4, cy + 5, cx - 6, cy + 5, w, c);          // bottom run
                        arc(cx + 4, cy + 1, 4, 0, 90, w, c);                             // bottom-right corner
                        strokeQ(cx + 8, cy + 1, cx + 8, cy - 0.5f, w, c);
                        tri(cx - 9.5f, cy + 5, cx - 5.5f, cy + 1.5f, cx - 5.5f, cy + 8.5f, c);   // arrow left
                        if (!off) disc(cx, cy + 12.5f, 1.8f, c);
                        if (m_music.RepeatMode() == audio::Music::RepeatOne) {   // a "1" in the middle of the loop
                            strokeQ(cx + 0.5f, cy - 2.5f, cx + 0.5f, cy + 2.5f, 1.6f, c);
                            strokeQ(cx - 1.3f, cy - 1.2f, cx + 0.5f, cy - 2.5f, 1.4f, c);
                        }
                        break;
                    }
                    case QF_Shuffle: {
                        // Two crossing paths, each ending in an arrow to the right.
                        const SDL_Color c = m_music.Shuffle() ? ic : kMuted;
                        const float w = 2.0f;
                        strokeQ(cx - 9, cy - 5, cx - 4, cy - 5, w, c);
                        strokeQ(cx - 4, cy - 5, cx + 3, cy + 5, w, c);
                        strokeQ(cx + 3, cy + 5, cx + 5.5f, cy + 5, w, c);
                        tri(cx + 9.5f, cy + 5, cx + 5.5f, cy + 1.5f, cx + 5.5f, cy + 8.5f, c);
                        strokeQ(cx - 9, cy + 5, cx - 4, cy + 5, w, c);
                        strokeQ(cx - 4, cy + 5, cx + 3, cy - 5, w, c);
                        strokeQ(cx + 3, cy - 5, cx + 5.5f, cy - 5, w, c);
                        tri(cx + 9.5f, cy - 5, cx + 5.5f, cy - 8.5f, cx + 5.5f, cy - 1.5f, c);
                        if (m_music.Shuffle()) disc(cx, cy + 12.5f, 1.8f, c);
                        break;
                    }
                }
            }
            // Progress: times and bar on one midline.
            const float pcy = y + 133;
            const double pos = m_music.Position();
            const double dur = m_music.TrackCount() > 0 ? m_music.Duration(m_music.TrackIndex()) : 0.0;
            const std::string l = MinSec(pos), r = dur > 0 ? MinSec(dur) : std::string("--:--");
            const float lw = textMid(false, 16, x0 + 16, pcy, kMuted, l.c_str());
            const float rw = textMidR(false, 16, x1 - 16, pcy, kMuted, r.c_str());
            const float bx = x0 + 16 + lw + 10, bw = cw - 32 - lw - rw - 20;
            rr(bx, pcy - 2, bw, 4, 2, kHigh);
            if (dur > 0) rr(bx, pcy - 2, std::max(4.0f, (float)(bw * std::min(1.0, pos / dur))), 4, 2, kOn);
        }

        // Sliders: label and value on one line, the track under them.
        float y = top + 280;
        auto slider = [&](int id, const char *label, int pct) {
            const float h = 43, lcy = y + 13, tcy = y + 29.5f;
            focus(x0, y, cw, h, 14, id);
            const bool dragging = m_qs_drag == id;
            rr(x0, y, cw, h, 14, dragging ? kPressed : kLow);
            textMid(false, 18, x0 + 16, lcy, kOn, label);
            char v[16]; if (pct < 0) snprintf(v, sizeof(v), "--"); else snprintf(v, sizeof(v), "%d%%", pct);
            const float vw = textMidR(false, 18, x1 - 16, lcy, kMuted, v);
            if (m_qs_focus == id && m_qs_open && !m_qs_touchmode && (id == QF_MainVol || id == QF_MusicVol || id == QF_SfxVol))
                textMidR(false, 18, x1 - 16 - vw - 12, lcy, kMuted, T("A: Reset"));
            const float tx = x0 + 16, tw = cw - 32;
            rr(tx, tcy - 2, tw, 4, 2, kHigh);
            const float kx = tx + tw * std::max(0, pct) / 100.0f;
            if (pct > 0) rr(tx, tcy - 2, std::max(4.0f, kx - tx), 4, 2, kOn);
            disc(std::clamp(kx, tx + 2, tx + tw - 2), tcy, 7.5f + 3.0f * m_qs_pressfx[id], kWhite);
            hit(id, x0, y, cw, h, tx, tw);
            y += 48;
        };
        slider(QF_MainVol, T("Main Volume"),
               m_qs_vol < 0 ? -1 : (int)std::lround(m_qs_vol * 100.0 / std::max(1, m_qs_volmax)));
        slider(QF_MusicVol, T("Music"), m_music.Volume());
        slider(QF_SfxVol, T("Sound Effects"), m_sfx.Volume());
        slider(QF_Bright, T("Brightness"), m_qs_bright);

        // Switches: label and switch on the row's midline.
        y = top + 472;
        auto toggle = [&](int id, int k, const char *label) {
            const float h = 35, cy = y + h / 2;
            focus(x0, y, cw, h, 12, id);
            rr(x0, y, cw, h, 12, Mix(kLow, kPressed, m_qs_pressfx[id]));
            textMid(false, 24, x0 + 16, cy, kOn, label);
            const float a = m_qs_knob[k];
            const float sw = 46, sh = 26, sx = x1 - 14 - sw, sy = cy - sh / 2;
            rr(sx, sy, sw, sh, sh / 2.0f, Mix(kHigh, kWhite, a));
            const float kr = (sh - 8) / 2.0f;
            disc(sx + 4 + kr + a * (sw - sh), cy, kr, Mix(kKnobOff, kBlack, a));
            hit(id, x0, y, cw, h);
            y += 40;
        };
        toggle(QF_Airplane, 0, T("Airplane Mode"));
        toggle(QF_Wifi, 1, T("Wi-Fi"));
        toggle(QF_Bt, 2, T("Bluetooth"));

        // Power row: icon over label, the pair centred in the button.
        {
            const float by = top + 592, bh = kPH - 18 - 592, gap = 10, bw = (cw - 3 * gap) / 4;
            const float icy = by + 28, lcy = by + 55;
            const char *labels[4] = { T("Sleep"), T("Restart"), T("Power Off"), T("Hekate") };
            for (int k = 0; k < 4; k++) {
                const int id = QF_Sleep + k;
                const float bxx = x0 + k * (bw + gap);
                focus(bxx, by, bw, bh, 16, id);
                const SDL_Color bgc = Mix(kLow, kPressed, m_qs_pressfx[id]);
                rr(bxx, by, bw, bh, 16, bgc);
                hit(id, bxx, by, bw, bh);
                const float cx = bxx + bw / 2, cy = icy;
                switch (id) {
                    case QF_Sleep:   // a moon: a disc with a second one cut out of its top right
                        disc(cx - 1, cy, 9.5f, kOn);
                        disc(cx + 3.5f, cy - 4, 8.2f, bgc);
                        break;
                    case QF_Restart: {   // a circle open at the top right, its arrow following the arc
                        const float r = 8.5f, end = 255.0f;
                        arc(cx, cy, r, -40, end, 2.4f, kOn);
                        const float a = end * 0.0174533f;
                        const float ex = cx + r * cosf(a), ey = cy + r * sinf(a);
                        const float tx = -sinf(a), ty = cosf(a), nx = -ty, ny = tx;
                        tri(ex + tx * 6, ey + ty * 6, ex - tx * 1.5f + nx * 4.5f, ey - ty * 1.5f + ny * 4.5f,
                            ex - tx * 1.5f - nx * 4.5f, ey - ty * 1.5f - ny * 4.5f, kOn);
                        break;
                    }
                    case QF_Power:
                        arc(cx, cy + 0.8f, 9, -50, 230, 2.4f, kOn);
                        strokeQ(cx, cy - 10.5f, cx, cy - 1.5f, 2.4f, kOn);
                        break;
                    case QF_Hekate:   // a framed square with a bar across, centred
                        rr(cx - 9, cy - 9, 18, 18, 4.5f, kOn);
                        rr(cx - 6.6f, cy - 6.6f, 13.2f, 13.2f, 2.6f, bgc);
                        rr(cx - 6.6f, cy - 1.1f, 13.2f, 2.2f, 1.1f, kOn);
                        break;
                }
                const std::string lab = fit(labels[k], 18, bw - 8);
                textMidC(false, 18, cx, lcy, kOn, lab.c_str());
            }
        }

        for (auto &f : layer2) f();
        // The focus ring: a white outline drawn over everything (cards inside
        // cards, like the music buttons, would hide one drawn underneath), at
        // its animated position so it glides from control to control.
        if (m_qs_ring_set && m_qs_open && !m_qs_touchmode && m_qs_ring[2] > 0) {
            const float x = px + m_qs_ring[0] - 4, y = m_qs_ring[1] - 4, w = m_qs_ring[2] + 8, h = m_qs_ring[3] + 8;
            const float r = std::min({ m_qs_ring[4] + 4, w / 2, h / 2 }), lw = 3.0f, o = lw / 2;
            auto seg = [&](float ax, float ay, float bx, float by) { m_gfx->Stroke(ax, ay, bx, by, lw, kWhite); };
            auto corner = [&](float cx, float cy, float a0) {
                const int n = 8;
                for (int k = 0; k < n; k++) {
                    const float t0 = (a0 + 90.0f * k / n) * 0.0174533f, t1 = (a0 + 90.0f * (k + 1) / n) * 0.0174533f;
                    seg(cx + (r - o) * cosf(t0), cy + (r - o) * sinf(t0), cx + (r - o) * cosf(t1), cy + (r - o) * sinf(t1));
                }
            };
            seg(x + r, y + o, x + w - r, y + o);
            seg(x + r, y + h - o, x + w - r, y + h - o);
            seg(x + o, y + r, x + o, y + h - r);
            seg(x + w - o, y + r, x + w - o, y + h - r);
            corner(x + r, y + r, 180); corner(x + w - r, y + r, 270);
            corner(x + w - r, y + h - r, 0); corner(x + r, y + h - r, 90);
        }
        };
        // Sliding in or out: the panel is drawn once into a texture and only
        // that image moves, so every frame of the slide costs one blit (as the
        // in-game panel does) instead of a full redraw. Open: drawn live.
        if (warm) {
            drawPanel(W + 40);   // entirely off screen
            m_qs_warmed = true;
            m_qs_prewarm = false;
            m_qs_hits.clear();
            return;
        }
        const bool sliding = false;   // live every frame: a snapshot never matched the live panel exactly
        if (sliding) {
            constexpr int kTexX = 20, kTexW = kPW + 40, kTexH = gfx::Gfx::Height;
            SDL_Renderer *r = m_gfx->Renderer();
            if (!m_qs_tex) {
                m_qs_tex = SDL_CreateTexture(r, SDL_PIXELFORMAT_ABGR8888, SDL_TEXTUREACCESS_TARGET, kTexW, kTexH);
                if (m_qs_tex) SDL_SetTextureBlendMode(m_qs_tex, SDL_BLENDMODE_BLEND);
            }
            if (m_qs_tex && !m_qs_tex_ok) {
                m_gfx->FxClose();
                SDL_Texture *prev = SDL_GetRenderTarget(r);
                if (SDL_SetRenderTarget(r, m_qs_tex)) {
                    SDL_SetRenderDrawColor(r, 0, 0, 0, 0);
                    SDL_RenderClear(r);
                    drawPanel(kTexX);
                    m_gfx->FxClose();
                    SDL_SetRenderTarget(r, prev);
                    m_qs_tex_ok = true;
                } else {
                    SDL_SetRenderTarget(r, prev);
                }
            }
            if (m_qs_tex && m_qs_tex_ok) m_gfx->DrawImage(m_qs_tex, pxLive - kTexX, 0, kTexW, kTexH);
            else drawPanel(pxLive);
        } else {
            const bool had = m_qs_ring_set;
            drawPanel(pxLive);
            // Glide the ring toward where focus is now (snap the first time).
            if (m_qs_ring_set) {
                if (!had || m_qs_ring[2] <= 0) for (int k = 0; k < 5; k++) m_qs_ring[k] = m_qs_ring_to[k];
                else {
                    const float g = std::min(1.0f, dt * 20.0f);
                    for (int k = 0; k < 5; k++) m_qs_ring[k] += (m_qs_ring_to[k] - m_qs_ring[k]) * g;
                }
            }
        }
        if (m_qs_open && !m_qs_touchmode)
            DrawHint({ {{"up", "down"}, "Select"}, {{"left", "right"}, "Adjust"}, {{"a"}, "OK"}, {{"b"}, "Close"} });
    }

    // A slider set from a finger: frac is 0..1 along its track.
    void Menu::QuickSetSlider(int id, float frac, bool commit) {
        frac = std::clamp(frac, 0.0f, 1.0f);
        switch (id) {
            case QF_MainVol:
                if (m_qs_aud) {
                    const int v = (int)std::lround(frac * m_qs_volmax);
                    if (v != m_qs_vol) {
                        AudioTarget tgt = AudioTarget_Speaker;
                        audctlGetActiveOutputTarget(&tgt);
                        SetConsoleVolume(tgt, v);
                        m_qs_vol = v;
                        m_sfx.Play(audio::Sfx::Move);
                    }
                }
                break;
            case QF_MusicVol: {
                const int v = (int)std::lround(frac * 20) * 5;   // 5% steps
                if (v != m_music.Volume()) m_music.SetVolume(v);
                break;
            }
            case QF_SfxVol: {
                const int v = (int)std::lround(frac * 20) * 5;
                if (v != m_sfx.Volume()) m_sfx.SetVolume(v);
                if (commit) { SaveSettings(); m_sfx.Play(audio::Sfx::Move); }
                break;
            }
            case QF_Bright:
                if (m_qs_lbl) {
                    const int v = (int)std::lround(frac * 100);
                    if (v != m_qs_bright) {
                        m_qs_bright = v;
                        lblSetCurrentBrightnessSetting(v / 100.0f);
                        lblApplyCurrentBrightnessSettingToBacklight();
                    }
                }
                break;
            default: break;
        }
    }

    // Touch: tap a control, drag a slider, tap outside the panel to close it.
    Menu::Action Menu::OnTouchQuick(int phase, int x, int y) {
        m_qs_touchmode = true;
        auto find = [&](float fx, float fy) -> const QsHit * {
            for (const QsHit &h : m_qs_hits)
                if (fx >= h.x && fx < h.x + h.w && fy >= h.y && fy < h.y + h.h) return &h;
            return nullptr;
        };
        auto frac = [&](const QsHit &h) { return h.tw > 0 ? (x - h.tx) / h.tw : 0.0f; };
        if (phase == 0) {
            m_qs_press = m_qs_drag = -1;
            m_qs_press_out = false;
            const bool inside = x >= m_qs_px && x < m_qs_px + kPW && y >= m_qs_py && y < m_qs_py + kPH;
            if (!inside) { QuickClose(); m_sfx.Play(audio::Sfx::Back); return Action::None; }
            const QsHit *h = find((float)x, (float)y);
            if (!h) return Action::None;
            m_qs_focus = h->id;
            if (h->tw > 0) { m_qs_drag = h->id; QuickSetSlider(h->id, frac(*h), false); }
            else m_qs_press = h->id;
            return Action::None;
        }
        if (phase == 1) {
            if (m_qs_drag >= 0) {
                for (const QsHit &h : m_qs_hits) if (h.id == m_qs_drag) { QuickSetSlider(h.id, frac(h), false); break; }
            } else if (m_qs_press >= 0) {
                const QsHit *h = find((float)x, (float)y);
                m_qs_press_out = !h || h->id != m_qs_press;
            }
            return Action::None;
        }
        // phase 2: release
        Action act = Action::None;
        if (m_qs_drag >= 0) {
            for (const QsHit &h : m_qs_hits) if (h.id == m_qs_drag) { QuickSetSlider(h.id, frac(h), true); break; }
        } else if (m_qs_press >= 0 && !m_qs_press_out) {
            m_qs_focus = m_qs_press;
            const bool keep = m_qs_touchmode;
            if (m_qs_focus == QF_Temp) { QuickCycleSensor(1); m_sfx.Play(audio::Sfx::Move); m_qs_press = -1; return Action::None; }
            act = OnButtonQuick(Btn::A);
            m_qs_touchmode = keep;
        }
        m_qs_press = m_qs_drag = -1;
        m_qs_press_out = false;
        return act;
    }

}  // namespace sl::menu::ui
