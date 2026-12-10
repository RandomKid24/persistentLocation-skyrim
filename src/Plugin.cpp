#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <Windows.h>

#include <algorithm>
#include <atomic>
#include <chrono>
#include <filesystem>
#include <thread>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <unordered_set>

#include "SKSEMenuFramework.h"  // optional in-game menu (SKSE Menu Framework), used only if installed

namespace
{
    constexpr std::uint32_t kRecordType = 'LHUD';
    constexpr std::uint32_t kRecordVersion = 1;
    constexpr std::uint32_t kUniqueID = 'LHUD';

    struct Settings
    {
        bool  showLabel = true;           // persistent top-right label (needs Interface/LocationHUD.swf)
        int   discoveryNotifications = 2; // 0 off, 1 new only, 2 new + revisits
        bool  suppressRepeats = true;
        bool  rememberVisited = true;
        float marginX = 48.0f;
        float marginY = 42.0f;
        float textSize = 22.0f;
        bool  background = false;
        int   bgOpacity = 50;             // percent
        bool  hideInCombat = false;
        bool  hideWhileSneaking = false;
        int   dimAfterSeconds = 8;        // 0 = never dim
        int   dimOpacity = 35;            // percent, used after dimming
        bool  showCleared = true;         // "Cleared" tag under dungeon names
        bool  showIcon = true;            // map-marker icon beside the name (SkyUI's Interface/skyui/mapmarkerart.swf)
        bool  showHold = true;            // hold / region under the name ("The Rift")
        bool  showInterior = true;        // building name under the name when you are inside
        int   stylePreset = 0;            // 0 custom, 1 minimal, 2 banner, 3 vanilla-like (see ApplyPreset)
    } g_settings;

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
            s.background = true; s.bgOpacity = 70; s.showIcon = true; s.showHold = true; s.showInterior = true; s.showCleared = true;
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
            const auto eq = line.find('=');
            if (eq == std::string::npos || line.starts_with(';')) {
                continue;
            }
            const auto  key = line.substr(0, eq);
            const char* v = line.c_str() + eq + 1;
            const int   i = std::atoi(v);
            const float x = static_cast<float>(std::atof(v));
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
            } else if (key == "bSuppressRepeatedCellUpdates") {
                g_settings.suppressRepeats = i != 0;
            } else if (key == "bRememberVisitedLocations") {
                g_settings.rememberVisited = i != 0;
            } else if (key == "fMarginX") {
                g_settings.marginX = x;
            } else if (key == "fMarginY") {
                g_settings.marginY = x;
            } else if (key == "fTextSize") {
                g_settings.textSize = x;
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
            }
        }
    }

    void LoadSettings()
    {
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
          << "bSuppressRepeatedCellUpdates=" << g_settings.suppressRepeats << "\n"
          << "bRememberVisitedLocations=" << g_settings.rememberVisited << "\n"
          << "fMarginX=" << g_settings.marginX << "\n"
          << "fMarginY=" << g_settings.marginY << "\n"
          << "fTextSize=" << g_settings.textSize << "\n"
          << "bShowBackground=" << g_settings.background << "\n"
          << "iBackgroundOpacity=" << g_settings.bgOpacity << "\n"
          << "bHideInCombat=" << g_settings.hideInCombat << "\n"
          << "bHideWhileSneaking=" << g_settings.hideWhileSneaking << "\n"
          << "iDimAfterSeconds=" << g_settings.dimAfterSeconds << "\n"
          << "iDimOpacity=" << g_settings.dimOpacity << "\n"
          << "bShowClearedTag=" << g_settings.showCleared << "\n";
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
        movie->SetVariable("_root.LHUD_marginX", RE::GFxValue(static_cast<double>(g_settings.marginX)), VT::kNormal);
        movie->SetVariable("_root.LHUD_marginY", RE::GFxValue(static_cast<double>(g_settings.marginY)), VT::kNormal);
        movie->SetVariable("_root.LHUD_size", RE::GFxValue(static_cast<double>(g_settings.textSize)), VT::kNormal);
        movie->SetVariable("_root.LHUD_bg", RE::GFxValue(g_settings.background ? 1.0 : 0.0), VT::kNormal);
        movie->SetVariable("_root.LHUD_bgAlpha", RE::GFxValue(static_cast<double>(g_settings.bgOpacity)), VT::kNormal);
        movie->SetVariable("_root.LHUD_hide", RE::GFxValue(g_hide ? 1.0 : 0.0), VT::kNormal);
        movie->SetVariable("_root.LHUD_dimDelay", RE::GFxValue(static_cast<double>(g_settings.dimAfterSeconds)), VT::kNormal);
        movie->SetVariable("_root.LHUD_dimAlpha", RE::GFxValue(static_cast<double>(g_settings.dimOpacity)), VT::kNormal);
        movie->SetVariable("_root.LHUD_icon", RE::GFxValue(g_settings.showIcon ? static_cast<double>(g_icon) : 0.0), VT::kNormal);
        movie->SetVariable("_root.LHUD_sub", g_sub.c_str(), VT::kNormal);
        movie->SetVariable("_root.LHUD_name", g_currentName.c_str(), VT::kNormal);
        movie->SetVariable("_root.LHUD_seq", RE::GFxValue(g_seq), VT::kNormal);
    }

    void SetCurrentName(std::string a_name, const RE::BGSLocation* a_loc)
    {
        g_currentLocID = a_loc ? a_loc->GetFormID() : 0;
        g_sub = BuildSub(a_loc, a_name);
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
                Notify("Discovered: " + name);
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
        const auto* player = RE::PlayerCharacter::GetSingleton();
        if (!player) {
            return;
        }
        const bool hide = (g_settings.hideInCombat && player->IsInCombat()) ||
                          (g_settings.hideWhileSneaking && player->IsSneaking());
        const auto* loc = g_currentLocID ? RE::TESForm::LookupByID<RE::BGSLocation>(g_currentLocID) : nullptr;
        auto        sub = BuildSub(loc, g_currentName);  // also catches walking into a building that shares the location
        if (hide != g_hide || sub != g_sub) {
            g_hide = hide;
            g_sub = std::move(sub);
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
        changed |= SliderFloat("Distance from right edge", &s.marginX, -200.0f, 600.0f, "%.0f");
        changed |= SliderFloat("Distance from top edge", &s.marginY, -200.0f, 400.0f, "%.0f");
        changed |= SliderFloat("Text size", &s.textSize, 12.0f, 48.0f, "%.0f");
        changed |= Checkbox("Background banner behind label", &s.background);
        changed |= SliderInt("Background opacity (%)", &s.bgOpacity, 0, 100);
        changed |= Checkbox("Show \"Cleared\" under cleared dungeons", &s.showCleared);

        SeparatorText("Fading");
        changed |= SliderInt("Dim after (seconds, 0 = never)", &s.dimAfterSeconds, 0, 60);
        changed |= SliderInt("Dimmed opacity (%)", &s.dimOpacity, 0, 100);
        changed |= Checkbox("Hide in combat", &s.hideInCombat);
        changed |= Checkbox("Hide while sneaking", &s.hideWhileSneaking);

        SeparatorText("Popups");
        if (g_popupModPresent) {
            TextDisabled("Dynamic Location Popups detected: our popups are off.");
        }
        changed |= SliderInt("0 = off, 1 = new only, 2 = new + visited", &s.discoveryNotifications, 0, 2);
        changed |= Checkbox("Don't repeat the same name twice in a row", &s.suppressRepeats);
        changed |= Checkbox("Remember visited locations in saves", &s.rememberVisited);

        if (changed) {
            if (!presetClicked) {
                s.stylePreset = 0;  // any manual change = custom
            }
            SaveUserSettings();
            SKSE::GetTaskInterface()->AddTask(PushToHUD);
        }
    }

    void OnRevert(SKSE::SerializationInterface*)
    {
        g_visited.clear();
        g_lastShown.clear();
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
