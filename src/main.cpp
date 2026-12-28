#include <Geode/Geode.hpp>
#include <Geode/modify/GJBaseGameLayer.hpp>
#include <Geode/modify/CCMouseDispatcher.hpp>

using namespace geode::prelude;

namespace {
    int g_queuedClicks = 0;
    int g_timerFrames = 0;
    bool g_isHolding = false;
}

class $modify(ScrollMouseDispatcher, CCMouseDispatcher) {
    bool dispatchScrollMSG(float y, float x) {
        if (Mod::get()->getSettingValue<bool>("enabled")) {
            if (auto* gameLayer = GJBaseGameLayer::get()) {
                bool isEditor = typeinfo_cast<LevelEditorLayer*>(gameLayer) != nullptr;
                bool allowEditor = Mod::get()->getSettingValue<bool>("work-in-editor");

                if (!isEditor || (allowEditor && gameLayer->m_playbackMode == PlaybackMode::Playing)) {
                    if (std::abs(y) > 0.01f) {
                        g_queuedClicks++;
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
                g_isHolding = false;
            }
            g_queuedClicks = 0;
            g_timerFrames = 0;
            return;
        }

        int holdFrames = static_cast<int>(Mod::get()->getSettingValue<int64_t>("hold-frames"));
        int releaseFrames = static_cast<int>(Mod::get()->getSettingValue<int64_t>("release-frames"));

        if (g_timerFrames > 0) {
            g_timerFrames--;
            if (g_timerFrames == 0) {
                if (g_isHolding) {
                    this->handleButton(false, 1, true);
                    g_isHolding = false;
                    g_timerFrames = releaseFrames;
                }
            }
            return;
        }

        if (!g_isHolding && g_queuedClicks > 0) {
            g_queuedClicks--;
            this->handleButton(true, 1, true);
            g_isHolding = true;
            g_timerFrames = holdFrames;
        }
    }

    void resetLevelVariables() {
        GJBaseGameLayer::resetLevelVariables();
        g_queuedClicks = 0;
        g_timerFrames = 0;
        g_isHolding = false;
    }
};
