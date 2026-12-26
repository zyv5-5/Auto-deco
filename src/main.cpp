#include <Geode/Geode.hpp>
#include <Geode/modify/EditorPauseLayer.hpp>
#include <cmath>
#include <set>
#include <tuple>

using namespace geode::prelude;

using Cell = std::pair<int, int>;

static Cell toCell(CCPoint p) {
    return { static_cast<int>(std::floor(p.x / 30.f)), static_cast<int>(std::floor(p.y / 30.f)) };
}

static std::tuple<int, int, int> decoKey(int id, CCPoint p) {
    return { id, static_cast<int>(std::round(p.x)), static_cast<int>(std::round(p.y)) };
}

class $modify(AutoDecoPause, EditorPauseLayer) {
    bool init(LevelEditorLayer* layer) {
        if (!EditorPauseLayer::init(layer)) return false;

        auto menu = CCMenu::create();
        menu->setID("auto-deco-menu"_spr);
        auto btn = CCMenuItemSpriteExtra::create(
            ButtonSprite::create("Auto Deco"), this,
            menu_selector(AutoDecoPause::onAutoDeco)
        );
        menu->addChild(btn);
        auto win = CCDirector::get()->getWinSize();
        menu->setPosition({ win.width / 2.f, 30.f });
        this->addChild(menu, 100);
        return true;
    }

    void onAutoDeco(CCObject*) {
        auto editor = m_editorLayer;
        auto selected = editor->m_editorUI->getSelectedObjects();
        if (!selected || selected->count() == 0) {
            FLAlertLayer::create("Auto Deco", "Pilih dulu blok yang mau didekorasi.", "OK")->show();
            return;
        }

        int edgeID = Mod::get()->getSettingValue<int64_t>("edge-id");
        float offset = static_cast<float>(Mod::get()->getSettingValue<int64_t>("edge-offset"));
        int extraID = Mod::get()->getSettingValue<int64_t>("extra-id");
        int chance = Mod::get()->getSettingValue<int64_t>("extra-chance");

        // Catat semua blok solid dan deco yang sudah ada
        std::set<Cell> solids;
        std::set<std::tuple<int, int, int>> existing;
        for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
            if (obj->m_objectType == GameObjectType::Solid) solids.insert(toCell(obj->getPosition()));
            existing.insert(decoKey(obj->m_objectID, obj->getPosition()));
        }

        // Salin posisi dulu, karena createObject mengubah daftar objek
        std::vector<CCPoint> blocks;
        for (auto obj : CCArrayExt<GameObject*>(selected)) {
            if (obj->m_objectType == GameObjectType::Solid) blocks.push_back(obj->getPosition());
        }

        struct Side { int dx, dy; float rotation; };
        const Side sides[] = { {0, 1, 0.f}, {1, 0, 90.f}, {0, -1, 180.f}, {-1, 0, 270.f} };

        int placed = 0;
        auto place = [&](int id, CCPoint pos, float rotation) {
            if (!existing.insert(decoKey(id, pos)).second) return;
            if (auto deco = editor->createObject(id, pos, false)) {
                deco->setRotation(rotation);
                placed++;
            }
        };

        for (auto pos : blocks) {
            auto cell = toCell(pos);
            for (auto const& s : sides) {
                if (solids.count({ cell.first + s.dx, cell.second + s.dy })) continue;
                place(edgeID, { pos.x + s.dx * offset, pos.y + s.dy * offset }, s.rotation);

                // Deco tambahan hanya di atas blok
                if (s.dy == 1 && extraID > 0 && std::rand() % 100 < chance) {
                    place(extraID, { pos.x, pos.y + 30.f }, 0.f);
                }
            }
        }

        auto msg = fmt::format("{} deco ditambahkan.", placed);
        FLAlertLayer::create("Auto Deco", msg.c_str(), "OK")->show();
    }
};
