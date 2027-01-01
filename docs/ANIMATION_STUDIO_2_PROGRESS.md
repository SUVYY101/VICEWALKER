# Animation Studio 2.0 progress and recovery

Baseline was private r9, with 22 passing suites. The local candidate extends the existing animation workspace and keeps native archives read-only.

Implemented: shortest-arc rotation sampling, layered and additive previews, scene transport, camera and exposure keys, original scene persistence and recovery copies, manual hash mapping, clip search and session favorites/recent, and root translation control.

The current build has a new studio timeline regression suite. See ANIMATION_STUDIO_2_VALIDATION.md for results and outstanding checks.

Remaining work includes rest-pose-aware retargeting, facial format verification, multi-actor and prop scenes, weather and audio tracks, animated Blender interchange, offline sequence capture, extended soak testing and controlled visual comparisons. The candidate is not a complete production release.
