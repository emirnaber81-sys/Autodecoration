#include "EditorBridge.hpp"
#include "Style.hpp"
#include <cmath>
#include <sstream>
#include <ctime>

using namespace geode::prelude;

namespace autodeco {

static bool isModOutput(GameObject* o, int layer) {
    return o->m_editorLayer == layer || o->m_editorLayer2 == layer;
}

Collected collectFromEditor(LevelEditorLayer* editor, int decoLayer) {
    Collected out;
    if (!editor || !editor->m_objects) return out;
    for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!obj) continue;
        if (isModOutput(obj, decoLayer)) continue; // our own previous output
        if (obj->m_isNoTouch) continue;            // pure decoration, not gameplay

        RawObject r;
        switch (obj->m_objectType) {
            case GameObjectType::Solid: r.kind = Kind::Block; break;
            case GameObjectType::Slope: r.kind = Kind::Slope; break;
            case GameObjectType::Hazard: r.kind = Kind::Hazard; break;
            default: continue;
        }
        r.id = obj->m_objectID;
        r.x = obj->getPositionX();
        r.y = obj->getPositionY();
        r.rot = obj->getRotation();
        r.sx = std::abs(obj->m_scaleX) < 0.001f ? 1.f : std::abs(obj->m_scaleX);
        r.sy = std::abs(obj->m_scaleY) < 0.001f ? 1.f : std::abs(obj->m_scaleY);
        r.flipX = obj->m_isFlipX;
        r.flipY = obj->m_isFlipY;
        out.raw.push_back(r);
        out.handles.push_back(obj);
    }
    return out;
}

int applyToEditor(LevelEditorLayer* editor, Collected const& src, GenResult const& gen) {
    if (!editor || gen.objects.empty()) return 0;

    auto all = CCArray::create();
    constexpr size_t kChunk = 400;
    for (size_t i = 0; i < gen.objects.size(); i += kChunk) {
        std::string chunk;
        for (size_t j = i; j < std::min(gen.objects.size(), i + kChunk); ++j) chunk += gen.objects[j];
        // noUndo = true here; ONE combined undo entry is added below.
        if (auto arr = editor->createObjectsFromString(chunk, true, true)) all->addObjectsFromArray(arr);
    }
    if (all->count() > 0) editor->addToUndoList(UndoObject::createWithArray(all, UndoCommand::Paste), false);

    for (auto idx : gen.hideIndices)
        if (idx < src.handles.size() && src.handles[idx]) src.handles[idx]->m_isHide = true;

    return static_cast<int>(all->count());
}

int removeGenerated(LevelEditorLayer* editor, int decoLayer) {
    if (!editor || !editor->m_objects) return 0;
    std::vector<GameObject*> victims;
    for (auto obj : CCArrayExt<GameObject*>(editor->m_objects))
        if (obj && isModOutput(obj, decoLayer)) victims.push_back(obj);
    for (auto v : victims) editor->removeObject(v, true);
    return static_cast<int>(victims.size());
}

int unhideOriginals(LevelEditorLayer* editor, int decoLayer) {
    if (!editor || !editor->m_objects) return 0;
    int n = 0;
    for (auto obj : CCArrayExt<GameObject*>(editor->m_objects)) {
        if (!obj || isModOutput(obj, decoLayer) || !obj->m_isHide) continue;
        obj->m_isHide = false;
        ++n;
    }
    return n;
}

GenOptions optionsFromSettings() {
    auto mod = Mod::get();
    GenOptions o;
    o.hideOriginals = mod->getSettingValue<bool>("hide-originals");
    o.useGlow = mod->getSettingValue<bool>("use-glow");
    o.maxObjects = static_cast<int>(mod->getSettingValue<int64_t>("max-objects"));
    o.editorLayer = static_cast<int>(mod->getSettingValue<int64_t>("editor-layer"));
    o.channelStart = static_cast<int>(mod->getSettingValue<int64_t>("channel-start"));
    o.zGlow = zLayerFromName(mod->getSettingValue<std::string>("z-glow"), o.zGlow);
    o.zFill = zLayerFromName(mod->getSettingValue<std::string>("z-fill"), o.zFill);
    o.zCrust = zLayerFromName(mod->getSettingValue<std::string>("z-accent"), o.zCrust);
    o.zEmber = zLayerFromName(mod->getSettingValue<std::string>("z-ember"), o.zEmber);
    o.zMountain = zLayerFromName(mod->getSettingValue<std::string>("z-mountain"), o.zMountain);
    o.zHazard = zLayerFromName(mod->getSettingValue<std::string>("z-hazard"), o.zHazard);
    o.zHazardGlow = o.zGlow;
    o.seed = static_cast<unsigned>(std::time(nullptr));

    // extra whitelist "1,2,3"
    std::vector<int> ids;
    std::stringstream ss(mod->getSettingValue<std::string>("extra-object-ids"));
    std::string tok;
    while (std::getline(ss, tok, ',')) {
        try { ids.push_back(std::stoi(tok)); } catch (...) {}
    }
    if (!ids.empty()) o.allowedExtraIds = ids;
    return o;
}

} // namespace autodeco
