# Animation Studio 2.0 compatibility and limitations

| Capability | Status |
| --- | --- |
| Native clip dictionaries | Read-only, supported decoded channels |
| Skeletal playback | Matching bone hashes; partial matches possible |
| Bone overrides | Manual hash substitution; no rest-pose retargeting |
| Quaternion sampling | Shortest-arc spherical interpolation |
| Timeline | Single character, multiple layers from one dictionary |
| Additive animation | Bind-pose-relative preview |
| Camera and exposure | Keyframed orbit preview |
| Scene files | Original .vwscene files with recovery copies |
| Facial animation | Native facial and morph semantics unverified |
| Blender interchange | Existing clothing GLB export only; animated GLB round trip unverified |
| Offline sequences | Not implemented |
| Native resource writing | Disabled |

Hair and accessory placement depends on the available skeleton and fitted geometry. Partial matches can deform or detach parts. Do not treat matching hashes as proof of full retargeting compatibility.
