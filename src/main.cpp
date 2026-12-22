#include <Geode/Geode.hpp>
#include <Geode/ui/OverlayManager.hpp>
#include <algorithm>
#include <random>

using namespace geode::prelude;

// true with the given percent chance (2.0 = 2%)
static bool roll(double percent) {
    static std::mt19937 rng{std::random_device{}()};
    return std::uniform_real_distribution<double>(0.0, 100.0)(rng) < percent;
}

class Troll : public CCObject {
    Ref<CCMenu> m_menu;

public:
    void tick(float) {
        if (roll(2.0)) showCrashButton();

        if (roll(2.0)) {
            if (auto play = PlayLayer::get()) play->onQuit();
        }

        if (roll(0.33)) {
            auto stats = GameStatsManager::sharedState();
            int orbs = stats->getStat("14"); // "14" = current mana orbs
            stats->setStat("14", std::max(0, orbs - 100));
        }
    }

    void showCrashButton() {
        if (m_menu && m_menu->getParent()) return; // one at a time

        auto win = CCDirector::get()->getWinSize();
        static std::mt19937 rng{std::random_device{}()};
        std::uniform_real_distribution<float> x(70.f, win.width - 70.f);
        std::uniform_real_distribution<float> y(30.f, win.height - 30.f);

        auto button = CCMenuItemExt::createSpriteExtra(
            ButtonSprite::create("DO NOT CLICK"),
            [](auto) {
                log::info("Useless button clicked, crashing on purpose");
                *static_cast<volatile int*>(nullptr) = 0;
            }
        );
        button->setPosition({x(rng), y(rng)});

        m_menu = CCMenu::create();
        m_menu->setPosition({0.f, 0.f});
        m_menu->setTouchPriority(-1000);
        m_menu->addChild(button);
        OverlayManager::get()->addChild(m_menu);

        // the cursor is normally hidden during levels on PC
        GEODE_DESKTOP(PlatformToolbox::showCursor();)

        // disappears after 8 seconds
        m_menu->runAction(CCSequence::create(
            CCDelayTime::create(8.f),
            CCRemoveSelf::create(),
            nullptr
        ));
    }
};

$on_game(Loaded) {
    static auto troll = new Troll(); // lives for the whole session
    CCScheduler::get()->scheduleSelector(
        schedule_selector(Troll::tick), troll, 10.f, false
    );
}
