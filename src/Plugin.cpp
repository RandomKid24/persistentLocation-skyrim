#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <spdlog/sinks/basic_file_sink.h>
#include <Windows.h>

#include <algorithm>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <unordered_set>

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
    } g_settings;

    std::unordered_set<RE::FormID> g_visited;
    std::string                    g_lastShown;     // last popup text, for repeat suppression
    std::string                    g_currentName;   // what the persistent label shows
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

    // Tiny "key=value" reader; unknown keys and ';' comments are ignored.
    void LoadSettings()
    {
        std::ifstream f("Data/SKSE/Plugins/LocationHUD.ini");
        std::string   line;
        while (std::getline(f, line)) {
            const auto eq = line.find('=');
            if (eq == std::string::npos || line.starts_with(';')) {
                continue;
            }
            const auto  key = line.substr(0, eq);
            const char* v = line.c_str() + eq + 1;
            if (key == "bShowCurrentLocation") {
                g_settings.showLabel = std::atoi(v) != 0;
            } else if (key == "iDiscoveryNotifications") {
                g_settings.discoveryNotifications = std::clamp(std::atoi(v), 0, 2);
            } else if (key == "bSuppressRepeatedCellUpdates") {
                g_settings.suppressRepeats = std::atoi(v) != 0;
            } else if (key == "bRememberVisitedLocations") {
                g_settings.rememberVisited = std::atoi(v) != 0;
            } else if (key == "fMarginX") {
                g_settings.marginX = static_cast<float>(std::atof(v));
            } else if (key == "fMarginY") {
                g_settings.marginY = static_cast<float>(std::atof(v));
            } else if (key == "fTextSize") {
                g_settings.textSize = static_cast<float>(std::atof(v));
            }
        }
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
        movie->SetVariable("_root.LHUD_name", g_currentName.c_str(), VT::kNormal);
        movie->SetVariable("_root.LHUD_seq", RE::GFxValue(g_seq), VT::kNormal);
    }

    void SetCurrentName(std::string a_name)
    {
        if (a_name == g_currentName) {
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

            SetCurrentName(name);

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
        if (a_message->type == SKSE::MessagingInterface::kDataLoaded) {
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
                    SetCurrentName(ResolveName(player->GetCurrentLocation()));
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
