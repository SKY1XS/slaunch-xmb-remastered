#include "ui.hpp"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace qs {

namespace {

// Geometry (layer pixels; the layer is 448x720 at 720p).
constexpr float kMarginY = 16;                      // panel top/bottom gap (like the HOME panel)
constexpr float kO = 22;                            // panel left edge in the layer (480 wide: x 822 on screen)
constexpr float kOY = kMarginY;                     // panel top in the layer
constexpr float kPW = 440;                          // panel width, as the HOME panel
constexpr float kPH = Ui::kLayerH - 2 * kMarginY;   // panel height (688)
constexpr float kPad = 20;
constexpr float kCW = kPW - 2 * kPad;               // content width
constexpr float kGap = 10;
constexpr float kTileW = (kCW - kGap) / 2, kTileH = 72;
constexpr float kTilesY = 222;
constexpr float kIconZone = 64;                     // icon half of a split tile (touch area)
constexpr float kIconBox = 44, kIconInset = 10;     // icon container
constexpr float kTextX = kIconInset + kIconBox + 8;  // tile title and subtitle
constexpr float kX0 = 20;                           // content inset, like the HOME panel
constexpr float kCW2 = kPW - 2 * kX0;
constexpr float kStatusY = 68, kStatusH = 42;
constexpr float kMusicY = 120, kMusicH = 150;
constexpr float kSliderY = 280, kSliderH = 43, kSliderStep = 48;
constexpr float kSliderInset = 16;                   // track inset inside a slider card
constexpr float kToggleY = 472, kToggleH = 35, kToggleStep = 40;
constexpr float kBtnY = 592, kBtnH = kPH - 18 - 592;
constexpr float kStatsY = 470, kStatsH = 114;
constexpr float kPowerH = 52, kPowerY = kPH - kPad - kPowerH;
constexpr float kRowH = 60, kRowStep = 68;
constexpr int kMaxRows = 6;
constexpr float kBounce = 12;                       // how far a pressed tile pushes its neighbor
constexpr double kRefreshEvery = 0.5;

// "Pastel Dream" palette: the cream, rose and cyan of the installed home menu theme.
constexpr Color kPanel = Hex(0x0A0A0A);
constexpr Color kBorder = Hex(0x3A3A3A);
constexpr Color kSurface = Hex(0x1E1E1E);
constexpr Color kSurfaceLow = Hex(0x141414);
constexpr Color kSurfaceHigh = Hex(0x2E2E2E);
constexpr Color kSurfacePressed = Hex(0x303030);
constexpr Color kOnSurface = Hex(0xF2F2F2);
constexpr Color kMuted = Hex(0x9A9A9A);
constexpr Color kPrimary = Hex(0xF2F2F2);
constexpr Color kPrimaryHigh = Hex(0xFFFFFF);
constexpr Color kOnPrimary = Hex(0x0A0A0A);
constexpr Color kOnPrimaryHigh = Hex(0x000000);
constexpr Color kOnPrimaryMuted = Hex(0x4A4A4A);
constexpr Color kDanger = Hex(0xE6E6E6);
constexpr Color kOnDanger = Hex(0x0A0A0A);
constexpr Color kFocus = Hex(0xFFFFFF);
constexpr Color kRipple = Hex(0xFFFFFF, 0x22);
constexpr Color kWarn = Hex(0xBDBDBD);
constexpr Color kKeyCap = Hex(0x2E2E2E);

// Material Symbols code points (subset built by tools/make_fonts.py).
namespace icon {
constexpr uint32_t Headphones = 0xF01F, HeadsetOff = 0xE33A, BluetoothOff = 0xE1A9;
constexpr uint32_t Wifi = 0xE63E, WifiOff = 0xE648, Wifi1 = 0xEBE4, Wifi2 = 0xEBD6, Wifi3 = 0xEBE1;
constexpr uint32_t Speed = 0xE9E4, Flight = 0xE539, Charging = 0xE1A3, Light = 0xE518;
constexpr uint32_t VolumeUp = 0xE050, VolumeDown = 0xE04D, VolumeOff = 0xE04F;
constexpr uint32_t Power = 0xF8C7, Restart = 0xF053, Chevron = 0xE5CC, Back = 0xE5C4, Layers = 0xE53B;
constexpr uint32_t Bolt = 0xEA0B;
}  // namespace icon

// UI strings (English only).
struct Text {
    const char* weekdays[7];
    const char* months[12];
    const char *headphones, *on, *off, *connecting, *btOff, *wifi, *noNetwork, *airplane, *handheldOnly, *boost, *hekate, *status, *optimal, *warm, *hot, *battery,
        *needSysclk, *chargePause, *notCharging, *charging, *pluggedIn, *onBattery, *overlays, *count, *none,
        *reboot, *powerOff, *again, *devices, *noDevices, *autoOn, *autoPaused, *connected, *noOverlays, *select,
        *more, *close, *mhz, *soc, *pcb, *draw, *charge, *watt, *noSysclk, *noBt, *network, *signal, *ip,
        *notConnected, *airplaneOn;
    const char* signalWords[4];
};

const Text kEn = {
    {"Sunday", "Monday", "Tuesday", "Wednesday", "Thursday", "Friday", "Saturday"},
    {"January", "February", "March", "April", "May", "June", "July", "August", "September", "October", "November",
     "December"},
    "Headphones", "On", "Off", "Connecting…", "Bluetooth off", "Wi-Fi", "No network", "Airplane mode",
    "Handheld only", "Overclock", "Hekate", "Status", "Optimal", "Warm", "Hot", "Battery", "Needs Horizon-OC", "Pause charging", "Not charging", "Charging", "Plugged in",
    "On battery", "Overlays", "%d", "None", "Restart", "Power off", "Tap again", "Paired devices",
    "No paired headphones", "Auto-connect on", "Auto-connect paused", "Connected", "No other overlays", "select",
    "details", "close", "MHz", "SoC", "Board", "Draw", "Charge", "W",
    "Horizon-OC is not running: overclock and sensors unavailable", "Bluetooth unavailable", "Network", "Signal",
    "IP address", "Not connected", "Airplane mode is on: Wi-Fi and headphones can be turned on one by one",
    {"Weak", "Weak", "Good", "Excellent"},
};

constexpr int kSensors = 6;
const char* const kSensorName[kSensors] = {"System", "CPU", "GPU", "Memory", "Board", "Battery"};
constexpr int kWarmAt[kSensors] = {55, 60, 60, 60, 50, 40};
constexpr int kHotAt[kSensors] = {70, 80, 80, 80, 60, 45};

// y of the cubic Bezier (0,0) (.25,.1) (.25,1) (1,1) at x = t: the standard "ease" curve.
inline float EaseCurve(float t) {
    if (t <= 0) return 0;
    if (t >= 1) return 1;
    auto bx = [](float u) { return 3 * (1 - u) * (1 - u) * u * 0.25f + 3 * (1 - u) * u * u * 0.25f + u * u * u; };
    auto by = [](float u) { return 3 * (1 - u) * (1 - u) * u * 0.1f + 3 * (1 - u) * u * u * 1.0f + u * u * u; };
    float lo = 0, hi = 1, u = t;
    for (int k = 0; k < 24; k++) { u = (lo + hi) / 2; if (bx(u) < t) lo = u; else hi = u; }
    return by(u);
}

inline float EaseOut(float t) { return 1 - (1 - t) * (1 - t) * (1 - t); }
inline float Clamp01(float v) { return std::clamp(v, 0.f, 1.f); }
inline float Lerp(float a, float b, float t) { return a + (b - a) * t; }

bool IsTile(int id) { return id >= 1 && id <= 6; }  // kHeadphones .. kOverlays

}  // namespace

static const Text* const T = &kEn;

Ui::Ui(System& sys) : sys_(sys), buf_(size_t(kLayerW) * kLayerH), cv_(kLayerW, kLayerH) {
    cv_.Bind(buf_.data(), false);
}

// ------------------------------------------------------------ springs

void Ui::Spring::Step(float dt, float stiffness, float damping) {
    // Small fixed steps keep the stiff press spring stable at any frame rate.
    int n = std::max(1, int(std::ceil(dt * 240)));
    float h = dt / n;
    for (int i = 0; i < n; i++) {
        float a = -stiffness * (x - target) - damping * v;
        v += a * h;
        x += v * h;
    }
    if (Settled()) {
        x = target;
        v = 0;
    }
}

bool Ui::Spring::Settled() const { return std::fabs(x - target) < 0.003f && std::fabs(v) < 0.03f; }

// ------------------------------------------------------------ open / close

void Ui::Open(Side side, bool tracking, double now) {
    side_ = side;
    visible_ = true;
    page_ = Page::Main;
    focus_ = kPlay;
    ringHave_ = false;
    ringSnap_ = true;
    musicDirty_ = false;
    sys_.LoadMusic(st_);
    musicLoaded_ = st_;
    focusVisible_ = false;
    armed_ = kNone;
    pressed_ = kNone;
    rippleId_ = kNone;
    request_ = Request::None;
    anims_.clear();
    // Only the cheap part now; the full poll runs once the panel stops moving.
    sys_.RefreshClock(st_);
    lastRefresh_ = now - kRefreshEvery;
    now_ = lastStep_ = now;
    reveal_ = 0;
    animating_ = false;
    if (tracking) {
        drag_ = Drag::TrackOpen;
        wasDown_ = true;
        startT_ = lastT_ = now;
        lastX_ = -1;
        vx_ = 0;
    } else {
        drag_ = Drag::None;
        wasDown_ = false;
        AnimateReveal(1, now);
    }
    Layout();
    DamageAll();
}

void Ui::Close(double now) {
    if (musicDirty_) { sys_.SaveMusic(st_, musicLoaded_); musicDirty_ = false; }
    drag_ = Drag::None;
    pressed_ = kNone;
    AnimateReveal(0, now);
}

void Ui::HideNow() {
    if (musicDirty_) { sys_.SaveMusic(st_, musicLoaded_); musicDirty_ = false; }
    visible_ = false;
    reveal_ = 0;
    animating_ = false;
    drag_ = Drag::None;
    pressed_ = kNone;
}

void Ui::AnimateReveal(float to, double now) {
    animFrom_ = reveal_;
    animTo_ = to;
    animStart_ = now;
    animDur_ = std::max(0.12, 0.30 * std::fabs(to - reveal_));
    animating_ = true;
}

Ui::Request Ui::TakeRequest(OverlayEntry* launch) {
    Request r = request_;
    request_ = Request::None;
    if (launch) *launch = launch_;
    return r;
}

float Ui::PanelX() const {
    float hidden = kPW + kO + 8;
    return side_ == Side::Left ? kO - (1 - reveal_) * hidden : kO + (1 - reveal_) * hidden;
}

// ------------------------------------------------------------ update

bool Ui::Update(const Input& in) {
    now_ = in.now;
    if (!visible_) return false;
    float dt = float(std::clamp(now_ - lastStep_, 0.0, 0.05));
    lastStep_ = now_;

    // Status IPC takes a few milliseconds: never while the panel moves, and
    // not in the middle of a press animation unless that runs long.
    bool busy = animating_ || drag_ != Drag::None || (animsActive_ && now_ - lastRefresh_ < 1.5);
    if (now_ - lastRefresh_ >= kRefreshEvery && !busy) Refresh();
    if (armed_ != kNone && now_ - armedAt_ > 3) {
        armed_ = kNone;
        DamageItem(kReboot);
        DamageItem(kPower);
        DamageItem(kBoost);
    }

    bool closing = animating_ && animTo_ == 0;
    if (!closing) {
        HandleKeys(in);
        HandleTouch(in);
    }
    Layout();
    StepAnims(dt);
    // Glide the focus ring toward its control; redraw while it moves.
    if (focusVisible_ && ringHave_ && page_ == Page::Main) {
        float g = std::min(1.0f, dt * 20.0f), moved = 0;
        for (int k = 0; k < 5; k++) {
            float d = ringTo_[k] - ring_[k];
            if (std::fabs(d) < 0.05f) { ring_[k] = ringTo_[k]; continue; }
            ring_[k] += d * g;
            moved += std::fabs(d);
        }
        if (moved > 0) DamageAll();
    }

    if (animating_) {
        float t = float((now_ - animStart_) / animDur_);
        if (t >= 1) {
            t = 1;
            animating_ = false;
        }
        reveal_ = animFrom_ + (animTo_ - animFrom_) * EaseCurve(t);   // gentle start, glide, soft landing
        if (!animating_ && animTo_ == 0) {
            visible_ = false;
            reveal_ = 0;
        }
    }
    return visible_;
}

void Ui::Refresh() {
    sys_.Refresh(st_);
    ApplyHolds();
    lastRefresh_ = now_;
    DamageAll();
}

void Ui::Keep(Hold& h, bool value, double seconds) {
    h.active = true;
    h.value = value;
    h.until = now_ + seconds;
}

// Call right after the console state was read: it compares what the console
// reports with the held values, so on a stale State it would end holds early.
void Ui::ApplyHolds() {
    // Returns true while the hold still decides what is shown.
    auto holding = [&](Hold& h, bool reached) {
        if (h.active && (reached || now_ > h.until)) h.active = false;
        return h.active;
    };
    if (holding(holdHp_, holdHp_.value ? st_.hpConnected : !(st_.hpConnected || st_.hpConnecting))) {
        if (holdHp_.value) st_.hpConnecting = !st_.hpConnected;
        else st_.hpConnected = st_.hpConnecting = false;
    }
    if (holding(holdWifi_, st_.wifiOn == holdWifi_.value)) st_.wifiOn = holdWifi_.value;
    if (holding(holdBt_, st_.radioOn == holdBt_.value)) st_.radioOn = holdBt_.value;
    if (holding(holdBoost_, st_.boost == holdBoost_.value)) st_.boost = holdBoost_.value;
    if (holding(holdCharge_, st_.chargingEnabled == holdCharge_.value)) st_.chargingEnabled = holdCharge_.value;
}

void Ui::HandleKeys(const Input& in) {
    uint64_t d = in.down;
    if (!d) return;
    DamageAll();
    if (d & key::B) {
        if (page_ != Page::Main) SetPage(Page::Main);
        else Close(now_);
        return;
    }
    auto ensureFocus = [&] {
        if (Find(focus_) && Focusable(focus_)) return;
        for (const Item& it : items_)
            if (Focusable(it.id)) {
                focus_ = it.id;
                break;
            }
    };
    uint64_t dirs = key::AnyUp | key::AnyDown | key::AnyLeft | key::AnyRight;
    if (d & dirs) {
        if (!focusVisible_) {
            focusVisible_ = true;
            ensureFocus();
            return;
        }
        bool horizontal = d & (key::AnyLeft | key::AnyRight);
        float sign = (d & key::AnyRight) ? 1.f : -1.f;
        if (horizontal && focus_ == kTemp && page_ == Page::Main) {
            CycleSensor(int(sign));
            return;
        }
        if (horizontal && IsSlider(focus_)) {
            AdjustSlider(focus_, sign);
            return;
        }
        MoveFocus(d);
        return;
    }
    if (d & key::A) {
        if (!focusVisible_) {
            focusVisible_ = true;
            ensureFocus();
            return;
        }
        Activate(focus_, now_);
    } else if (d & key::X) {
        focusVisible_ = true;
        Secondary(focus_);
    }
}

void Ui::CycleSensor(int d) {
    for (int k = 0; k < kSensors; k++) {
        st_.sensor = (st_.sensor + d + kSensors) % kSensors;
        if (st_.temps[st_.sensor] >= 0) break;
    }
    DamageItem(kTemp);
}

bool Ui::IsSlider(int id) { return id == kVolume || id == kMusicVol || id == kSfxVol || id == kBrightness; }

float Ui::SliderValue(int id) const {
    switch (id) {
        case kVolume: return st_.volReady ? st_.volume : -1;
        case kMusicVol: return st_.musicVol / 100.f;
        case kSfxVol: return st_.sfxVol / 100.f;
        case kBrightness: return st_.lblReady ? st_.brightness : -1;
        default: return -1;
    }
}

// D-pad: the same steps as the HOME panel (one volume step, 10%).
void Ui::AdjustSlider(int id, float sign) {
    if (id == kVolume && st_.volReady) {
        float step = 1.f / float(std::max(1, st_.volSteps));
        sys_.SetVolume(st_, std::clamp(std::round(st_.volume / step + sign) * step, 0.f, 1.f));
    } else if (id == kMusicVol) {
        st_.musicVol = std::clamp(st_.musicVol + int(10 * sign), 0, 100);
        musicDirty_ = true;
    } else if (id == kSfxVol) {
        st_.sfxVol = std::clamp(st_.sfxVol + int(10 * sign), 0, 100);
        musicDirty_ = true;
    } else if (id == kBrightness && st_.lblReady && !st_.docked) {
        sys_.SetBrightness(st_, std::clamp(st_.brightness + 0.1f * sign, 0.f, 1.f), true);
    }
    DamageItem(id);
}

void Ui::SetSlider(int id, float lx, bool commit) {
    const Item* s = Find(id);
    if (!s) return;
    float v = Clamp01((lx - s->x - kSliderInset) / (s->w - 2 * kSliderInset));
    if (id == kBrightness) {
        sys_.SetBrightness(st_, v, commit);
    } else if (id == kVolume) {
        sys_.SetVolume(st_, v);
        if (commit) {  // the console has whole steps only
            float steps = float(std::max(1, st_.volSteps));
            st_.volume = std::round(st_.volume * steps) / steps;
        }
    } else {
        int pct = int(std::lround(v * 20)) * 5;  // 5% steps, like the HOME panel
        (id == kMusicVol ? st_.musicVol : st_.sfxVol) = pct;
        musicDirty_ = true;
    }
    DamageItem(id);
}

void Ui::HandleTouch(const Input& in) {
    const Touch& t = in.touch;
    bool left = side_ == Side::Left;
    // A released touch reports no position: use where the finger last was.
    float x = t.down ? t.x : lastX_, y = t.down ? t.y : lastY_;
    float lx = x - LayerX() - PanelX();
    float ly = y - kOY;

    if (t.down && !wasDown_) {
        startX_ = lastX_ = t.x;
        startY_ = lastY_ = t.y;
        startT_ = lastT_ = now_;
        vx_ = 0;
        outside_ = lx < 0 || lx > kPW || ly < 0 || ly > kPH;
        pressed_ = outside_ ? kNone : HitTest(lx, ly);
        if (focusVisible_) {
            focusVisible_ = false;
            DamageAll();
        }
        bool brightnessOk = st_.lblReady && !st_.docked;
        bool sliderOk = IsSlider(pressed_) && (pressed_ != kBrightness || brightnessOk) &&
                        (pressed_ != kVolume || st_.volReady) && (page_ == Page::Main);
        if (sliderOk) {
            drag_ = Drag::Slider;
            dragSlider_ = pressed_;
            focus_ = pressed_;
            SetSlider(pressed_, lx, false);
        } else {
            drag_ = Drag::Pending;
            if (pressed_ != kNone && !IsSlider(pressed_)) {
                if (rippleId_ != kNone) DamageItem(rippleId_);
                rippleId_ = pressed_;
                rippleX_ = lx;
                rippleY_ = ly;
                rippleT_ = rippleA_ = 0;
            }
        }
    } else if (t.down && wasDown_) {
        if (lastX_ < 0) {  // first sample of an edge swipe handed over from the input thread
            startX_ = lastX_ = t.x;
            startY_ = lastY_ = t.y;
            lastT_ = now_;
        }
        double dt = now_ - lastT_;
        if (dt > 0) vx_ = vx_ * 0.5f + float((t.x - lastX_) / dt) * 0.5f;
        lastX_ = t.x;
        lastY_ = t.y;
        if (dt > 0) lastT_ = now_;
        float dx = t.x - startX_, dy = t.y - startY_;
        switch (drag_) {
            case Drag::TrackOpen: {
                float dist = left ? t.x : kScreenW - t.x;
                reveal_ = std::clamp(dist / (kPW * 0.85f), 0.f, 1.f);
                animating_ = false;
                break;
            }
            case Drag::Brightness:
            case Drag::Volume:
                SetSlider(drag_ == Drag::Brightness ? kBrightness : kVolume, lx, false);
                break;
            case Drag::Slider:
                SetSlider(dragSlider_, lx, false);
                break;
            case Drag::Pending:
                if (std::hypot(dx, dy) > 18) {
                    float toEdge = left ? -dx : dx;
                    if (std::fabs(dx) > std::fabs(dy) && toEdge > 0) {
                        drag_ = Drag::Panel;
                        dragReveal0_ = reveal_;
                        animating_ = false;
                    } else {
                        drag_ = Drag::None;
                    }
                    pressed_ = kNone;
                }
                break;
            case Drag::Panel: {
                float toEdge = left ? -dx : dx;
                reveal_ = std::clamp(dragReveal0_ - std::max(0.f, toEdge) / kPW, 0.f, 1.f);
                break;
            }
            case Drag::None:
                break;
        }
    } else if (!t.down && wasDown_) {
        float inward = left ? vx_ : -vx_;  // > 0: moving away from the edge
        switch (drag_) {
            case Drag::TrackOpen:
                if (inward > 300 || reveal_ > 0.3f || now_ - startT_ < 0.25) AnimateReveal(1, now_);
                else Close(now_);
                break;
            case Drag::Panel:
                if (inward < -500 || (inward < 300 && reveal_ < 0.7f)) Close(now_);
                else AnimateReveal(1, now_);
                break;
            case Drag::Brightness:
            case Drag::Volume:
                SetSlider(drag_ == Drag::Brightness ? kBrightness : kVolume, lx, true);
                break;
            case Drag::Slider:
                SetSlider(dragSlider_, lx, true);
                break;
            case Drag::Pending:
                if (outside_) {
                    Close(now_);
                } else {
                    int id = HitTest(lx, ly);
                    if (id != kNone && id == pressed_) {
                        // Split tiles: the icon switches, the rest opens the details.
                        Activate(AnimId(id), now_);
                    }
                }
                break;
            case Drag::None:
                break;
        }
        drag_ = Drag::None;
        pressed_ = kNone;
    }
    wasDown_ = t.down;
}

// ------------------------------------------------------------ actions

void Ui::Activate(int id, double now) {
    DamageAll();
    lastRefresh_ = now - kRefreshEvery + 0.3;  // show the real result soon
    if (id != kReboot && id != kPower && id != kBoost) armed_ = kNone;
    switch (id) {
        case kTemp:
            CycleSensor(1);
            return;
        case kPrev:
        case kNext:
            sys_.StepTrack(st_, id == kNext ? 1 : -1);
            musicDirty_ = true;
            return;
        case kPlay:
            st_.musicOn = !st_.musicOn;
            musicDirty_ = true;
            return;
        case kRepeat:
            st_.repeat = (st_.repeat + 1) % 3;
            musicDirty_ = true;
            return;
        case kShuffle:
            st_.shuffle = !st_.shuffle;
            musicDirty_ = true;
            return;
        case kVolume:      // A on a slider: back to the menu's default, like the HOME panel
            if (st_.volReady) sys_.SetVolume(st_, std::min(1.f, 8.f / float(std::max(1, st_.volSteps))));
            return;
        case kMusicVol: st_.musicVol = 40; musicDirty_ = true; return;
        case kSfxVol: st_.sfxVol = 60; musicDirty_ = true; return;
        case kBt:
            if (st_.btReady) {
                if (st_.radioOn && st_.docked) return;   // would cut off wireless controllers
                bool on = !st_.radioOn;
                sys_.SetBluetooth(st_, on);
                Keep(holdBt_, on, 4);
            }
            return;
        case kSleep:
            request_ = Request::Sleep;
            Close(now);
            return;
        case kHeadphones:
        case kHpToggle:
            if (st_.btReady) {
                bool on = !(st_.hpConnected || st_.hpConnecting);
                sys_.SetHeadphones(st_, on);
                Keep(holdHp_, on, on ? 15 : 6);
            }
            return;
        case kWifi:
        case kWifiToggle:
            if (st_.wifiReady) {
                bool on = !st_.wifiOn;
                sys_.SetWifi(st_, on);
                Keep(holdWifi_, on, 5);
            }
            return;
        case kAirplane: {   // like the HOME panel: on = Wi-Fi and Bluetooth both off
            bool on = !(!st_.wifiOn && !st_.radioOn);
            if (on && st_.docked) return;
            if (st_.wifiReady) { sys_.SetWifi(st_, !on); Keep(holdWifi_, !on, 5); }
            if (st_.btReady) { sys_.SetBluetooth(st_, !on); Keep(holdBt_, !on, 4); }
            return;
        }
        case kBoost:
            if (armed_ == kBoost) {
                request_ = Request::Hekate;
                armed_ = kNone;
                Close(now);
            } else {
                armed_ = kBoost;
                armedAt_ = now;
            }
            DamageItem(kBoost);
            break;
        case kCharge:
            if (st_.chargeCtlReady) {
                bool on = !st_.chargingEnabled;
                sys_.SetChargingEnabled(st_, on);
                Keep(holdCharge_, on, 3);
            }
            return;
        case kOverlays:
            SetPage(Page::Overlays);
            return;
        case kReboot:
        case kPower:
            if (armed_ == id) {
                request_ = id == kReboot ? Request::Reboot : Request::PowerOff;
                armed_ = kNone;
                Close(now);
            } else {
                armed_ = id;
                armedAt_ = now;
            }
            return;
        case kBack:
            SetPage(Page::Main);
            return;
        default:
            break;
    }
    if (id >= kOverlay0) {
        size_t i = size_t(id - kOverlay0);
        if (i < st_.overlays.size()) {
            launch_ = st_.overlays[i];
            request_ = Request::Launch;
            Close(now);
        }
    } else if (id >= kDevice0) {
        size_t i = size_t(id - kDevice0);
        if (i < st_.paired.size()) {
            sys_.ToggleDevice(st_, st_.paired[i]);
            holdHp_.active = false;
        }
    }
}

void Ui::Secondary(int id) {
    if (id == kHeadphones) SetPage(Page::Headphones);
    else if (id == kWifi) SetPage(Page::Wifi);
    else if (id == kOverlays) SetPage(Page::Overlays);
}

void Ui::SetPage(Page p) {
    Page from = page_;
    page_ = p;
    if (p == Page::Headphones) {
        sys_.ListDevices(st_);
        ApplyHolds();
    }
    if (p == Page::Overlays) sys_.ListOverlays(st_);
    Layout();
    if (p == Page::Main) {
        focus_ = from == Page::Overlays ? kOverlays : (from == Page::Wifi ? kWifi : kHeadphones);
    } else {
        focus_ = items_.size() > 1 ? items_[1].id : kBack;
    }
    pressed_ = kNone;
    rippleId_ = kNone;
    armed_ = kNone;
    DamageAll();
}

void Ui::MoveFocus(uint64_t d) {
    const Item* cur = Find(focus_);
    if (!cur) {
        for (const Item& it : items_)
            if (Focusable(it.id)) {
                focus_ = it.id;
                break;
            }
        return;
    }
    float cx = cur->x + cur->w / 2, cy = cur->y + cur->h / 2;
    float best = 1e9f;
    int bestId = kNone;
    for (const Item& it : items_) {
        if (it.id == cur->id || !Focusable(it.id)) continue;
        float dx = it.x + it.w / 2 - cx, dy = it.y + it.h / 2 - cy;
        float primary, cross;
        if (d & key::AnyUp) { primary = -dy; cross = std::fabs(dx); }
        else if (d & key::AnyDown) { primary = dy; cross = std::fabs(dx); }
        else if (d & key::AnyLeft) { primary = -dx; cross = std::fabs(dy); }
        else { primary = dx; cross = std::fabs(dy); }
        if (primary <= 1) continue;
        float score = primary + cross * 2;
        if (score < best) { best = score; bestId = it.id; }
    }
    if (bestId != kNone) focus_ = bestId;
}

// ------------------------------------------------------------ layout

void Ui::Layout() {
    items_.clear();
    switch (page_) {
        case Page::Main: {
            items_.push_back({kTemp, kX0, kStatusY, kCW2, kStatusH});
            const float bs = 40, gap = (kCW2 - 32 - 5 * bs) / 4, by = kMusicY + 93 - bs / 2;
            const int music[5] = {kPrev, kPlay, kNext, kRepeat, kShuffle};
            for (int i = 0; i < 5; i++) items_.push_back({music[i], kX0 + 16 + i * (bs + gap), by, bs, bs});
            const int sliders[4] = {kVolume, kMusicVol, kSfxVol, kBrightness};
            for (int i = 0; i < 4; i++) items_.push_back({sliders[i], kX0, kSliderY + i * kSliderStep, kCW2, kSliderH});
            const int rows[3] = {kAirplane, kWifi, kBt};
            for (int i = 0; i < 3; i++) items_.push_back({rows[i], kX0, kToggleY + i * kToggleStep, kCW2, kToggleH});
            const int btns[4] = {kSleep, kReboot, kPower, kBoost};
            const float bw = (kCW2 - 3 * 10) / 4;
            for (int i = 0; i < 4; i++) items_.push_back({btns[i], kX0 + i * (bw + 10), kBtnY, bw, kBtnH});
            break;
        }
        case Page::Headphones: {
            items_.push_back({kBack, 12, 14, 48, 48});
            items_.push_back({kHpToggle, kPad, 80, kCW, 72});
            int n = std::min<int>(int(st_.paired.size()), kMaxRows - 1);
            for (int i = 0; i < n; i++) items_.push_back({kDevice0 + i, kPad, 196 + i * kRowStep, kCW, kRowH});
            break;
        }
        case Page::Wifi:
            items_.push_back({kBack, 12, 14, 48, 48});
            items_.push_back({kWifiToggle, kPad, 80, kCW, 72});
            break;
        case Page::Overlays: {
            items_.push_back({kBack, 12, 14, 48, 48});
            int n = std::min<int>(int(st_.overlays.size()), kMaxRows + 1);
            for (int i = 0; i < n; i++) items_.push_back({kOverlay0 + i, kPad, 84 + i * kRowStep, kCW, kRowH});
            break;
        }
    }
}

int Ui::HitTest(float lx, float ly) const {
    for (const Item& it : items_)
        if (it.id >= kPrev && it.id <= kShuffle && lx >= it.x - 14 && lx < it.x + it.w + 14 && ly >= it.y - 8 &&
            ly < it.y + it.h + 8)
            return it.id;
    for (const Item& it : items_)
        if (lx >= it.x && lx < it.x + it.w && ly >= it.y && ly < it.y + it.h) return it.id;
    return kNone;
}

const Ui::Item* Ui::Find(int id) const {
    for (const Item& it : items_)
        if (it.id == id) return &it;
    return nullptr;
}

bool Ui::Focusable(int id) const { return id != kHpIcon && id != kWifiIcon; }

int Ui::AnimId(int id) const {
    if (id == kHpIcon) return kHeadphones;
    if (id == kWifiIcon) return kWifi;
    return id;
}

bool Ui::TargetOn(int id) const {
    switch (id) {
        case kHeadphones: return st_.btReady && (st_.hpConnected || st_.hpConnecting);
        case kHpToggle: return st_.hpConnected || st_.hpConnecting;
        case kWifi: return st_.wifiReady && st_.wifiOn;
        case kWifiToggle: return st_.wifiOn;
        case kAirplane: return page_ == Page::Main ? (!st_.wifiOn && !st_.radioOn) : (st_.airplane && !st_.docked);
        case kBt: return st_.radioOn;
        case kSleep: return false;
        case kTemp: return false;
        case kBoost: return armed_ == kBoost;
        case kCharge: return st_.chargeCtlReady && !st_.chargingEnabled;
        case kReboot:
        case kPower: return armed_ == id;
        default: break;
    }
    if (id >= kDevice0 && id < kOverlay0) {
        size_t i = size_t(id - kDevice0);
        return i < st_.paired.size() && st_.paired[i].connected;
    }
    return false;
}

float Ui::On(int id) const {
    auto it = anims_.find(AnimId(id));
    return it == anims_.end() ? (TargetOn(AnimId(id)) ? 1.f : 0.f) : it->second.on.x;
}

float Ui::Press(int id) const {
    auto it = anims_.find(AnimId(id));
    return it == anims_.end() ? 0.f : it->second.press.x;
}

void Ui::StepAnims(float dt) {
    bool active = false;
    int pressedAnim = drag_ == Drag::Pending ? AnimId(pressed_) : kNone;
    for (const Item& it : items_) {
        if (it.id == kHpIcon || it.id == kWifiIcon || IsSlider(it.id)) continue;
        bool on = TargetOn(it.id);
        auto [entry, fresh] = anims_.try_emplace(it.id);
        Anim& a = entry->second;
        if (fresh) a.on.x = a.on.target = on ? 1.f : 0.f;
        a.on.target = on ? 1.f : 0.f;
        a.press.target = pressedAnim == it.id ? 1.f : 0.f;
        if (a.on.Settled() && a.press.Settled() && a.on.x == a.on.target && a.press.x == a.press.target) continue;
        // Toggles morph with a little overshoot; a released press bounces back past rest.
        a.on.Step(dt, 320, 24);
        a.press.Step(dt, 900, 22);
        DamageItem(it.id);
        active = true;
    }
    if (rippleId_ != kNone) {
        bool held = pressed_ == rippleId_ && drag_ == Drag::Pending;
        rippleT_ = std::min(1.f, rippleT_ + dt / 0.4f);
        rippleA_ = held ? std::min(1.f, rippleA_ + dt / 0.06f) : rippleA_ - dt / 0.3f;
        DamageItem(rippleId_);
        if (!held && rippleA_ <= 0) rippleId_ = kNone;
        active = true;
    }
    animsActive_ = active;
}

Ui::Geo Ui::GeoOf(const Item& it) const {
    if (it.id == kHpIcon || it.id == kWifiIcon) {
        const Item* tile = Find(AnimId(it.id));
        Geo t = tile ? GeoOf(*tile) : Geo{it.x, it.y, it.w, it.h, 0};
        float on = On(it.id);
        return {t.x + kIconInset, t.y + (t.h - kIconBox) / 2, kIconBox, kIconBox,
                std::max(6.f, Lerp(kIconBox / 2, 14, on))};
    }
    Geo g{it.x, it.y, it.w, it.h, 0};
    float on = On(it.id);
    if (page_ == Page::Main) {
        if (it.id == kReboot || it.id == kPower || it.id == kBoost || it.id == kSleep) g.r = 16;
        else if (it.id == kTemp) g.r = 14;
        else if (it.id >= kPrev && it.id <= kShuffle) g.r = it.w / 2;
        else if (IsSlider(it.id)) g.r = 14;
        else g.r = 12;
        return g;
    }
    if (IsTile(it.id)) g.r = Lerp(kTileH / 2, 20, on);
    else if (it.id == kReboot || it.id == kPower) g.r = Lerp(kPowerH / 2, 14, on);
    else if (it.id == kHpToggle || it.id == kWifiToggle) g.r = Lerp(36, 22, on);
    else if (it.id == kBack) g.r = it.w / 2;
    else if (it.id == kBrightness || it.id == kVolume) g.r = it.h / 2;
    else g.r = Lerp(kRowH / 2, 16, on);
    g.r = std::max(6.f, g.r);
    if (it.partner != kNone) {
        int l = it.left ? it.id : it.partner, r = it.left ? it.partner : it.id;
        float d = kBounce * (Press(l) - Press(r));
        if (it.left) g.w += d;
        else {
            g.x += d;
            g.w -= d;
        }
    }
    return g;
}

// ------------------------------------------------------------ drawing

void Ui::DamageAll() {
    dmgX0_ = 0;
    dmgY0_ = 0;
    dmgX1_ = kLayerW;
    dmgY1_ = kLayerH;
}

void Ui::Damage(float x, float y, float w, float h) {
    // Panel coordinates in, layer pixels kept.
    float x0 = kO + x, y0 = kOY + y, x1 = x0 + w, y1 = y0 + h;
    if (dmgX0_ >= dmgX1_) {
        dmgX0_ = x0; dmgY0_ = y0; dmgX1_ = x1; dmgY1_ = y1;
        return;
    }
    dmgX0_ = std::min(dmgX0_, x0);
    dmgY0_ = std::min(dmgY0_, y0);
    dmgX1_ = std::max(dmgX1_, x1);
    dmgY1_ = std::max(dmgY1_, y1);
}

void Ui::DamageItem(int id) {
    const Item* it = Find(id);
    if (!it) return;
    float x0 = it->x, x1 = it->x + it->w;
    if (it->partner != kNone) {
        if (const Item* p = Find(it->partner)) {
            x0 = std::min(x0, p->x);
            x1 = std::max(x1, p->x + p->w);
        }
    }
    // Room for the bounce and the focus ring.
    Damage(x0 - kBounce - 8, it->y - 8, x1 - x0 + 2 * kBounce + 16, it->h + 16);
}

bool Ui::NeedsPresent() const {
    if (!visible_) return shownVisible_;
    return dmgX0_ < dmgX1_ || !shownVisible_ || reveal_ != shownReveal_;
}

void Ui::Present(Canvas& screen) {
    if (!visible_ || reveal_ <= 0.001f) {
        screen.Clear();
    } else {
        if (dmgX0_ < dmgX1_) Render();
        screen.Blit(buf_.data(), int(std::lround(PanelX() - kO)));
    }
    shownVisible_ = visible_;
    shownReveal_ = reveal_;
}

void Ui::Render() {
    int x0 = int(std::floor(dmgX0_)), y0 = int(std::floor(dmgY0_));
    int x1 = int(std::ceil(dmgX1_)), y1 = int(std::ceil(dmgY1_));
    dmgX0_ = dmgX1_ = dmgY0_ = dmgY1_ = 0;
    cv_.SetClip(x0, y0, x1 - x0, y1 - y0);
    cv_.Clear();
    cv_.FillRoundRect(kO, kOY, kPW, kPH, 30, kPanel);
    cv_.StrokeRoundRect(kO, kOY, kPW, kPH, 30, 1.5f, kBorder);
    switch (page_) {
        case Page::Main:
            DrawMain();
            if (focusVisible_ && ringHave_)   // the gliding ring, over everything on the page
                cv_.StrokeRoundRect(kO + ring_[0] - 4, kOY + ring_[1] - 4, ring_[2] + 8, ring_[3] + 8, ring_[4] + 4, 3, kFocus);
            break;
        case Page::Headphones: DrawHeadphones(); break;
        case Page::Wifi: DrawWifi(); break;
        case Page::Overlays: DrawOverlays(); break;
    }
    cv_.ResetClip();
}

void Ui::DrawRipple(int id, float x, float y, float w, float h, float r) {
    if (rippleId_ != id || rippleA_ <= 0) return;
    float cx = kO + rippleX_, cy = kOY + rippleY_;
    float far = 0;
    for (float px : {x, x + w})
        for (float py : {y, y + h}) far = std::max(far, std::hypot(px - cx, py - cy));
    float radius = 12 + (far - 12) * EaseOut(rippleT_);
    cv_.FillCircleInRoundRect(cx, cy, radius, x, y, w, h, r, Fade(kRipple, rippleA_));
}

void Ui::DrawFocus(int id, const Geo& g) {
    if (!focusVisible_ || focus_ != id) return;
    if (page_ != Page::Main) {   // sub-pages: drawn in place
        cv_.StrokeRoundRect(kO + g.x - 4, kOY + g.y - 4, g.w + 8, g.h + 8, g.r + 4, 3, kFocus);
        return;
    }
    ringTo_[0] = g.x; ringTo_[1] = g.y; ringTo_[2] = g.w; ringTo_[3] = g.h; ringTo_[4] = g.r;
    if (!ringHave_ || ringSnap_) { for (int k = 0; k < 5; k++) ring_[k] = ringTo_[k]; ringSnap_ = false; }
    ringHave_ = true;
}

void Ui::DrawBattery(float right, float baseline) {
    float bw = 30, bh = 15, x = right - bw - 3, y = baseline - 13;
    bool low = st_.battery <= 15 && !st_.charging;
    Color c = low ? kWarn : kOnSurface;
    cv_.StrokeRoundRect(x, y, bw, bh, 4.5f, 1.6f, Fade(c, 0.9f));
    cv_.FillRoundRect(x + bw + 1, y + 4.5f, 2.5f, 6, 1.2f, Fade(c, 0.9f));
    float fill = (bw - 5) * std::clamp(st_.battery, 0, 100) / 100.f;
    if (fill > 0.5f) cv_.FillRoundRect(x + 2.5f, y + 2.5f, fill, bh - 5, 2, c);
    char pct[8];
    snprintf(pct, sizeof pct, "%d%%", st_.battery);
    float tw = cv_.Measure(pct, Font::Medium, 17);
    float tx = x - 8 - tw;
    cv_.Text(tx, baseline, pct, Font::Medium, 17, kOnSurface);
    if (st_.charging) cv_.Icon(icon::Bolt, tx - 11, baseline - 6, 18, kDanger);
}

void Ui::DrawKeyHint(float& x, float baseline, const char* k, const char* label) {
    cv_.FillCircle(x + 10, baseline - 5, 10, kKeyCap);
    float kw = cv_.Measure(k, Font::Medium, 12);
    cv_.Text(x + 10 - kw / 2, baseline - 1, k, Font::Medium, 12, kOnSurface);
    x += 25;
    x += cv_.Text(x, baseline, label, Font::Regular, 14, kMuted) + 16;
}

void Ui::DrawTile(const Item& it, uint32_t ic, const char* title, const std::string& sub, bool enabled, bool split) {
    float t = enabled ? Clamp01(On(it.id)) : 0;
    Color bg = enabled ? Mix(kSurface, kPrimary, t) : kSurfaceLow;
    Color fg = enabled ? Mix(kOnSurface, kOnPrimary, t) : Fade(kOnSurface, 0.4f);
    Color sc = enabled ? Mix(kMuted, kOnPrimaryMuted, t) : Fade(kMuted, 0.6f);
    Geo g = GeoOf(it);
    float x = kO + g.x, y = kOY + g.y;
    cv_.FillRoundRect(x, y, g.w, g.h, g.r, bg);
    DrawRipple(it.id, x, y, g.w, g.h, g.r);
    float iconX = x + kIconInset + kIconBox / 2, iconY = y + g.h / 2;
    if (split) {
        const Item* half = Find(it.id == kHeadphones ? kHpIcon : kWifiIcon);
        Geo b = half ? GeoOf(*half) : Geo{g.x + kIconInset, g.y + 12, kIconBox, kIconBox, kIconBox / 2};
        float bx = kO + b.x, by = kOY + b.y;
        cv_.FillRoundRect(bx, by, b.w, b.h, b.r, enabled ? Mix(kSurfaceHigh, kPrimaryHigh, t) : kSurface);
        if (half) DrawRipple(half->id, bx, by, b.w, b.h, b.r);
        cv_.Icon(ic, iconX, iconY, 26, enabled ? Mix(kOnSurface, kOnPrimaryHigh, t) : fg);
    } else {
        iconX = x + 30;  // no container: icon and text sit closer, long titles fit
        cv_.Icon(ic, iconX, iconY, 26, fg);
    }
    bool chevron = split || it.id == kOverlays;
    float tx = split ? kTextX : 54;
    float textX = x + tx, maxW = g.w - tx - (chevron ? 26 : 12);
    cv_.Text(textX, y + 31, cv_.Fit(title, Font::Medium, 16, maxW), Font::Medium, 16, fg);
    cv_.Text(textX, y + 52, cv_.Fit(sub, Font::Regular, 14, maxW), Font::Regular, 14, sc);
    if (chevron) cv_.Icon(icon::Chevron, x + g.w - 20, y + g.h / 2, 22, Fade(fg, 0.8f));
    DrawFocus(it.id, g);
}

// HOME-panel look, drawn smoother. Everything sits on its visible middle:
// text by the middle of its capitals / digits, icons by their centre.
void Ui::Arc(float cx, float cy, float r, float a0, float a1, float w, Color c) {
    int n = std::max(8, int(std::fabs(a1 - a0) / 8.0f));
    float lx = cx + r * std::cos(a0 * 0.0174533f), ly = cy + r * std::sin(a0 * 0.0174533f);
    for (int k = 1; k <= n; k++) {
        float a = (a0 + (a1 - a0) * k / n) * 0.0174533f;
        float nx = cx + r * std::cos(a), ny = cy + r * std::sin(a);
        cv_.Line(lx, ly, nx, ny, w, c);
        lx = nx;
        ly = ny;
    }
}

void Ui::Crescent(float cx, float cy, float r, Color c) {
    const float d = 0.55f * r;
    const float ri = std::sqrt((0.342f * r - d) * (0.342f * r - d) + (0.940f * r) * (0.940f * r));
    const float shift = 0.18f * r;
    const int n = 28;
    float px0 = 0, py0 = 0, qx0 = 0, qy0 = 0;
    for (int k = 0; k <= n; k++) {
        float t = float(k) / n;
        float ao = (70.0f + 220.0f * t) * 0.0174533f, ai = (102.5f + 155.0f * t) * 0.0174533f;
        float px = cx + shift + std::cos(ao) * r, py = cy - std::sin(ao) * r;
        float qx = cx + shift + d + std::cos(ai) * ri, qy = cy - std::sin(ai) * ri;
        if (k) {
            cv_.FillTriangle(px0, py0, px, py, qx0, qy0, c);
            cv_.FillTriangle(px, py, qx, qy, qx0, qy0, c);
        }
        px0 = px; py0 = py; qx0 = qx; qy0 = qy;
    }
}

void Ui::DrawSlider(const Item& it, const char* label, float value, bool enabled) {
    Geo g = GeoOf(it);
    float x = kO + g.x, y = kOY + g.y, lcy = y + 13, tcy = y + 29.5f;
    bool dragging = drag_ == Drag::Slider && dragSlider_ == it.id;
    cv_.FillRoundRect(x, y, g.w, g.h, g.r, dragging ? kSurfacePressed : kSurfaceLow);
    Color fg = enabled ? kOnSurface : Fade(kOnSurface, 0.4f);
    cv_.TextMid(x + 16, lcy, label, Font::Regular, 18, fg);
    char pct[8];
    if (value < 0) snprintf(pct, sizeof pct, "--");
    else snprintf(pct, sizeof pct, "%d%%", int(std::lround(Clamp01(value) * 100)));
    float pw = cv_.Measure(pct, Font::Regular, 18);
    cv_.TextMid(x + g.w - 16 - pw, lcy, pct, Font::Regular, 18, kMuted);
    if (focusVisible_ && focus_ == it.id && (it.id == kVolume || it.id == kMusicVol || it.id == kSfxVol)) {
        const char* rs = "A: Reset";
        cv_.TextMid(x + g.w - 16 - pw - 12 - cv_.Measure(rs, Font::Regular, 18), lcy, rs, Font::Regular, 18, kMuted);
    }
    float tx = x + kSliderInset, tw = g.w - 2 * kSliderInset;
    cv_.FillRoundRect(tx, tcy - 2, tw, 4, 2, kSurfaceHigh);
    float v = Clamp01(value < 0 ? 0 : value);
    float kx = tx + tw * v;
    if (v > 0) cv_.FillRoundRect(tx, tcy - 2, std::max(4.f, kx - tx), 4, 2, enabled ? kPrimary : Fade(kPrimary, 0.4f));
    cv_.FillCircle(std::clamp(kx, tx + 2, tx + tw - 2), tcy, dragging ? 10.5f : 7.5f,
                   enabled ? kPrimaryHigh : Fade(kPrimaryHigh, 0.5f));
    DrawFocus(it.id, g);
}

void Ui::DrawSwitchRow(const Item& it, const char* label, bool enabled) {
    Geo g = GeoOf(it);
    float x = kO + g.x, y = kOY + g.y, cy = y + g.h / 2;
    float p = Clamp01(Press(it.id));
    cv_.FillRoundRect(x, y, g.w, g.h, g.r, Mix(kSurfaceLow, kSurfacePressed, p));
    DrawRipple(it.id, x, y, g.w, g.h, g.r);
    Color fg = enabled ? kOnSurface : Fade(kOnSurface, 0.4f);
    cv_.TextMid(x + 16, cy, label, Font::Regular, 24, fg);
    float t = Clamp01(On(it.id)), tk = On(it.id);
    float sw = 46, sh = 26, sx = x + g.w - 14 - sw, sy = cy - sh / 2;
    cv_.FillRoundRect(sx, sy, sw, sh, sh / 2, Mix(kSurfaceHigh, kPrimaryHigh, t));
    float kr = (sh - 8) / 2;
    cv_.FillCircle(sx + 4 + kr + tk * (sw - sh), cy, kr, Mix(Hex(0x8A8A8A), kOnPrimaryHigh, t));
    DrawFocus(it.id, g);
}

void Ui::DrawPowerButton(const Item& it, const char* label) {
    float t = Clamp01(On(it.id)), p = Clamp01(Press(it.id));
    Geo g = GeoOf(it);
    float x = kO + g.x, y = kOY + g.y;
    Color bg = Mix(Mix(kSurfaceLow, kSurfacePressed, p), kDanger, t);
    cv_.FillRoundRect(x, y, g.w, g.h, g.r, bg);
    DrawRipple(it.id, x, y, g.w, g.h, g.r);
    Color fg = Mix(kOnSurface, kOnDanger, t);
    float cx = x + g.w / 2, cy = y + 28, lcy = y + 55;
    switch (it.id) {
        case kSleep:    // a moon: a disc with a second one cut out of its top right
            cv_.FillCircle(cx - 1, cy, 9.5f, fg);
            cv_.FillCircle(cx + 3.5f, cy - 4, 8.2f, bg);
            break;
        case kReboot: { // a circle open at the top right, its arrow following the arc clockwise
            const float r = 8.5f, end = 255.0f;
            Arc(cx, cy, r, -40, end, 2.4f, fg);
            float a = end * 0.0174533f;
            float ex = cx + r * std::cos(a), ey = cy + r * std::sin(a);
            float tx = -std::sin(a), ty = std::cos(a);      // direction of travel
            float nx = -ty, ny = tx;
            cv_.FillTriangle(ex + tx * 6, ey + ty * 6, ex - tx * 1.5f + nx * 4.5f, ey - ty * 1.5f + ny * 4.5f,
                             ex - tx * 1.5f - nx * 4.5f, ey - ty * 1.5f - ny * 4.5f, fg);
            break;
        }
        case kPower:
            Arc(cx, cy + 0.8f, 9, -50, 230, 2.4f, fg);
            cv_.Line(cx, cy - 10.5f, cx, cy - 1.5f, 2.4f, fg);
            break;
        case kBoost:    // Hekate: a framed square with a bar across
            cv_.FillRoundRect(cx - 9, cy - 9, 18, 18, 4.5f, fg);
            cv_.FillRoundRect(cx - 6.6f, cy - 6.6f, 13.2f, 13.2f, 2.6f, bg);
            cv_.FillRoundRect(cx - 6.6f, cy - 1.1f, 13.2f, 2.2f, 1.1f, fg);
            break;
        default: break;
    }
    std::string l = cv_.Fit(label, Font::Regular, 18, g.w - 8);
    cv_.TextMid(cx - cv_.Measure(l, Font::Regular, 18) / 2, lcy, l, Font::Regular, 18, fg);
    DrawFocus(it.id, g);
}

static std::string MinSec(double s) {
    if (s < 0) s = 0;
    int t = int(s);
    char b[16];
    snprintf(b, sizeof b, "%d:%02d", t / 60, t % 60);
    return b;
}

void Ui::DrawMusicCard() {
    const float x0 = kO + kX0, y = kOY + kMusicY, cw = kCW2;
    cv_.FillRoundRect(x0, y, cw, kMusicH, 18, kSurfaceLow);
    cv_.TextMid(x0 + 16, y + 22, "System Music", Font::Regular, 18, kMuted);
    std::string name = st_.musicReady && !st_.track.empty() ? st_.track : "No music in sdmc:/slaunch/music";
    cv_.TextMid(x0 + 16, y + 49, cv_.Fit(name, Font::Regular, 24, cw - 32), Font::Regular, 24, kOnSurface);
    for (const Item& it : items_) {
        if (it.id < kPrev || it.id > kShuffle) continue;
        Geo g = GeoOf(it);
        float bx = kO + g.x, by = kOY + g.y, p = Clamp01(Press(it.id)), grow = 3 * p;
        bool main = it.id == kPlay;
        Color bg = main ? Mix(kPrimaryHigh, Hex(0xC8C8C8), p) : Mix(kSurfaceHigh, Hex(0x464646), p);
        float cx = bx + g.w / 2, cy = by + g.h / 2;
        cv_.FillCircle(cx, cy, g.w / 2 + grow, bg);
        Color ic = main ? kOnPrimaryHigh : kOnSurface;
        switch (it.id) {
            case kPrev:
                cv_.FillRoundRect(cx - 7.5f, cy - 7, 2.6f, 14, 1.3f, ic);
                cv_.FillTriangle(cx + 7.5f, cy - 7, cx + 7.5f, cy + 7, cx - 4, cy, ic);
                break;
            case kNext:
                cv_.FillRoundRect(cx + 4.9f, cy - 7, 2.6f, 14, 1.3f, ic);
                cv_.FillTriangle(cx - 7.5f, cy - 7, cx - 7.5f, cy + 7, cx + 4, cy, ic);
                break;
            case kPlay:
                if (st_.musicOn) {
                    cv_.FillRoundRect(cx - 6, cy - 7.5f, 4.5f, 15, 1.6f, ic);
                    cv_.FillRoundRect(cx + 1.5f, cy - 7.5f, 4.5f, 15, 1.6f, ic);
                } else {
                    cv_.FillTriangle(cx - 4, cy - 8.5f, cx - 4, cy + 8.5f, cx + 8.5f, cy, ic);
                }
                break;
            case kRepeat: {
                bool off = st_.repeat == 0;
                Color c = off ? kMuted : ic;
                float w = 2.0f;
                cv_.Line(cx - 4, cy - 5, cx + 6, cy - 5, w, c);
                Arc(cx - 4, cy - 1, 4, 180, 270, w, c);
                cv_.Line(cx - 8, cy - 1, cx - 8, cy + 0.5f, w, c);
                cv_.FillTriangle(cx + 9.5f, cy - 5, cx + 5.5f, cy - 8.5f, cx + 5.5f, cy - 1.5f, c);
                cv_.Line(cx + 4, cy + 5, cx - 6, cy + 5, w, c);
                Arc(cx + 4, cy + 1, 4, 0, 90, w, c);
                cv_.Line(cx + 8, cy + 1, cx + 8, cy - 0.5f, w, c);
                cv_.FillTriangle(cx - 9.5f, cy + 5, cx - 5.5f, cy + 1.5f, cx - 5.5f, cy + 8.5f, c);
                if (!off) cv_.FillCircle(cx, cy + 12.5f, 1.8f, c);
                if (st_.repeat == 2) {
                    cv_.Line(cx + 0.5f, cy - 2.5f, cx + 0.5f, cy + 2.5f, 1.6f, c);
                    cv_.Line(cx - 1.3f, cy - 1.2f, cx + 0.5f, cy - 2.5f, 1.4f, c);
                }
                break;
            }
            case kShuffle: {
                Color c = st_.shuffle ? ic : kMuted;
                float w = 2.0f;
                cv_.Line(cx - 9, cy - 5, cx - 4, cy - 5, w, c);
                cv_.Line(cx - 4, cy - 5, cx + 3, cy + 5, w, c);
                cv_.Line(cx + 3, cy + 5, cx + 5.5f, cy + 5, w, c);
                cv_.FillTriangle(cx + 9.5f, cy + 5, cx + 5.5f, cy + 1.5f, cx + 5.5f, cy + 8.5f, c);
                cv_.Line(cx - 9, cy + 5, cx - 4, cy + 5, w, c);
                cv_.Line(cx - 4, cy + 5, cx + 3, cy - 5, w, c);
                cv_.Line(cx + 3, cy - 5, cx + 5.5f, cy - 5, w, c);
                cv_.FillTriangle(cx + 9.5f, cy - 5, cx + 5.5f, cy - 8.5f, cx + 5.5f, cy - 1.5f, c);
                if (st_.shuffle) cv_.FillCircle(cx, cy + 12.5f, 1.8f, c);
                break;
            }
            default: break;
        }
        DrawFocus(it.id, g);
    }
    // Progress: times and bar on one midline.
    float pcy = y + 133;
    std::string l = MinSec(st_.musicPos), r = st_.musicDur > 0 ? MinSec(st_.musicDur) : "--:--";
    float lw = cv_.TextMid(x0 + 16, pcy, l, Font::Regular, 16, kMuted);
    float rw = cv_.Measure(r, Font::Regular, 16);
    cv_.TextMid(x0 + cw - 16 - rw, pcy, r, Font::Regular, 16, kMuted);
    float bx = x0 + 16 + lw + 10, bw = cw - 32 - lw - rw - 20;
    cv_.FillRoundRect(bx, pcy - 2, bw, 4, 2, kSurfaceHigh);
    if (st_.musicDur > 0)
        cv_.FillRoundRect(bx, pcy - 2, std::max(4.f, float(bw * std::min(1.0, st_.musicPos / st_.musicDur))), 4, 2,
                          kPrimary);
}

void Ui::DrawToggleCard(const Item& it, uint32_t ic, const char* title, const std::string& sub, bool enabled) {
    float t = enabled ? Clamp01(On(it.id)) : 0, tk = enabled ? On(it.id) : 0;
    Geo g = GeoOf(it);
    float x = kO + g.x, y = kOY + g.y;
    cv_.FillRoundRect(x, y, g.w, g.h, g.r, enabled ? Mix(kSurface, kPrimary, t) : kSurfaceLow);
    DrawRipple(it.id, x, y, g.w, g.h, g.r);
    Color fg = enabled ? Mix(kOnSurface, kOnPrimary, t) : Fade(kOnSurface, 0.4f);
    cv_.Icon(ic, x + 34, y + g.h / 2, 28, fg);
    cv_.Text(x + 62, y + 31, title, Font::Medium, 18, fg);
    cv_.Text(x + 62, y + 53, cv_.Fit(sub, Font::Regular, 14, g.w - 140), Font::Regular, 14,
             Mix(kMuted, kOnPrimaryMuted, t));
    // Switch: the knob slides (with the spring's overshoot) and grows when on.
    float sw = 52, sh = 32, sx = x + g.w - sw - 18, sy = y + (g.h - sh) / 2;
    cv_.FillRoundRect(sx, sy, sw, sh, sh / 2, Mix(Hex(0xE3CCC7), kOnPrimary, t));
    float kx = sx + sh / 2 + tk * (sw - sh);
    cv_.FillCircle(kx, sy + sh / 2, 9 + 3 * t, Mix(Hex(0xFFFFFF), kPrimary, t));
    DrawFocus(it.id, g);
}

void Ui::DrawRow(const Item& it, uint32_t ic, const std::string& title, const std::string& sub) {
    float t = Clamp01(On(it.id));
    Color bg = Mix(kSurface, kPrimary, t);
    Color fg = Mix(kOnSurface, kOnPrimary, t);
    Color sc = Mix(kMuted, kOnPrimaryMuted, t);
    Geo g = GeoOf(it);
    float x = kO + g.x, y = kOY + g.y;
    cv_.FillRoundRect(x, y, g.w, g.h, g.r, bg);
    DrawRipple(it.id, x, y, g.w, g.h, g.r);
    cv_.Icon(ic, x + 30, y + g.h / 2, 24, fg);
    float maxW = g.w - 70;
    if (sub.empty()) {
        cv_.Text(x + 56, y + g.h / 2 + 6, cv_.Fit(title, Font::Medium, 16, maxW), Font::Medium, 16, fg);
    } else {
        cv_.Text(x + 56, y + 27, cv_.Fit(title, Font::Medium, 16, maxW), Font::Medium, 16, fg);
        cv_.Text(x + 56, y + 46, cv_.Fit(sub, Font::Regular, 13.5f, maxW), Font::Regular, 13.5f, sc);
    }
    DrawFocus(it.id, g);
}

void Ui::DrawPageHeader(const char* title) {
    if (const Item* b = Find(kBack)) {
        Geo g = GeoOf(*b);
        float x = kO + g.x, y = kOY + g.y;
        cv_.FillRoundRect(x, y, g.w, g.h, g.r, kSurface);
        DrawRipple(kBack, x, y, g.w, g.h, g.r);
        cv_.Icon(icon::Back, x + g.w / 2, y + g.h / 2, 24, kOnSurface);
        DrawFocus(kBack, g);
    }
    cv_.Text(kO + 70, kOY + 46, title, Font::Medium, 22, kOnSurface);
}

void Ui::DrawMain() {
    char buf[96];
    const float x0 = kO + kX0, top = kOY, right = kO + kPW - kX0;

    // Header: title and 12-hour clock on one midline.
    {
        float mid = top + 37;
        cv_.TextMid(x0, mid, "Quick Settings", Font::Medium, 32, kOnSurface);
        int h12 = st_.hour % 12 == 0 ? 12 : st_.hour % 12;
        snprintf(buf, sizeof buf, "%d:%02d %s", h12, st_.minute, st_.hour < 12 ? "AM" : "PM");
        cv_.TextMid(right - cv_.Measure(buf, Font::Regular, 25), mid, buf, Font::Regular, 25, kOnSurface);
    }

    // Status: battery left; the temperature sensor right (left / right or a
    // tap switches sensor).
    if (const Item* it = Find(kTemp)) {
        Geo g = GeoOf(*it);
        float y = kOY + g.y, h = g.h, cy = y + h / 2;
        cv_.FillRoundRect(x0, y, kCW2, h, 14, Mix(kSurfaceLow, kSurfacePressed, Clamp01(Press(kTemp))));
        DrawRipple(kTemp, x0, y, kCW2, h, 14);
        float bw = 32, bh = 17, bx = x0 + 16, by = cy - bh / 2;
        cv_.FillRoundRect(bx, by, bw, bh, 4.5f, kOnSurface);
        cv_.FillRoundRect(bx + 1.8f, by + 1.8f, bw - 3.6f, bh - 3.6f, 3, kSurfaceLow);
        cv_.FillRoundRect(bx + 3.4f, by + 3.4f, std::max(1.5f, (bw - 6.8f) * std::clamp(st_.battery, 0, 100) / 100.f),
                          bh - 6.8f, 1.8f, kOnSurface);
        cv_.FillRoundRect(bx + bw + 1.2f, cy - 3.2f, 2.6f, 6.4f, 1.3f, kOnSurface);
        float tx = bx + bw + 14;
        if (st_.charging) {
            cv_.FillTriangle(tx + 5, cy - 8, tx, cy + 1, tx + 4, cy + 1, kOnSurface);
            cv_.FillTriangle(tx + 3, cy - 1, tx + 7, cy - 1, tx + 2, cy + 8, kOnSurface);
            tx += 12;
        }
        snprintf(buf, sizeof buf, "%d%%", st_.battery);
        cv_.TextMid(tx, cy, buf, Font::Regular, 24, kOnSurface);

        int si = std::clamp(st_.sensor, 0, kSensors - 1), tc = st_.temps[si];
        const char* state = tc < 0 ? "" : (tc < kWarmAt[si] ? T->optimal : (tc < kHotAt[si] ? T->warm : T->hot));
        char tv[24];
        if (tc < 0) snprintf(tv, sizeof tv, "--");
        else snprintf(tv, sizeof tv, "%d°C", tc);
        float rx = right - 16;
        float w = cv_.Measure(state, Font::Regular, 24);
        cv_.TextMid(rx - w, cy, state, Font::Regular, 24, kOnSurface);
        rx -= w + (*state ? 10 : 0);
        w = cv_.Measure(tv, Font::Regular, 24);
        cv_.TextMid(rx - w, cy, tv, Font::Regular, 24, kOnSurface);
        rx -= w + 8;
        w = cv_.Measure(kSensorName[si], Font::Regular, 18);
        cv_.TextMid(rx - w, cy, kSensorName[si], Font::Regular, 18, kMuted);
        rx -= w;
        cv_.FillCircle(rx - 12, cy, 3.5f, kOnSurface);
        DrawFocus(kTemp, g);
    }

    DrawMusicCard();

    for (const Item& it : items_) {
        switch (it.id) {
            case kVolume: DrawSlider(it, "Main Volume", SliderValue(kVolume), st_.volReady); break;
            case kMusicVol: DrawSlider(it, "Music", SliderValue(kMusicVol), true); break;
            case kSfxVol: DrawSlider(it, "Sound Effects", SliderValue(kSfxVol), true); break;
            case kBrightness: DrawSlider(it, "Brightness", SliderValue(kBrightness), st_.lblReady && !st_.docked); break;
            case kAirplane: DrawSwitchRow(it, "Airplane Mode", st_.wifiReady || st_.btReady); break;
            case kWifi: DrawSwitchRow(it, "Wi-Fi", st_.wifiReady); break;
            case kBt: DrawSwitchRow(it, "Bluetooth", st_.btReady); break;
            case kSleep: DrawPowerButton(it, "Sleep"); break;
            case kReboot: DrawPowerButton(it, armed_ == kReboot ? T->again : "Restart"); break;
            case kPower: DrawPowerButton(it, armed_ == kPower ? T->again : "Power Off"); break;
            case kBoost: DrawPowerButton(it, armed_ == kBoost ? T->again : "Hekate"); break;
            default: break;
        }
    }
}

void Ui::DrawHeadphones() {
    DrawPageHeader(T->headphones);
    for (const Item& it : items_) {
        if (it.id == kHpToggle) {
            std::string sub = st_.hpConnecting ? T->connecting
                              : st_.hpConnected ? st_.hpName
                              : (st_.hpName.empty() ? T->off : st_.hpName + " · " + T->off);
            if (!st_.btReady) sub = T->noBt;
            else if (!st_.radioOn && !st_.hpConnecting) sub = T->btOff;
            bool on = st_.hpConnected || st_.hpConnecting;
            DrawToggleCard(it, on ? icon::Headphones : icon::HeadsetOff, T->headphones, sub, st_.btReady);
        } else if (it.id >= kDevice0 && it.id < kOverlay0) {
            const AudioDevice& d = st_.paired[size_t(it.id - kDevice0)];
            bool connecting = st_.hpConnecting && !d.connected && d.name == st_.hpName;
            DrawRow(it, icon::Headphones, d.name, d.connected ? T->connected : (connecting ? T->connecting : ""));
        }
    }
    cv_.Text(kO + kPad + 4, kOY + 184, st_.paired.empty() ? T->noDevices : T->devices, Font::Medium, 14, kMuted);
    if (st_.autoconnect)
        cv_.Text(kO + kPad + 4, kOY + kPH - 26, st_.hpPaused ? T->autoPaused : T->autoOn, Font::Regular, 14, kMuted);
}

void Ui::DrawWifi() {
    DrawPageHeader(T->wifi);
    if (const Item* it = Find(kWifiToggle)) {
        std::string sub = !st_.wifiOn ? T->off : (st_.wifiOnline && !st_.ssid.empty() ? st_.ssid : T->noNetwork);
        DrawToggleCard(*it, st_.wifiOn ? icon::Wifi : icon::WifiOff, T->wifi, sub, st_.wifiReady);
    }
    // Connection details.
    float x = kO + kPad, y = kOY + 168;
    cv_.FillRoundRect(x, y, kCW, 3 * 56 + 8, 24, kSurfaceLow);
    bool online = st_.wifiOn && st_.wifiOnline;
    std::string rows[3][2] = {
        {T->network, online && !st_.ssid.empty() ? st_.ssid : T->notConnected},
        {T->signal, online ? T->signalWords[std::clamp(st_.wifiSignal, 0, 3)] : "—"},
        {T->ip, online && !st_.ip.empty() ? st_.ip : "—"},
    };
    for (int i = 0; i < 3; i++) {
        float ry = y + 4 + i * 56;
        cv_.Text(x + 20, ry + 34, rows[i][0], Font::Regular, 15, kMuted);
        std::string v = cv_.Fit(rows[i][1], Font::Medium, 16, kCW - 170);
        cv_.Text(x + kCW - 20 - cv_.Measure(v, Font::Medium, 16), ry + 34, v, Font::Medium, 16, kOnSurface);
        if (i < 2) cv_.FillRect(x + 20, ry + 56, kCW - 40, 1, Hex(0xEBD3CF));
    }
    if (st_.airplane) {
        // Two lines at most: split at the colon like the sys-clk notice.
        std::string msg = T->airplaneOn;
        size_t colon = msg.find(':');
        float ty = y + 3 * 56 + 40;
        if (colon != std::string::npos) {
            cv_.Text(x + 4, ty, msg.substr(0, colon), Font::Medium, 14, kMuted);
            cv_.Text(x + 4, ty + 20, cv_.Fit(msg.substr(colon + 2), Font::Regular, 14, kCW - 8), Font::Regular, 14,
                     kMuted);
        } else {
            cv_.Text(x + 4, ty, cv_.Fit(msg, Font::Regular, 14, kCW - 8), Font::Regular, 14, kMuted);
        }
    }
}

void Ui::DrawOverlays() {
    DrawPageHeader(T->overlays);
    for (const Item& it : items_) {
        if (it.id < kOverlay0) continue;
        const OverlayEntry& o = st_.overlays[size_t(it.id - kOverlay0)];
        DrawRow(it, icon::Layers, o.name, o.version);
    }
    if (st_.overlays.empty()) cv_.Text(kO + kPad + 4, kOY + 104, T->noOverlays, Font::Regular, 15, kMuted);
}

}  // namespace qs
