# Animation Studio 2.0 validation

Windows x64 Release build completed. CTest passed 23/23 suites, including the new scene timeline tests and Rust native decoder tests.

A bounded native preview probe launched 20 character configurations independently using the same available clip. Every probe reported 96 matched and 3 unresolved channels. This is a hash-match check. It does not establish correct retargeting, outfit deformation, or visual compatibility for all clips.

The actual application screenshot is in images/animation-studio-2-preview.png. It shows the original scene timeline and one loaded character. The displayed shirt has a visible artifact, so this capture does not establish material or skinning parity.

The compatibility probe covered one clip per character. Interactive switching, multi-actor scenes, Blender round trips, device removal testing and full GPU resource lifetime tracking remain unverified. See the limitations document for unsupported features.

See [stability](ANIMATION_STUDIO_2_STABILITY.md) for the bounded playback run and its limitations. The [12-frame playback preview](images/animation-studio-2-playback.gif) uses actual captured frames.
