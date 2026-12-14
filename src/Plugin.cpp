#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <Windows.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <memory>
#include <string>
#include <string_view>
#include <thread>
#include <unordered_set>

#include "SKSEMenuFramework.h"  // optional in-game menu (SKSE Menu Framework), used only if installed

namespace
{
    constexpr std::uint32_t kRecordType = 'LHUD';
    constexpr std::uint32_t kRecordVersion = 1;
    constexpr std::uint32_t kUniqueID = 'LHUD';

    struct Settings
    {
        bool        showLabel = true;             // persistent top-right label (needs Interface/LocationHUD.swf)
        int         discoveryNotifications = 2;   // 0 off, 1 new only, 2 new + revisits
        bool        showDiscoveredPrefix = true;  // prefix first-time popups with "Discovered: "
        bool        suppressRepeats = true;
        bool        rememberVisited = true;
        int         anchor = 0;                   // 0 top-right, 1 top-left, 2 bottom-left, 3 bottom-right, 4 top-center, 5 bottom-center
        float       marginX = 48.0f;
        float       marginY = 42.0f;
        float       subOffsetX = 0.0f;
        float       subOffsetY = 0.0f;
        float       timeOffsetX = 0.0f;
        float       timeOffsetY = 0.0f;
        float       trespassOffsetX = 0.0f;
        float       trespassOffsetY = 0.0f;
        float       textSize = 22.0f;
        float       timeSize = 15.0f;
        std::string textColor = "#FFFFFF";
        std::string subColor = "#A8D5A2";
        std::string timeColor = "#E6D8A8";
        std::string trespassColor = "#FF4D4D";
        bool        background = false;
        int         bgOpacity = 50;               // percent
        bool        hideInCombat = false;
        bool        hideWhileSneaking = false;
        int         dimAfterSeconds = 0;          // 0 = never dim
        int         dimOpacity = 35;              // percent, used after dimming
        bool        showCleared = true;           // "Cleared" tag under dungeon names
        bool        showIcon = false;             // map-marker icon beside the name (SkyUI's Interface/skyui/mapmarkerart.swf)
        bool        showHold = true;              // hold / region under the name ("The Rift")
        bool        showInterior = true;          // building name under the name when you are inside
        bool        showTime = false;             // in-game clock
        bool        showDate = false;             // in-game day & month
        bool        use24HourTime = false;        // false = 12h AM/PM, true = 24h
        bool        showTrespassing = true;       // red "Trespassing: <place>" warning when trespassing
        int         stylePreset = 0;              // 0 custom, 1 minimal, 2 banner, 3 vanilla-like (see ApplyPreset)
        bool        debugLog = false;             // log per-change SWF diagnostics
    } g_settings;

    std::string_view Trim(std::string_view a_sv)
    {
        while (!a_sv.empty() && std::isspace(static_cast<unsigned char>(a_sv.front()))) {
            a_sv.remove_prefix(1);
        }
        while (!a_sv.empty() && std::isspace(static_cast<unsigned char>(a_sv.back()))) {
            a_sv.remove_suffix(1);
        }
        return a_sv;
    }

    std::string NormalizeHexColor(std::string_view a_val, std::string_view a_fallback)
    {
        auto s = Trim(a_val);
        if (!s.empty() && s.front() == '#') {
            s.remove_prefix(1);
        }
        if (s.size() != 6) {
            return std::string(a_fallback);
        }
        std::string out = "#";
        out.reserve(7);
        for (const char c : s) {
            const auto uc = static_cast<unsigned char>(c);
            if (!std::isxdigit(uc)) {
                return std::string(a_fallback);
            }
            out.push_back(static_cast<char>(std::toupper(uc)));
        }
        return out;
    }

    void HexToFloat3(const std::string& a_hex, float a_out[3])
    {
        const auto hexNibble = [](char c) -> unsigned int {
            if (c >= '0' && c <= '9') return static_cast<unsigned int>(c - '0');
            if (c >= 'a' && c <= 'f') return static_cast<unsigned int>(c - 'a' + 10);
            if (c >= 'A' && c <= 'F') return static_cast<unsigned int>(c - 'A' + 10);
            return 0;
        };
        unsigned int r = 255, g = 255, b = 255;
        if (a_hex.size() == 7 && a_hex.front() == '#') {
            r = (hexNibble(a_hex[1]) << 4) | hexNibble(a_hex[2]);
            g = (hexNibble(a_hex[3]) << 4) | hexNibble(a_hex[4]);
            b = (hexNibble(a_hex[5]) << 4) | hexNibble(a_hex[6]);
        }
        a_out[0] = static_cast<float>(r) / 255.0f;
        a_out[1] = static_cast<float>(g) / 255.0f;
        a_out[2] = static_cast<float>(b) / 255.0f;
    }

    std::string Float3ToHex(const float a_col[3])
    {
        const auto toByte = [](float c) {
            return static_cast<unsigned int>(std::clamp(c, 0.0f, 1.0f) * 255.0f + 0.5f);
        };
        char buf[8]{};
        std::snprintf(buf, sizeof(buf), "#%02X%02X%02X", toByte(a_col[0]), toByte(a_col[1]), toByte(a_col[2]));
        return buf;
    }

    // A preset just sets the individual settings; every one of them stays editable afterwards.
    void ApplyPreset(int a_preset)
    {
        auto& s = g_settings;
        s.stylePreset = a_preset;
        switch (a_preset) {
        case 1:  // minimal: the name and nothing else
            s.background = false; s.showIcon = false; s.showHold = false; s.showInterior = false; s.showCleared = false;
            s.textSize = 20.0f; s.dimAfterSeconds = 0; s.dimOpacity = 35;
            break;
        case 2:  // banner: everything, on a dark banner
            s.background = true; s.bgOpacity = 70; s.showIcon = false; s.showHold = true; s.showInterior = true; s.showCleared = true;
            s.textSize = 22.0f; s.dimAfterSeconds = 0; s.dimOpacity = 35;
            break;
        case 3:  // vanilla-like: no banner, fades away a few seconds after you arrive
            s.background = false; s.showIcon = false; s.showHold = true; s.showInterior = true; s.showCleared = true;
            s.textSize = 24.0f; s.dimAfterSeconds = 6; s.dimOpacity = 0;
            break;
        default:
            break;
        }
    }

    std::unordered_set<RE::FormID> g_visited;
    std::string                    g_lastShown;     // last popup text, for repeat suppression
    std::string                    g_currentName;   // what the persistent label shows
    RE::FormID                     g_currentLocID = 0;
    std::string                    g_sub;           // small line under the name ("Bee and Barb · The Rift · Cleared")
    std::string                    g_timeText;      // optional in-game clock / date line
    std::string                    g_trespassText;  // optional red trespassing warning line
    int                            g_icon = 0;      // RE::MARKER_TYPE of the current place, 0 = no icon
    bool                           g_hide = false;  // combat / sneak hiding
    double                         g_seq = 0;       // bumped on every label change, SWF polls it
    bool                           g_popupModPresent = false;

    void InitializeLogging()
    {
        auto path = SKSE::log::log_directory();
        if (!path) {
            return;
        }
        *path /= "LocationHUD.log";
        auto sink = std::make_shared<spdlog::sinks::basic_file_sink_mt>(path->string(), true);
        auto log = std::make_shared<spdlog::logger>("global", std::move(sink));
        spdlog::set_default_logger(std::move(log));
        spdlog::set_level(spdlog::level::info);
        spdlog::flush_on(spdlog::level::info);
    }

    constexpr auto kIni = "Data/SKSE/Plugins/LocationHUD.ini";
    constexpr auto kUserIni = "Data/SKSE/Plugins/LocationHUD_User.ini";  // written by the in-game menu, overrides kIni

    // Tiny "key=value" reader; unknown keys and ';' comments are ignored.
    void ParseIni(const char* a_path)
    {
        std::ifstream f(a_path);
        std::string   line;
        while (std::getline(f, line)) {
            const auto trimmed = Trim(line);
            if (trimmed.empty() || trimmed.starts_with(';') || trimmed.starts_with('[')) {
                continue;
            }
            const auto eq = trimmed.find('=');
            if (eq == std::string_view::npos) {
                continue;
            }
            const auto        key = Trim(trimmed.substr(0, eq));
            const auto        val = Trim(trimmed.substr(eq + 1));
            const std::string valStr(val);
            const int         i = std::atoi(valStr.c_str());
            const float       x = static_cast<float>(std::atof(valStr.c_str()));
            if (key == "iStylePreset") {
                // Applied where it appears, so keys after it in the file override the preset (the menu writes it first).
                ApplyPreset(std::clamp(i, 0, 3));
            } else if (key == "bShowIcon") {
                g_settings.showIcon = i != 0;
            } else if (key == "bShowHold") {
                g_settings.showHold = i != 0;
            } else if (key == "bShowInteriorName") {
                g_settings.showInterior = i != 0;
            } else if (key == "bShowCurrentLocation") {
                g_settings.showLabel = i != 0;
            } else if (key == "iDiscoveryNotifications") {
                g_settings.discoveryNotifications = std::clamp(i, 0, 2);
            } else if (key == "bShowDiscoveredPrefix") {
                g_settings.showDiscoveredPrefix = i != 0;
            } else if (key == "bSuppressRepeatedCellUpdates") {
                g_settings.suppressRepeats = i != 0;
            } else if (key == "bRememberVisitedLocations") {
                g_settings.rememberVisited = i != 0;
            } else if (key == "iAnchor") {
                g_settings.anchor = std::clamp(i, 0, 5);
            } else if (key == "fMarginX") {
                g_settings.marginX = x;
            } else if (key == "fMarginY") {
                g_settings.marginY = x;
            } else if (key == "fSubOffsetX") {
                g_settings.subOffsetX = x;
            } else if (key == "fSubOffsetY") {
                g_settings.subOffsetY = x;
            } else if (key == "fTimeOffsetX") {
                g_settings.timeOffsetX = x;
            } else if (key == "fTimeOffsetY") {
                g_settings.timeOffsetY = x;
            } else if (key == "fTrespassOffsetX") {
                g_settings.trespassOffsetX = x;
            } else if (key == "fTrespassOffsetY") {
                g_settings.trespassOffsetY = x;
            } else if (key == "fTextSize") {
                g_settings.textSize = x;
            } else if (key == "fTimeSize") {
                g_settings.timeSize = std::clamp(x, 8.0f, 36.0f);
            } else if (key == "sTextColor") {
                g_settings.textColor = NormalizeHexColor(val, "#FFFFFF");
            } else if (key == "sSubTextColor") {
                g_settings.subColor = NormalizeHexColor(val, "#A8D5A2");
            } else if (key == "sTimeColor") {
                g_settings.timeColor = NormalizeHexColor(val, "#E6D8A8");
            } else if (key == "sTrespassColor") {
                g_settings.trespassColor = NormalizeHexColor(val, "#FF4D4D");
            } else if (key == "bShowBackground") {
                g_settings.background = i != 0;
            } else if (key == "iBackgroundOpacity") {
                g_settings.bgOpacity = std::clamp(i, 0, 100);
            } else if (key == "bHideInCombat") {
                g_settings.hideInCombat = i != 0;
            } else if (key == "bHideWhileSneaking") {
                g_settings.hideWhileSneaking = i != 0;
            } else if (key == "iDimAfterSeconds") {
                g_settings.dimAfterSeconds = std::clamp(i, 0, 600);
            } else if (key == "iDimOpacity") {
                g_settings.dimOpacity = std::clamp(i, 0, 100);
            } else if (key == "bShowClearedTag") {
                g_settings.showCleared = i != 0;
            } else if (key == "bShowTime") {
                g_settings.showTime = i != 0;
            } else if (key == "bShowDate") {
                g_settings.showDate = i != 0;
            } else if (key == "b24HourTime") {
                g_settings.use24HourTime = i != 0;
            } else if (key == "bShowTrespassing") {
                g_settings.showTrespassing = i != 0;
            } else if (key == "bDebugLog") {
                g_settings.debugLog = i != 0;
            }
        }
    }

    void LoadSettings()
    {
        g_settings = Settings{};
        ParseIni(kIni);
        ParseIni(kUserIni);
    }

    // The in-game menu saves everything here; LocationHUD.ini (with comments) stays untouched.
    void SaveUserSettings()
    {
        std::ofstream f(kUserIni);
        f << "; Written by the in-game menu (SKSE Menu Framework). Overrides LocationHUD.ini. Delete this file to reset.\n"
          << "iStylePreset=" << g_settings.stylePreset << "\n"
          << "bShowIcon=" << g_settings.showIcon << "\n"
          << "bShowHold=" << g_settings.showHold << "\n"
          << "bShowInteriorName=" << g_settings.showInterior << "\n"
          << "bShowCurrentLocation=" << g_settings.showLabel << "\n"
          << "iDiscoveryNotifications=" << g_settings.discoveryNotifications << "\n"
          << "bShowDiscoveredPrefix=" << g_settings.showDiscoveredPrefix << "\n"
          << "bSuppressRepeatedCellUpdates=" << g_settings.suppressRepeats << "\n"
          << "bRememberVisitedLocations=" << g_settings.rememberVisited << "\n"
          << "iAnchor=" << g_settings.anchor << "\n"
          << "fMarginX=" << g_settings.marginX << "\n"
          << "fMarginY=" << g_settings.marginY << "\n"
          << "fSubOffsetX=" << g_settings.subOffsetX << "\n"
          << "fSubOffsetY=" << g_settings.subOffsetY << "\n"
          << "fTimeOffsetX=" << g_settings.timeOffsetX << "\n"
          << "fTimeOffsetY=" << g_settings.timeOffsetY << "\n"
          << "fTrespassOffsetX=" << g_settings.trespassOffsetX << "\n"
          << "fTrespassOffsetY=" << g_settings.trespassOffsetY << "\n"
          << "fTextSize=" << g_settings.textSize << "\n"
          << "fTimeSize=" << g_settings.timeSize << "\n"
          << "sTextColor=" << g_settings.textColor << "\n"
          << "sSubTextColor=" << g_settings.subColor << "\n"
          << "sTimeColor=" << g_settings.timeColor << "\n"
          << "sTrespassColor=" << g_settings.trespassColor << "\n"
          << "bShowBackground=" << g_settings.background << "\n"
          << "iBackgroundOpacity=" << g_settings.bgOpacity << "\n"
          << "bHideInCombat=" << g_settings.hideInCombat << "\n"
          << "bHideWhileSneaking=" << g_settings.hideWhileSneaking << "\n"
          << "iDimAfterSeconds=" << g_settings.dimAfterSeconds << "\n"
          << "iDimOpacity=" << g_settings.dimOpacity << "\n"
          << "bShowClearedTag=" << g_settings.showCleared << "\n"
          << "bShowTime=" << g_settings.showTime << "\n"
          << "bShowDate=" << g_settings.showDate << "\n"
          << "b24HourTime=" << g_settings.use24HourTime << "\n"
          << "bShowTrespassing=" << g_settings.showTrespassing << "\n"
          << "bDebugLog=" << g_settings.debugLog << "\n";
    }

    void Notify(std::string a_text)
    {
        // HUD messages must be queued from the game's main thread.
        SKSE::GetTaskInterface()->AddTask([text = std::move(a_text)] {
            RE::SendHUDMessage::ShowHUDMessage(text.c_str());
        });
    }

    // Name shown for the player's current spot: location > interior cell > worldspace.
    std::string ResolveName(const RE::BGSLocation* a_loc)
    {
        if (a_loc && a_loc->GetName() && *a_loc->GetName()) {
            return a_loc->GetName();
        }
        if (const auto* player = RE::PlayerCharacter::GetSingleton()) {
            if (const auto* cell = player->GetParentCell(); cell && cell->IsInteriorCell() && cell->GetName() && *cell->GetName()) {
                return cell->GetName();
            }
            if (const auto* ws = player->GetWorldspace(); ws && ws->GetName() && *ws->GetName()) {
                return ws->GetName();
            }
        }
        return {};
    }

    // "Cleared" only for places that can be cleared (dungeon-like keywords), so cities never show it.
    // ponytail: keyword list is a guess (untested in-game); extend if some dungeons are missed.
    std::string ClearedTag(const RE::BGSLocation* a_loc)
    {
        if (!g_settings.showCleared || !a_loc ||
            !(a_loc->HasKeywordString("LocTypeDungeon") || a_loc->HasKeywordString("LocTypeClearable"))) {
            return {};
        }
        return a_loc->IsCleared() ? "Cleared" : std::string{};
    }

    // Nearest ancestor (or the place itself) that is a hold, e.g. "The Rift".
    std::string HoldName(const RE::BGSLocation* a_loc)
    {
        for (int depth = 0; a_loc && depth < 8; ++depth, a_loc = a_loc->parentLoc) {
            if (a_loc->HasKeywordString("LocTypeHold") && a_loc->GetName() && *a_loc->GetName()) {
                return a_loc->GetName();
            }
        }
        return {};
    }

    // Map-marker type of the place, or of the nearest parent that has one (a building inside a city gets the city icon).
    int IconType(const RE::BGSLocation* a_loc)
    {
        for (int depth = 0; a_loc && depth < 8; ++depth, a_loc = a_loc->parentLoc) {
            const auto ref = a_loc->worldLocMarker.get();
            if (!ref) {
                continue;
            }
            if (const auto* extra = ref->extraList.GetByType<RE::ExtraMapMarker>(); extra && extra->mapData) {
                const auto type = static_cast<int>(extra->mapData->type.get());
                if (type > 0 && type < static_cast<int>(RE::MARKER_TYPE::kTotalLocationTypes)) {
                    return type;
                }
            }
        }
        return 0;
    }

    // Line under the name: "<building> · <hold> · Cleared", each part has its own setting and is skipped when empty or the same as the name.
    std::string BuildSub(const RE::BGSLocation* a_loc, const std::string& a_name)
    {
        std::string out;
        const auto  add = [&](const std::string& part) {
            if (part.empty() || part == a_name || out.find(part) != std::string::npos) {
                return;
            }
            out += out.empty() ? part : " \xC2\xB7 " + part;  // " · " (UTF-8 middle dot)
        };
        if (g_settings.showInterior) {
            if (const auto* player = RE::PlayerCharacter::GetSingleton()) {
                if (const auto* cell = player->GetParentCell(); cell && cell->IsInteriorCell() && cell->GetName()) {
                    add(cell->GetName());
                }
            }
        }
        if (g_settings.showHold) {
            add(HoldName(a_loc));
        }
        add(ClearedTag(a_loc));
        return out;
    }

    std::string BuildTimeText()
    {
        if (!g_settings.showTime && !g_settings.showDate) {
            return {};
        }
        const auto* cal = RE::Calendar::GetSingleton();
        if (!cal) {
            return {};
        }
        std::string out;
        if (g_settings.showTime) {
            const int h24 = std::clamp(static_cast<int>(cal->GetHour()), 0, 23);
            const int min = std::clamp(static_cast<int>(cal->GetMinutes()), 0, 59);
            char      buf[16]{};
            if (g_settings.use24HourTime) {
                std::snprintf(buf, sizeof(buf), "%02d:%02d", h24, min);
            } else {
                const int   h12 = (h24 % 12 == 0) ? 12 : (h24 % 12);
                const char* ampm = (h24 >= 12) ? "PM" : "AM";
                std::snprintf(buf, sizeof(buf), "%d:%02d %s", h12, min, ampm);
            }
            out = buf;
        }
        if (g_settings.showDate) {
            const std::string dayName = cal->GetDayName();
            const std::string monthName = cal->GetMonthName();
            const int         dayNum = static_cast<int>(cal->GetDay());
            const std::string suffix = cal->GetOrdinalSuffix();
            const std::string dateStr = dayName + ", " + std::to_string(dayNum) + suffix + " of " + monthName;
            out += out.empty() ? dateStr : " \xC2\xB7 " + dateStr;
        }
        return out;
    }

    std::string BuildTrespassText(const RE::BGSLocation* a_loc)
    {
        if (!g_settings.showTrespassing) {
            return {};
        }
        auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player || !player->IsTrespassing()) {
            return {};
        }
        auto*       cell = player->GetParentCell();
        std::string place;
        if (cell && cell->IsInteriorCell() && cell->GetName() && *cell->GetName()) {
            place = cell->GetName();
        } else {
            place = ResolveName(a_loc);
        }
        std::string owner;
        if (cell) {
            if (const auto* ownerForm = cell->GetOwner(); ownerForm && ownerForm->GetName() && *ownerForm->GetName()) {
                owner = ownerForm->GetName();
            }
        }
        if (!place.empty() && !owner.empty() && place != owner) {
            return "Trespassing: " + place + " (" + owner + ")";
        }
        if (!place.empty()) {
            return "Trespassing: " + place;
        }
        if (!owner.empty()) {
            return "Trespassing (" + owner + ")";
        }
        return "Trespassing";
    }

    // Main thread only. Makes sure our SWF is loaded into the HUD and pushes state to it.
    // The SWF polls _root.LHUD_* every frame, so load timing doesn't matter.
    void PushToHUD()
    {
        const auto ui = RE::UI::GetSingleton();
        if (!ui) {
            return;
        }
        const auto hud = ui->GetMenu(RE::HUDMenu::MENU_NAME);
        if (!hud || !hud->uiMovie) {
            return;
        }
        auto* movie = hud->uiMovie.get();

        RE::GFxValue root;
        if (!movie->GetVariable(&root, "_root") || !root.IsObject()) {
            return;
        }

        RE::GFxValue clip;
        if (!root.GetMember("LocationHUDClip", &clip) || clip.IsUndefined()) {
            RE::GFxValue args[2]{ RE::GFxValue("LocationHUDClip"), RE::GFxValue(9000.0) };
            root.Invoke("createEmptyMovieClip", &clip, args, 2);
            if (clip.IsObject()) {
                const RE::GFxValue path("LocationHUD.swf");  // relative to Data/Interface
                clip.Invoke("loadMovie", nullptr, &path, 1);
                SKSE::log::info("Loading Interface/LocationHUD.swf into HUD Menu");
            }
        }

        using VT = RE::GFxMovie::SetVarType;
        movie->SetVariable("_root.LHUD_show", RE::GFxValue(g_settings.showLabel ? 1.0 : 0.0), VT::kNormal);
        movie->SetVariable("_root.LHUD_anchor", RE::GFxValue(static_cast<double>(g_settings.anchor)), VT::kNormal);
        movie->SetVariable("_root.LHUD_marginX", RE::GFxValue(static_cast<double>(g_settings.marginX)), VT::kNormal);
        movie->SetVariable("_root.LHUD_marginY", RE::GFxValue(static_cast<double>(g_settings.marginY)), VT::kNormal);
        movie->SetVariable("_root.LHUD_subOffX", RE::GFxValue(static_cast<double>(g_settings.subOffsetX)), VT::kNormal);
        movie->SetVariable("_root.LHUD_subOffY", RE::GFxValue(static_cast<double>(g_settings.subOffsetY)), VT::kNormal);
        movie->SetVariable("_root.LHUD_timeOffX", RE::GFxValue(static_cast<double>(g_settings.timeOffsetX)), VT::kNormal);
        movie->SetVariable("_root.LHUD_timeOffY", RE::GFxValue(static_cast<double>(g_settings.timeOffsetY)), VT::kNormal);
        movie->SetVariable("_root.LHUD_trespOffX", RE::GFxValue(static_cast<double>(g_settings.trespassOffsetX)), VT::kNormal);
        movie->SetVariable("_root.LHUD_trespOffY", RE::GFxValue(static_cast<double>(g_settings.trespassOffsetY)), VT::kNormal);
        movie->SetVariable("_root.LHUD_size", RE::GFxValue(static_cast<double>(g_settings.textSize)), VT::kNormal);
        movie->SetVariable("_root.LHUD_timeSize", RE::GFxValue(static_cast<double>(g_settings.timeSize)), VT::kNormal);
        movie->SetVariable("_root.LHUD_color", g_settings.textColor.c_str(), VT::kNormal);
        movie->SetVariable("_root.LHUD_subColor", g_settings.subColor.c_str(), VT::kNormal);
        movie->SetVariable("_root.LHUD_timeColor", g_settings.timeColor.c_str(), VT::kNormal);
        movie->SetVariable("_root.LHUD_trespColor", g_settings.trespassColor.c_str(), VT::kNormal);
        movie->SetVariable("_root.LHUD_bg", RE::GFxValue(g_settings.background ? 1.0 : 0.0), VT::kNormal);
        movie->SetVariable("_root.LHUD_bgAlpha", RE::GFxValue(static_cast<double>(g_settings.bgOpacity)), VT::kNormal);
        movie->SetVariable("_root.LHUD_hide", RE::GFxValue(g_hide ? 1.0 : 0.0), VT::kNormal);
        movie->SetVariable("_root.LHUD_dimDelay", RE::GFxValue(static_cast<double>(g_settings.dimAfterSeconds)), VT::kNormal);
        movie->SetVariable("_root.LHUD_dimAlpha", RE::GFxValue(static_cast<double>(g_settings.dimOpacity)), VT::kNormal);
        movie->SetVariable("_root.LHUD_icon", RE::GFxValue(g_settings.showIcon ? static_cast<double>(g_icon) : 0.0), VT::kNormal);
        movie->SetVariable("_root.LHUD_dbgEnabled", RE::GFxValue(g_settings.debugLog ? 1.0 : 0.0), VT::kNormal);
        movie->SetVariable("_root.LHUD_sub", g_sub.c_str(), VT::kNormal);
        movie->SetVariable("_root.LHUD_time", g_timeText.c_str(), VT::kNormal);
        movie->SetVariable("_root.LHUD_tresp", g_trespassText.c_str(), VT::kNormal);
        movie->SetVariable("_root.LHUD_name", g_currentName.c_str(), VT::kNormal);
        movie->SetVariable("_root.LHUD_seq", RE::GFxValue(g_seq), VT::kNormal);
    }

    void SetCurrentName(std::string a_name, const RE::BGSLocation* a_loc)
    {
        g_currentLocID = a_loc ? a_loc->GetFormID() : 0;
        g_sub = BuildSub(a_loc, a_name);
        g_timeText = BuildTimeText();
        g_trespassText = BuildTrespassText(a_loc);
        g_icon = IconType(a_loc);
        if (a_name == g_currentName) {
            SKSE::GetTaskInterface()->AddTask(PushToHUD);
            return;
        }
        g_currentName = std::move(a_name);
        ++g_seq;
        SKSE::GetTaskInterface()->AddTask(PushToHUD);
    }

    class LocationSink final : public RE::BSTEventSink<RE::TESActorLocationChangeEvent>
    {
    public:
        static LocationSink* GetSingleton()
        {
            static LocationSink instance;
            return std::addressof(instance);
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::TESActorLocationChangeEvent* a_event,
            RE::BSTEventSource<RE::TESActorLocationChangeEvent>*) override
        {
            if (!a_event || !a_event->actor || !a_event->actor->IsPlayerRef()) {
                return RE::BSEventNotifyControl::kContinue;
            }

            const auto* loc = a_event->newLoc;
            const bool  named = loc && loc->GetName() && *loc->GetName();
            const auto  name = ResolveName(loc);
            const bool  isNew = named && g_visited.insert(loc->GetFormID()).second;

            SetCurrentName(name, loc);

            // Another popup mod (Dynamic Location Popups) already announces entries.
            if (g_popupModPresent || g_settings.discoveryNotifications == 0 || name.empty() ||
                (g_settings.suppressRepeats && name == g_lastShown)) {
                return RE::BSEventNotifyControl::kContinue;
            }
            g_lastShown = name;

            if (isNew) {
                Notify(g_settings.showDiscoveredPrefix ? "Discovered: " + name : name);
            } else if (g_settings.discoveryNotifications == 2) {
                Notify(name);
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    class MenuSink final : public RE::BSTEventSink<RE::MenuOpenCloseEvent>
    {
    public:
        static MenuSink* GetSingleton()
        {
            static MenuSink instance;
            return std::addressof(instance);
        }

        RE::BSEventNotifyControl ProcessEvent(
            const RE::MenuOpenCloseEvent* a_event,
            RE::BSTEventSource<RE::MenuOpenCloseEvent>*) override
        {
            // HUD movie is (re)created -> make sure our SWF is in it.
            if (a_event && a_event->opening && std::string_view(a_event->menuName.c_str()) == RE::HUDMenu::MENU_NAME) {
                SKSE::GetTaskInterface()->AddTask(PushToHUD);
            }
            return RE::BSEventNotifyControl::kContinue;
        }
    };

    // Runs on the main thread every ~250 ms: combat/sneak hiding and the "Cleared" tag.
    // 0.6.9 diagnostic: log what the SWF reports about its text field (width, alpha, font) whenever it changes.
    void LogSwfDebug()
    {
        if (!g_settings.debugLog) {
            return;
        }
        static std::string last;
        const auto ui = RE::UI::GetSingleton();
        const auto hud = ui ? ui->GetMenu(RE::HUDMenu::MENU_NAME) : nullptr;
        RE::GFxValue v;
        if (hud && hud->uiMovie && hud->uiMovie->GetVariable(&v, "_root.LHUD_dbg") && v.IsString() && last != v.GetString()) {
            last = v.GetString();
            SKSE::log::info("SWF: {}", last);
        }
    }

    void Tick()
    {
        LogSwfDebug();
        if (!g_settings.showLabel) {
            return;
        }
        if (auto* ui = RE::UI::GetSingleton(); !ui || ui->GameIsPaused()) {
            return;
        }
        const auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) {
            return;
        }
        const bool hide = (g_settings.hideInCombat && player->IsInCombat()) ||
                          (g_settings.hideWhileSneaking && player->IsSneaking());
        const auto* loc = g_currentLocID ? RE::TESForm::LookupByID<RE::BGSLocation>(g_currentLocID) : nullptr;
        auto        sub = BuildSub(loc, g_currentName);  // also catches walking into a building that shares the location
        auto        timeText = BuildTimeText();
        auto        trespassText = BuildTrespassText(loc);
        if (hide != g_hide || sub != g_sub || timeText != g_timeText || trespassText != g_trespassText) {
            g_hide = hide;
            g_sub = std::move(sub);
            g_timeText = std::move(timeText);
            g_trespassText = std::move(trespassText);
            PushToHUD();
        }
    }

    void StartTicker()
    {
        // ponytail: plain polling thread, only queues a task. Swap for a game-loop hook if it ever matters.
        std::thread([] {
            while (true) {
                std::this_thread::sleep_for(std::chrono::milliseconds(250));
                SKSE::GetTaskInterface()->AddTask(Tick);
            }
        }).detach();
    }

    // In-game settings page (only registered when SKSE Menu Framework is installed).
    void __stdcall RenderMenu()
    {
        using namespace ImGuiMCP;
        auto& s = g_settings;
        bool  changed = false;

        SeparatorText("Style preset");
        bool presetClicked = false;
        const char* presetNames[] = { "Custom", "Minimal", "Banner", "Vanilla-like" };
        Text("Current: %s", presetNames[std::clamp(s.stylePreset, 0, 3)]);
        for (int p = 1; p <= 3; ++p) {
            if (Button(presetNames[p])) {
                ApplyPreset(p);
                presetClicked = true;
                changed = true;
            }
            if (p < 3) {
                SameLine();
            }
        }
        TextDisabled("A preset only sets the options below. Change any of them afterwards.");

        SeparatorText("Label");
        changed |= Checkbox("Show location label", &s.showLabel);
        changed |= Checkbox("Map-marker icon beside the name", &s.showIcon);
        changed |= Checkbox("Hold / region under the name (The Rift)", &s.showHold);
        changed |= Checkbox("Building name under the name when inside", &s.showInterior);
        changed |= Checkbox("Show \"Cleared\" under cleared dungeons", &s.showCleared);

        SeparatorText("Clock & Trespassing");
        changed |= Checkbox("Show in-game clock", &s.showTime);
        changed |= Checkbox("Show in-game date", &s.showDate);
        changed |= Checkbox("Use 24-hour clock", &s.use24HourTime);
        changed |= Checkbox("Show red trespassing warning", &s.showTrespassing);

        SeparatorText("Position & Colors");
        static const char* anchorNames[] = {
            "Top-Right", "Top-Left", "Bottom-Left", "Bottom-Right", "Top-Center", "Bottom-Center"
        };
        changed |= Combo("Screen anchor", &s.anchor, anchorNames, 6);
        changed |= SliderFloat("Main name X", &s.marginX, -200.0f, 1600.0f, "%.0f");
        changed |= SliderFloat("Main name Y", &s.marginY, -200.0f, 1000.0f, "%.0f");
        changed |= SliderFloat("Sub-line X offset", &s.subOffsetX, -1000.0f, 1000.0f, "%.0f");
        changed |= SliderFloat("Sub-line Y offset", &s.subOffsetY, -600.0f, 600.0f, "%.0f");
        changed |= SliderFloat("Clock/Date X offset", &s.timeOffsetX, -1000.0f, 1000.0f, "%.0f");
        changed |= SliderFloat("Clock/Date Y offset", &s.timeOffsetY, -600.0f, 600.0f, "%.0f");
        changed |= SliderFloat("Trespassing X offset", &s.trespassOffsetX, -1000.0f, 1000.0f, "%.0f");
        changed |= SliderFloat("Trespassing Y offset", &s.trespassOffsetY, -600.0f, 600.0f, "%.0f");
        changed |= SliderFloat("Text size", &s.textSize, 12.0f, 48.0f, "%.0f");
        changed |= SliderFloat("Clock/Date size", &s.timeSize, 10.0f, 36.0f, "%.0f");

        float mainRgb[3]{};
        HexToFloat3(s.textColor, mainRgb);
        if (ColorEdit3("Name text color", mainRgb)) {
            s.textColor = Float3ToHex(mainRgb);
            changed = true;
        }
        float subRgb[3]{};
        HexToFloat3(s.subColor, subRgb);
        if (ColorEdit3("Sub-line text color", subRgb)) {
            s.subColor = Float3ToHex(subRgb);
            changed = true;
        }
        float timeRgb[3]{};
        HexToFloat3(s.timeColor, timeRgb);
        if (ColorEdit3("Clock/Date text color", timeRgb)) {
            s.timeColor = Float3ToHex(timeRgb);
            changed = true;
        }
        float trespRgb[3]{};
        HexToFloat3(s.trespassColor, trespRgb);
        if (ColorEdit3("Trespassing warning color", trespRgb)) {
            s.trespassColor = Float3ToHex(trespRgb);
            changed = true;
        }

        changed |= Checkbox("Background banner behind label", &s.background);
        changed |= SliderInt("Background opacity (%)", &s.bgOpacity, 0, 100);

        SeparatorText("Fading");
        changed |= SliderInt("Dim after (seconds, 0 = never)", &s.dimAfterSeconds, 0, 600);
        changed |= SliderInt("Dimmed opacity (%)", &s.dimOpacity, 0, 100);
        changed |= Checkbox("Hide in combat", &s.hideInCombat);
        changed |= Checkbox("Hide while sneaking", &s.hideWhileSneaking);

        SeparatorText("Popups");
        if (g_popupModPresent) {
            TextDisabled("Dynamic Location Popups detected: our popups are off.");
        }
        static const char* popupModes[] = { "Off", "New locations only", "New + visited locations" };
        changed |= Combo("Popup mode", &s.discoveryNotifications, popupModes, 3);
        changed |= Checkbox("Prefix new locations with \"Discovered: \"", &s.showDiscoveredPrefix);
        changed |= Checkbox("Don't repeat the same name twice in a row", &s.suppressRepeats);
        changed |= Checkbox("Remember visited locations in saves", &s.rememberVisited);

        if (changed) {
            if (!presetClicked) {
                s.stylePreset = 0;  // any manual change = custom
            }
            SaveUserSettings();
            SKSE::GetTaskInterface()->AddTask(PushToHUD);
        }

        SeparatorText("Reset");
        if (Button("Reset to INI defaults")) {
            std::error_code ec;
            std::filesystem::remove(kUserIni, ec);
            LoadSettings();
            SKSE::GetTaskInterface()->AddTask(PushToHUD);
        }
    }

    void OnRevert(SKSE::SerializationInterface*)
    {
        g_visited.clear();
        g_lastShown.clear();
        g_timeText.clear();
        g_trespassText.clear();
    }

    void OnSave(SKSE::SerializationInterface* a_ser)
    {
        if (!g_settings.rememberVisited || !a_ser->OpenRecord(kRecordType, kRecordVersion)) {
            return;
        }
        const auto count = static_cast<std::uint32_t>(g_visited.size());
        a_ser->WriteRecordData(count);
        for (const auto id : g_visited) {
            a_ser->WriteRecordData(id);
        }
    }

    void OnLoad(SKSE::SerializationInterface* a_ser)
    {
        std::uint32_t type, version, length;
        while (a_ser->GetNextRecordInfo(type, version, length)) {
            if (type != kRecordType || version != kRecordVersion) {
                continue;
            }
            std::uint32_t count = 0;
            a_ser->ReadRecordData(count);
            for (std::uint32_t i = 0; i < count; ++i) {
                RE::FormID oldID = 0, newID = 0;
                a_ser->ReadRecordData(oldID);
                // Load order may have changed since the save was made.
                if (a_ser->ResolveFormID(oldID, newID)) {
                    g_visited.insert(newID);
                }
            }
            SKSE::log::info("Loaded {} visited locations", g_visited.size());
        }
    }

    void OnSKSEMessage(SKSE::MessagingInterface::Message* a_message)
    {
        if (!a_message) {
            return;
        }
        if (a_message->type == SKSE::MessagingInterface::kPostLoad) {
            if (SKSEMenuFramework::IsInstalled()) {
                SKSEMenuFramework::SetSection("Where Tf Am I?");
                SKSEMenuFramework::AddSectionItem("Settings", RenderMenu);
                SKSE::log::info("SKSE Menu Framework page registered.");
            }
        } else if (a_message->type == SKSE::MessagingInterface::kDataLoaded) {
            StartTicker();
            g_popupModPresent = ::GetModuleHandleA("po3_DynamicLocationNamePopups.dll") != nullptr;
            SKSE::log::info("Dynamic Location Popups detected: {} (own popups {})",
                g_popupModPresent, g_popupModPresent ? "disabled" : "enabled");
            RE::ScriptEventSourceHolder::GetSingleton()->AddEventSink(LocationSink::GetSingleton());
            RE::UI::GetSingleton()->AddEventSink(MenuSink::GetSingleton());
        } else if (a_message->type == SKSE::MessagingInterface::kPostLoadGame ||
                   a_message->type == SKSE::MessagingInterface::kNewGame) {
            // Label for the spot the save loaded into (no location event fires for it).
            SKSE::GetTaskInterface()->AddTask([] {
                if (const auto* player = RE::PlayerCharacter::GetSingleton()) {
                    SetCurrentName(ResolveName(player->GetCurrentLocation()), player->GetCurrentLocation());
                    PushToHUD();
                }
            });
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    InitializeLogging();
    SKSE::Init(a_skse);
    SKSE::log::info("LocationHUD loading");
    LoadSettings();

    const auto ser = SKSE::GetSerializationInterface();
    ser->SetUniqueID(kUniqueID);
    ser->SetRevertCallback(OnRevert);
    ser->SetSaveCallback(OnSave);
    ser->SetLoadCallback(OnLoad);

    SKSE::GetMessagingInterface()->RegisterListener(OnSKSEMessage);
    return true;
}
