#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <cmath>
#include <set>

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
        using Cell = std::pair<int, int>; // (kolumna, wiersz)
        std::set<Cell> taken, solid, glow;

        for (auto obj : CCArrayExt<GameObject*>(m_editorLayer->m_objects)) {
            auto p = obj->getPosition();
            Cell c {
                static_cast<int>(std::floor(p.x / 30.f)),
                static_cast<int>(std::floor(p.y / 30.f))
            };
            if (obj->m_objectID == 503) { glow.insert(c); continue; }
            taken.insert(c);
            if (obj->m_objectType == GameObjectType::Solid) solid.insert(c);
        }

        int added = 0;
        auto create = [&](int id, Cell c) {
            CCPoint pos { c.first * 30.f + 15.f, c.second * 30.f + 15.f };
            if (m_editorLayer->createObject(id, pos, false)) added++;
        };
        auto place = [&](int id, Cell c) {
            if (c.second >= 0 && taken.insert(c).second) create(id, c);
        };

        for (auto [x, y] : solid) {
            // poczatek platformy = brak bloku po lewej
            if (solid.count({ x - 1, y })) continue;

            int end = x;
            while (solid.count({ end + 1, y })) end++;

            for (int i = x; i <= end; i++) {
                Cell above { i, y + 1 };
                if (solid.count(above)) continue;

                if (!glow.count(above)) create(503, above);

                if (i == x || i == end) place(15, above);
                else if ((i - x) % 4 == 0 && end - i >= 2) place(17, above);
            }

            // lancuchy pod koncami platformy
            for (int edge : { x, end }) {
                place(41, { edge, y - 1 });
            }
        }

        FLAlertLayer::create(
            "Dekorator", fmt::format("Dodano {} dekoracji.", added), "OK"
        )->show();
    }
};
