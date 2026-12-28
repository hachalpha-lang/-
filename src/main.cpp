#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCMouseDispatcher.hpp>
#include <chrono>
#include <algorithm>
#include <cmath>

using namespace geode::prelude;
using Clock = std::chrono::steady_clock;

namespace {
    int g_queuedClicks = 0;
    bool g_isHolding = false;
    Clock::time_point g_stateEndTime = Clock::now();
    Clock::time_point g_lastScrollTime = Clock::now();

    void resetState() {
        g_queuedClicks = 0;
        g_isHolding = false;
        g_stateEndTime = Clock::now();
    }
}

class $modify(ScrollMouseDispatcher, CCMouseDispatcher) {
    bool dispatchScrollMSG(float y, float x) {
        if (Mod::get()->getSettingValue<bool>("enabled")) {
            if (auto* gameLayer = GJBaseGameLayer::get()) {
                bool isEditor = typeinfo_cast<LevelEditorLayer*>(gameLayer) != nullptr;
                bool allowEditor = Mod::get()->getSettingValue<bool>("work-in-editor");

                if (!isEditor || (allowEditor && gameLayer->m_playbackMode == PlaybackMode::Playing)) {
                    if (std::abs(y) > 0.01f) {
                        if (g_queuedClicks < 3) {
                            g_queuedClicks++;
                        }
                        g_lastScrollTime = Clock::now();
                        return true;
                    }
                }
            }
        }
        return CCMouseDispatcher::dispatchScrollMSG(y, x);
    }
};

class $modify(ScrollGameLayer, GJBaseGameLayer) {
    void update(float dt) {
        GJBaseGameLayer::update(dt);

        if (!Mod::get()->getSettingValue<bool>("enabled")) {
            if (g_isHolding) {
                this->handleButton(false, 1, true);
            }
            resetState();
            return;
        }

        auto now = Clock::now();
        int holdMs = static_cast<int>(Mod::get()->getSettingValue<int64_t>("hold-ms"));
        int releaseMs = static_cast<int>(Mod::get()->getSettingValue<int64_t>("release-ms"));
        int cycleMs = holdMs + releaseMs;

        // Очищаем остаток очереди, если колесико остановилось дольше чем на 1.5 цикла + 25 мс
        auto idleMs = std::chrono::duration_cast<std::chrono::milliseconds>(now - g_lastScrollTime).count();
        if (!g_isHolding && g_queuedClicks > 0 && idleMs > (cycleMs * 3 / 2 + 25)) {
            g_queuedClicks = 0;
        }

        if (now < g_stateEndTime) {
            return;
        }

        // Защита от накопления дрифта, если игра фризанула дольше чем на один цикл
        if (now - g_stateEndTime > std::chrono::milliseconds(cycleMs)) {
            g_stateEndTime = now;
        }

        if (g_isHolding) {
            this->handleButton(false, 1, true);
            g_isHolding = false;
            g_stateEndTime += std::chrono::milliseconds(releaseMs);
        } else if (g_queuedClicks > 0) {
            g_queuedClicks--;
            this->handleButton(true, 1, true);
            g_isHolding = true;
            g_stateEndTime += std::chrono::milliseconds(holdMs);
        }
    }

    void resetLevelVariables() {
        GJBaseGameLayer::resetLevelVariables();
        resetState();
    }
};
