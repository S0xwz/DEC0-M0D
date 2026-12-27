#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <cmath>
#include <set>
#include <tuple>

using namespace geode::prelude;

class $modify(DecoPauseLayer, EditorPauseLayer) {
    bool init(LevelEditorLayer* editor) {
        if (!EditorPauseLayer::init(editor)) return false;

        auto button = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Dekoruj"), this,
            menu_selector(DecoPauseLayer::onDecorate)
        );
        auto menu = CCMenu::create();
        menu->addChild(button);
        menu->setPosition({ CCDirector::get()->getWinSize().width / 2, 30.f });
        this->addChild(menu, 100);
        return true;
    }

    void onDecorate(CCObject*) {
        std::set<std::pair<int, int>> solid;
        std::set<std::tuple<int, int, int>> glow; // kolumna, wiersz, obrot

        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            auto p = obj->getPosition();
            int x = static_cast<int>(std::floor(p.x / 30.f));
            int y = static_cast<int>(std::floor(p.y / 30.f));
            if (obj->m_objectID == 503) {
                int rot = (static_cast<int>(std::lround(obj->getRotation())) + 360) % 360;
                glow.insert({ x, y, rot });
            }
            else if (obj->m_objectType == GameObjectType::Solid) {
                solid.insert({ x, y });
            }
        }

        // gora, prawo, dol, lewo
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
                if (obj) {
                    obj->setRotation(static_cast<float>(s[2]));
                    added++;
                }
            }
        }

        FLAlertLayer::create(
            "Dekorator", fmt::format("Dodano {} dekoracji.", added), "OK"
        )->show();
    }
};
