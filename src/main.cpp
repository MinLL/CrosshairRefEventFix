// Crosshair Ref Event Fix
//
// While the player's Activate control is disabled (Game.DisablePlayerControls with abActivate, as in
// the Helgen intro and other scripted scenes), the engine clears the crosshair target and asks for
// a crosshair refresh on every frame. SKSE raises its crosshair event on each refresh, so every
// script registered with RegisterForCrosshairRef receives OnCrosshairRefChange(None) once per
// frame. The Papyrus VM cannot keep up, the calls pile up as suspended stacks, and the log fills
// with "Suspended stack count is over our warning threshold, dumping stacks".
//
// Current SKSE64 for Skyrim 1.6 drops "multiple null objects in a row" itself. SKSE64 2.0.20 for
// Skyrim SE 1.5.97 does not. This plugin does the same from outside: a sink at the front of SKSE's
// crosshair event source that stops an empty event when the one before it was empty too.
// Everything else passes through untouched.

namespace
{
    // A run of dropped events at least this long is written to the log (about two seconds of frames).
    constexpr std::uint32_t kRunWorthLogging = 120;

    class RepeatedEmptyCrosshairFilter final : public RE::BSTEventSink<SKSE::CrosshairRefEvent>
    {
    public:
        static RepeatedEmptyCrosshairFilter& Get()
        {
            static RepeatedEmptyCrosshairFilter instance;
            return instance;
        }

        // The next empty event is delivered again, so a loaded game starts from a known state.
        void Reset() noexcept
        {
            m_lastWasEmpty.store(false);
            m_droppedInRun.store(0);
        }

        RE::BSEventNotifyControl ProcessEvent(const SKSE::CrosshairRefEvent* a_event,
                                              RE::BSTEventSource<SKSE::CrosshairRefEvent>*) override
        {
            if (!a_event) {
                return RE::BSEventNotifyControl::kContinue;
            }

            const bool empty = !a_event->crosshairRef;
            const bool lastWasEmpty = m_lastWasEmpty.exchange(empty);

            if (empty && lastWasEmpty) {
                if (++m_droppedInRun == kRunWorthLogging) {
                    logger::info("The game is refreshing an empty crosshair every frame: dropping the repeats");
                }
                // Stops this one event for the sinks after this one, SKSE's Papyrus sink among them.
                return RE::BSEventNotifyControl::kStop;
            }

            if (const auto dropped = m_droppedInRun.exchange(0); dropped >= kRunWorthLogging) {
                logger::info("Dropped {} repeated empty crosshair events", dropped);
            }
            return RE::BSEventNotifyControl::kContinue;
        }

    private:
        RepeatedEmptyCrosshairFilter() = default;

        std::atomic<bool>          m_lastWasEmpty{ false };
        std::atomic<std::uint32_t> m_droppedInRun{ 0 };
    };

    void OnSkseMessage(SKSE::MessagingInterface::Message* a_message)
    {
        if (!a_message) {
            return;
        }

        switch (a_message->type) {
        case SKSE::MessagingInterface::kDataLoaded:
            // By now SKSE and the plugins that registered while loading are in the list; the front
            // of it is ahead of all of them.
            if (auto* source = SKSE::GetCrosshairRefEventSource()) {
                source->PrependEventSink(&RepeatedEmptyCrosshairFilter::Get());
                logger::info("Filtering repeated empty crosshair events");
            } else {
                logger::error("SKSE gave no crosshair event source: the plugin stays idle");
            }
            break;
        case SKSE::MessagingInterface::kPreLoadGame:
        case SKSE::MessagingInterface::kNewGame:
            RepeatedEmptyCrosshairFilter::Get().Reset();
            break;
        default:
            break;
        }
    }
}

SKSEPluginLoad(const SKSE::LoadInterface* a_skse)
{
    // Also opens the log: Documents/My Games/Skyrim Special Edition/SKSE/CrosshairRefEventFix.log
    SKSE::Init(a_skse);
    spdlog::flush_on(spdlog::level::info);
    logger::info("CrosshairRefEventFix {} loaded", PLUGIN_VERSION);

    if (!SKSE::GetMessagingInterface()->RegisterListener(OnSkseMessage)) {
        logger::error("Could not register for SKSE messages");
        return false;
    }
    return true;
}
