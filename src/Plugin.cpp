#include <RE/Skyrim.h>
#include <SKSE/SKSE.h>
#include <spdlog/sinks/basic_file_sink.h>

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
        int  discoveryNotifications = 2;  // 0 off, 1 new only, 2 new + revisits
        bool suppressRepeats = true;
        bool rememberVisited = true;
    } g_settings;

    std::unordered_set<RE::FormID> g_visited;
    std::string                    g_lastShown;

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
            const auto key = line.substr(0, eq);
            const auto val = std::atoi(line.c_str() + eq + 1);
            if (key == "iDiscoveryNotifications") {
                g_settings.discoveryNotifications = std::clamp(val, 0, 2);
            } else if (key == "bSuppressRepeatedCellUpdates") {
                g_settings.suppressRepeats = val != 0;
            } else if (key == "bRememberVisitedLocations") {
                g_settings.rememberVisited = val != 0;
            }
        }
        SKSE::log::info("Settings: notifications={} suppressRepeats={} remember={}",
            g_settings.discoveryNotifications, g_settings.suppressRepeats, g_settings.rememberVisited);
    }

    void Notify(std::string a_text)
    {
        // HUD messages must be queued from the game's main thread.
        SKSE::GetTaskInterface()->AddTask([text = std::move(a_text)] {
            RE::SendHUDMessage::ShowHUDMessage(text.c_str());
        });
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
            if (!a_event || !a_event->actor || !a_event->actor->IsPlayerRef() ||
                g_settings.discoveryNotifications == 0) {
                return RE::BSEventNotifyControl::kContinue;
            }

            const auto* loc = a_event->newLoc;
            std::string name;
            bool        isNew = false;

            if (loc && loc->GetName() && *loc->GetName()) {
                name = loc->GetName();
                isNew = g_visited.insert(loc->GetFormID()).second;
            } else if (const auto* player = RE::PlayerCharacter::GetSingleton()) {
                // Wilderness: no BGSLocation, fall back to the worldspace name.
                // Never recorded as "new".
                if (const auto* ws = player->GetWorldspace(); ws && ws->GetName()) {
                    name = ws->GetName();
                }
            }

            if (name.empty() || (g_settings.suppressRepeats && name == g_lastShown)) {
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
        if (a_message && a_message->type == SKSE::MessagingInterface::kDataLoaded) {
            RE::ScriptEventSourceHolder::GetSingleton()->AddEventSink(LocationSink::GetSingleton());
            SKSE::log::info("Location event sink registered.");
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
