#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <cmath>
#include <set>
#include <tuple>

using namespace geode::prelude;

struct Theme { const char* name; ccColor3B bg; ccColor3B glow; };

static const Theme THEMES[5] = {
    { "TS2",       {0, 0, 0},    {255, 255, 255} },
    { "KOCMOC",    {5, 8, 35},   {120, 200, 255} },
    { "Andromeda", {30, 5, 45},  {255, 110, 220} },
    { "Grief",     {30, 30, 30}, {170, 170, 170} },
    { "Society",   {0, 0, 0},    {255, 40, 40} },
};

class $modify(DecoPauseLayer, EditorPauseLayer) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorPauseLayer::init(editor)) return false;

        auto menu = CCMenu::create();
        menu->setPosition({ CCDirector::get()->getWinSize().width / 2, 25.f });
        for (int i = 0; i < 5; i++) {
            auto button = CCMenuItemSpriteExtra::create(
                ButtonSprite::create(THEMES[i].name), this,
                menu_selector(DecoPauseLayer::onDecorate)
            );
            button->setScale(0.55f);
            button->m_baseScale = 0.55f;
            button->setTag(i);
            button->setPosition({ (i - 2) * 75.f, 0.f });
            menu->addChild(button);
        }
        this->addChild(menu, 100);
        return true;
    }

    void setColor(int channel, ccColor3B color) {
        auto action = m_editorLayer->m_effectManager->getColorAction(channel);
        if (!action) return;
        action->m_color = color;
        action->m_fromColor = color;
        action->m_toColor = color;
    }

    void onDecorate(CCObject* sender) {
        auto const& theme = THEMES[sender->getTag()];
        setColor(1000, theme.bg);   // tlo
        setColor(1001, theme.bg);   // ziemia
        setColor(1, theme.glow);    // obrysy

        std::set<std::pair<int, int>> solid;
        std::set<std::tuple<int, int, int>> glow;
        bool hasSpace = false;
        int maxX = 0, maxY = 0;

        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            auto p = obj->getPosition();
            int x = static_cast<int>(std::floor(p.x / 30.f));
            int y = static_cast<int>(std::floor(p.y / 30.f));
            if (obj->m_objectID >= 137 && obj->m_objectID <= 139) hasSpace = true;
            if (obj->m_objectID == 503) {
                int rot = (static_cast<int>(std::lround(obj->getRotation())) + 360) % 360;
                glow.insert({ x, y, rot });
            }
            else if (obj->m_objectType == GameObjectType::Solid) {
                solid.insert({ x, y });
                if (x > maxX) maxX = x;
                if (y > maxY) maxY = y;
            }
        }

        const int sides[4][3] = { {0, 1, 0}, {1, 0, 90}, {0, -1, 180}, {-1, 0, 270} };
        int added = 0;

        for (auto [x, y] : solid) {
            for (auto& s : sides) {
                int nx = x + s[0], ny = y + s[1];
                if (ny < 0 || solid.count({ nx, ny })) continue;
                if (!glow.insert({ nx, ny, s[2] }).second) continue;

                auto obj = m_editorLayer->createObject(
                    503, { nx * 30.f + 15.f, ny * 30.f + 15.f }, false
                );
                if (!obj) continue;
                obj->setRotation(static_cast<float>(s[2]));
                if (obj->m_baseColor) obj->m_baseColor->m_colorID = 1;
                added++;
            }
        }

        auto space = [&](int id, float x, float y, float scale) {
            auto obj = m_editorLayer->createObject(id, { x, y }, false);
            if (!obj) return;
            obj->updateCustomScaleX(scale);
            obj->updateCustomScaleY(scale);
            obj->m_zLayer = ZLayer::B3;
            if (obj->m_baseColor) obj->m_baseColor->m_colorID = 1;
            added++;
        };

        if (!hasSpace && !solid.empty()) {
            float sky = (maxY + 4) * 30.f;
            for (int x = 0, n = 0; x <= maxX; x += 3, n++) {
                space(139, x * 30.f + 15.f, sky + (n * 7 % 5) * 30.f, 0.2f);
                if (n % 4 == 0) space(137 + (n / 4) % 2, x * 30.f + 15.f, sky + 60.f, 1.5f);
            }
        }

        FLAlertLayer::create(
            "Dekorator",
            fmt::format("{}: dodano {} dekoracji.", theme.name, added),
            "OK"
        )->show();
    }
};
