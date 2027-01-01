// The Clothes mode: a character of the game, the list of everything there is to wear beside it, and the way out of the program for a
// garment or the whole outfit (GLB with its colours baked).
#pragma once
#include <memory>
#include <string>

#include "native_mesh.h"
#include "rig.h"
#include <functional>
#include "world_index.h"

namespace clothes {
using PoseProvider = std::function<std::vector<rig::M4>(const rig::Skeleton&)>;
void SetPoseProvider(PoseProvider provider);
struct PreviewCamera { float yaw,pitch,distance,fov,exposure; float target[3]; };
PreviewCamera GetPreviewCamera();
void SetPreviewCamera(const PreviewCamera& camera);
void Draw(float height, const std::shared_ptr<NativeMeshes>& meshes, const world_index::Paths& paths);      // the three panels
void CommandLine(const std::wstring& person, const std::wstring& outfit, const std::wstring& wear, const std::wstring& cam, const std::wstring& save);
bool Busy();                     // still reading something it is about to draw
void Shutdown();
}
