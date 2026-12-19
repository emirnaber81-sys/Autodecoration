#pragma once
#include <Geode/Geode.hpp>
#include "Generator.hpp"
#include "Types.hpp"
#include <vector>

namespace autodeco {

struct Collected {
    std::vector<RawObject> raw;
    std::vector<GameObject*> handles; // same indexing as raw
};

/// Reads gameplay objects (blocks, slopes, hazards) from the live editor.
Collected collectFromEditor(LevelEditorLayer* editor, int decoEditorLayer);

/// Creates the generated objects in the editor (undo-able) and hides the originals if requested.
/// Returns the number of created objects.
int applyToEditor(LevelEditorLayer* editor, Collected const& src, GenResult const& gen);

/// Deletes every object that lives on the mod's editor layer. Returns the number removed.
int removeGenerated(LevelEditorLayer* editor, int decoEditorLayer);

/// Clears the "Hide" flag on every hidden object that is not mod output. Returns the number changed.
int unhideOriginals(LevelEditorLayer* editor, int decoEditorLayer);

GenOptions optionsFromSettings();

} // namespace autodeco
