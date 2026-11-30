// Weather under the XMB clock: the temperature (Fahrenheit) and a condition
// icon for wherever the console is. The location comes from the public IP
// (ipinfo.io, ip-api.com as a fallback), the weather from open-meteo. Both
// run on a worker thread; the result is cached on the SD so the menu shows the
// last reading at once every time it loads, and refreshed every 15 minutes.
#include <sl/menu/ui/Menu.hpp>
#include <sl/menu/net/Http.hpp>
#include <sl/menu/ui/Locale.hpp>
#include <SDL3_image/SDL_image.h>
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include "Menu_Internal.hpp"
#include <SDL3_ttf/SDL_ttf.h>

namespace sl::menu::ui {

    namespace {
        constexpr const char *kCache    = "sdmc:/slaunch/cache/weather.txt";
        constexpr const char *kLocCache = "sdmc:/slaunch/cache/weather_loc.txt";
        constexpr long kRefreshS = 15 * 60;
        constexpr long kLocMaxS  = 24 * 3600;

        void WxLog(const char *fmt, ...) {
            FILE *f = fopen("sdmc:/slaunch/cache/weather.log", "a");
            if (!f) return;
            const time_t now = time(nullptr);
            fprintf(f, "[%ld] ", (long)now);
            va_list ap; va_start(ap, fmt); vfprintf(f, fmt, ap); va_end(ap);
            fputc('\n', f);
            fclose(f);
        }

        enum Kind { Clear, PartCloud, Cloud, Fog, Drizzle, Rain, Snow, Thunder, Wind };

        bool NumAfter(const std::string &s, const char *key, double &out, size_t from = 0) {
            size_t k = s.find(std::string("\"") + key + "\"", from);
            if (k == std::string::npos) return false;
            k = s.find(':', k);
            if (k == std::string::npos) return false;
            k++;
            while (k < s.size() && (s[k] == ' ' || s[k] == '"')) k++;
            char *end = nullptr;
            out = strtod(s.c_str() + k, &end);
            return end && end != s.c_str() + k;
        }

        bool Locate(double &lat, double &lon) {
            // Cached for a day: the console rarely moves far.
            if (FILE *f = fopen(kLocCache, "r")) {
                long when = 0;
                const int n = fscanf(f, "%ld %lf %lf", &when, &lat, &lon);
                fclose(f);
                if (n == 3 && time(nullptr) - when < kLocMaxS) return true;
            }
            std::string body;
            bool ok = false;
            long http = 0; int cc = 0;
            const bool got = net::Get("https://ipinfo.io/json", body, 10, nullptr, &http, &cc);
            WxLog("ipinfo: ok=%d http=%ld curl=%d len=%d", got, http, cc, (int)body.size());
            if (got) {
                size_t k = body.find("\"loc\"");
                if (k != std::string::npos && (k = body.find('"', body.find(':', k) + 1)) != std::string::npos)
                    ok = sscanf(body.c_str() + k + 1, "%lf,%lf", &lat, &lon) == 2;
            }
            if (!ok) {
                const bool g2 = net::Get("http://ip-api.com/json/?fields=lat,lon", body, 10, nullptr, &http, &cc);
                WxLog("ip-api: ok=%d http=%ld curl=%d len=%d", g2, http, cc, (int)body.size());
                if (g2) ok = NumAfter(body, "lat", lat) && NumAfter(body, "lon", lon);
            }
            WxLog("location: %s", ok ? "found" : "none");
            if (ok) {
                if (FILE *f = fopen(kLocCache, "w")) {
                    fprintf(f, "%ld %.4f %.4f\n", (long)time(nullptr), lat, lon);
                    fclose(f);
                }
            }
            return ok;
        }

        int KindOf(int code, float wind_mph) {
            if (code >= 95) return Thunder;
            if ((code >= 71 && code <= 77) || code == 85 || code == 86) return Snow;
            if ((code >= 61 && code <= 67) || (code >= 80 && code <= 82)) return Rain;
            if (code >= 51 && code <= 57) return Drizzle;
            if (code == 45 || code == 48) return Fog;
            if (wind_mph >= 20.0f) return Wind;
            if (code == 3) return Cloud;
            if (code == 1 || code == 2) return PartCloud;
            return Clear;
        }
    }

    void Menu::WeatherTrampoline(void *self) { static_cast<Menu *>(self)->WeatherWorker(); }

    void Menu::WeatherWorker() {
        net::GlobalInit();
        double lat = 0, lon = 0;
        if (Locate(lat, lon)) {
            char url[320];
            snprintf(url, sizeof(url),
                     "https://api.open-meteo.com/v1/forecast?latitude=%.4f&longitude=%.4f"
                     "&current=temperature_2m,weather_code,is_day,wind_speed_10m"
                     "&temperature_unit=fahrenheit&wind_speed_unit=mph",
                     lat, lon);
            std::string wx;
            long http = 0; int cc = 0;
            const bool got = net::Get(url, wx, 12, nullptr, &http, &cc);
            WxLog("open-meteo: ok=%d http=%ld curl=%d len=%d", got, http, cc, (int)wx.size());
            if (got) {
                size_t cur = wx.find("\"current\"");
                if (cur == std::string::npos) cur = 0;
                // Skip "current_units", which repeats the same keys.
                size_t units = wx.find("\"current_units\"");
                if (units != std::string::npos && units == cur) cur = wx.find("\"current\"", cur + 10);
                if (cur == std::string::npos) cur = 0;
                double t = 0, code = 0, day = 1, wind = 0;
                if (NumAfter(wx, "temperature_2m", t, cur)) {
                    NumAfter(wx, "weather_code", code, cur);
                    NumAfter(wx, "is_day", day, cur);
                    NumAfter(wx, "wind_speed_10m", wind, cur);
                    WxLog("reading: %.1fF code %d day %d wind %.1f", t, (int)code, (int)day, wind);
                    if (FILE *f = fopen(kCache, "w")) {
                        fprintf(f, "%ld %.1f %d %d %.1f\n", (long)time(nullptr), t, (int)code, (int)day, wind);
                        fclose(f);
                    }
                }
            }
        }
        m_wx_done.store(true, std::memory_order_release);
    }

    void Menu::WeatherTick() {
        auto load = [&] {
            if (FILE *f = fopen(kCache, "r")) {
                long when = 0; float t = 0, w = 0; int code = 0, day = 1;
                if (fscanf(f, "%ld %f %d %d %f", &when, &t, &code, &day, &w) == 5) {
                    m_wx_time = when; m_wx_temp = t; m_wx_code = code; m_wx_day = day != 0; m_wx_wind = w;
                    m_wx_valid = true;
                }
                fclose(f);
            }
        };
        if (!m_wx_loaded) { m_wx_loaded = true; load(); }
        if (m_wx_running) {
            if (!m_wx_done.load(std::memory_order_acquire)) return;
            threadWaitForExit(&m_wx_thread);
            threadClose(&m_wx_thread);
            m_wx_running = false;
            const long before = m_wx_time;
            load();
            if (m_wx_time == before) m_wx_retry = armGetSystemTick();   // failed: wait before trying again
            return;
        }
        const long now = (long)time(nullptr);
        if (m_wx_valid && now - m_wx_time < kRefreshS) return;
        if (m_wx_retry && (armGetSystemTick() - m_wx_retry) < armGetSystemTickFreq() * 30) return;
        // Only once the console is actually online: right after boot or wake
        // Wi-Fi takes a few seconds, and a lookup then just fails to resolve.
        static u64 s_net_check = 0;
        if (s_net_check && (armGetSystemTick() - s_net_check) < armGetSystemTickFreq() * 2) return;
        s_net_check = armGetSystemTick();
        {
            NifmInternetConnectionType type;
            u32 strength = 0;
            NifmInternetConnectionStatus status = NifmInternetConnectionStatus_ConnectingUnknown1;
            if (R_SUCCEEDED(nifmGetInternetConnectionStatus(&type, &strength, &status)) &&
                status != NifmInternetConnectionStatus_Connected)
                return;   // (if nifm cannot be asked, just try)
        }
        m_wx_retry = armGetSystemTick();
        m_wx_done.store(false, std::memory_order_release);
        WxLog("fetch start");
        if (R_SUCCEEDED(threadCreate(&m_wx_thread, &Menu::WeatherTrampoline, this, nullptr, 0x80000, 0x3B, -2))) {
            threadStart(&m_wx_thread);
            m_wx_running = true;
        }
    }

    // Line icons in the menu's own colour, sized s (the icon's box).
    void Menu::DrawWeatherIcon(int kind, float cx, float cy, float s, SDL_Color c) {
        auto disc = [&](float x, float y, float r) {
            gfx::Gfx::CardStyle cs; cs.radius = r; cs.shadow = 0.0f; cs.fill = c;
            if (!m_gfx->Card(nullptr, x - r, y - r, 2 * r, 2 * r, cs)) m_gfx->FillRect((int)(x - r), (int)(y - r), (int)(2 * r), (int)(2 * r), c);
        };
        auto pill = [&](float x, float y, float w, float h) {
            gfx::Gfx::CardStyle cs; cs.radius = h / 2; cs.shadow = 0.0f; cs.fill = c;
            if (!m_gfx->Card(nullptr, x, y, w, h, cs)) m_gfx->FillRect((int)x, (int)y, (int)w, (int)h, c);
        };
        const float lw = std::max(1.5f, s * 0.07f);
        auto sun = [&](float x, float y, float r) {
            disc(x, y, r * 0.48f);
            for (int i = 0; i < 8; i++) {
                const float a = i * 0.785398f;
                m_gfx->Stroke(x + cosf(a) * r * 0.72f, y + sinf(a) * r * 0.72f,
                              x + cosf(a) * r * 1.0f, y + sinf(a) * r * 1.0f, lw, c);
            }
        };
        auto moon = [&](float x, float y, float r) {
            // A crescent: the strip between the outer circle and a smaller one
            // shifted right, both through the two tips. One solid mesh (no
            // seams), its two curved edges drawn as smooth strokes.
            const float d = 0.55f * r;
            const float ri = std::sqrt((0.342f * r - d) * (0.342f * r - d) + (0.940f * r) * (0.940f * r));
            const float shift = 0.33f * r;   // centres the visible crescent (it spans -r..+0.34r)
            const int n = 32;
            auto vx = [&](float px, float py) {
                SDL_Vertex v{};
                v.position = SDL_FPoint{ px, py };
                v.color = SDL_FColor{ c.r / 255.0f, c.g / 255.0f, c.b / 255.0f, c.a / 255.0f };
                return v;
            };
            std::vector<SDL_Vertex> mesh;
            float px0 = 0, py0 = 0, qx0 = 0, qy0 = 0;
            for (int i = 0; i <= n; i++) {
                const float t = (float)i / n;
                const float ao = (70.0f + 220.0f * t) * 0.0174533f;
                const float ai = (102.5f + 155.0f * t) * 0.0174533f;
                const float px = x + shift + cosf(ao) * r, py = y - sinf(ao) * r;
                const float qx = x + shift + d + cosf(ai) * ri, qy = y - sinf(ai) * ri;
                if (i) {
                    mesh.push_back(vx(px0, py0)); mesh.push_back(vx(px, py)); mesh.push_back(vx(qx0, qy0));
                    mesh.push_back(vx(px, py)); mesh.push_back(vx(qx, qy)); mesh.push_back(vx(qx0, qy0));
                    m_gfx->Stroke(px0, py0, px, py, 1.0f, c);
                    m_gfx->Stroke(qx0, qy0, qx, qy, 1.0f, c);
                }
                px0 = px; py0 = py; qx0 = qx; qy0 = qy;
            }
            m_gfx->DrawGeometry(nullptr, mesh.data(), (int)mesh.size());
        };
        auto cloud = [&](float x, float y, float w) {   // x, y: centre of the cloud's box
            disc(x - w * 0.22f, y + w * 0.04f, w * 0.21f);   // left puff
            disc(x + w * 0.04f, y - w * 0.09f, w * 0.29f);   // top puff
            disc(x + w * 0.27f, y + w * 0.07f, w * 0.19f);   // right puff
            pill(x - w * 0.43f, y + w * 0.04f, w * 0.89f, w * 0.22f);   // flat base
        };
        switch (kind) {
            case Clear:
                if (m_wx_day) sun(cx, cy, s * 0.45f); else moon(cx, cy, s * 0.40f);
                break;
            case PartCloud: {
                // The sun / moon peeks out behind the cloud, a little fainter,
                // so the two read as two shapes and not one blob.
                const SDL_Color keep = c;
                c.a = (Uint8)(c.a * 0.62f);
                if (m_wx_day) sun(cx + s * 0.14f, cy - s * 0.16f, s * 0.30f);
                else moon(cx + s * 0.12f, cy - s * 0.17f, s * 0.26f);
                c = keep;
                cloud(cx - s * 0.04f, cy + s * 0.10f, s * 0.82f);
                break;
            }
            case Cloud:
                cloud(cx, cy + s * 0.04f, s * 0.95f);
                break;
            case Fog:
                cloud(cx, cy - s * 0.12f, s * 0.80f);
                for (int i = 0; i < 2; i++)
                    m_gfx->Stroke(cx - s * 0.40f + i * s * 0.10f, cy + s * 0.22f + i * s * 0.14f,
                                  cx + s * 0.40f - i * s * 0.06f, cy + s * 0.22f + i * s * 0.14f, lw, c);
                break;
            case Drizzle:
            case Rain:
            case Thunder:
            case Snow: {
                cloud(cx, cy - s * 0.14f, s * 0.86f);
                const float top = cy + s * 0.16f;
                for (int i = 0; i < 3; i++) {
                    const float x = cx - s * 0.24f + i * s * 0.24f;
                    if (kind == Snow) {
                        disc(x, top + s * 0.10f + (i == 1 ? s * 0.08f : 0), s * 0.055f);
                    } else if (kind == Thunder && i == 1) {
                        m_gfx->FillTriangleAA(x + s * 0.06f, top - s * 0.02f, x - s * 0.10f, top + s * 0.18f, x + s * 0.02f, top + s * 0.18f, c);
                        m_gfx->FillTriangleAA(x - s * 0.02f, top + s * 0.14f, x + s * 0.10f, top + s * 0.14f, x - s * 0.08f, top + s * 0.36f, c);
                    } else {
                        const float len = kind == Drizzle ? s * 0.10f : s * 0.20f;
                        m_gfx->Stroke(x + s * 0.04f, top + s * 0.04f, x - s * 0.04f, top + s * 0.04f + len, lw, c);
                    }
                }
                break;
            }
            case Wind:
                for (int i = 0; i < 3; i++) {
                    const float y = cy - s * 0.24f + i * s * 0.24f;
                    const float len = i == 1 ? s * 0.80f : s * 0.62f;
                    const float x0 = cx - s * 0.42f;
                    m_gfx->Stroke(x0, y, x0 + len, y, lw, c);
                    // a small curl at the end
                    const float r = s * 0.09f, ex = x0 + len, ey = y - r;
                    for (int k = 0; k < 8; k++) {
                        const float a0 = 1.5708f - k * 0.45f, a1 = a0 - 0.45f;
                        m_gfx->Stroke(ex + cosf(a0) * r, ey + sinf(a0) * r, ex + cosf(a1) * r, ey + sinf(a1) * r, lw, c);
                    }
                }
                break;
        }
    }

    // The icon and the temperature as one group, centred on center_x (by
    // what is visible: a crescent is narrower than its box), the digits'
    // middle and the icon's centre both on `mid`. `font` is the font of the
    // text next to it (the clock's), so the two match.
    void Menu::DrawWeather(float center_x, int mid, TTF_Font *font, Uint8 alpha) {
        WeatherTick();
        if (!m_wx_valid || !font) return;
        const Theme &t = m_theme.Current();
        SDL_Color c = t.fg; c.a = (Uint8)(c.a * alpha / 255);
        char b[16];
        snprintf(b, sizeof(b), "%d\xC2\xB0""F", (int)std::lround(m_wx_temp));
        const int tw = m_gfx->TextWidth(font, b);
        float digit = 0;
        {
            int a, b2, c2, d, e;
            digit = TTF_GetGlyphMetrics(font, '0', &a, &b2, &c2, &d, &e) ? (float)d : TTF_GetFontAscent(font) * 0.7f;
        }
        const int kind = KindOf(m_wx_code, m_wx_wind);
        const float s = std::max(18.0f, digit * 1.85f);              // icon box
        const float vis = (kind == Clear && !m_wx_day) ? s * 0.54f : s * 0.92f;   // its visible width
        // A crescent's thin tips read as further away than they are: tighter.
        const float gap = (kind == Clear && !m_wx_day) ? std::max(5.0f, digit * 0.30f) : std::max(7.0f, digit * 0.45f);
        const float left = center_x - (vis + gap + tw) / 2.0f;
        DrawWeatherIcon(kind, left + vis / 2.0f, (float)mid, s, c);
        m_gfx->Text(font, (int)std::lround(left + vis + gap), (int)std::lround(mid - m_gfx->InkMid(font)), c, b);
    }

} // namespace sl::menu::ui
