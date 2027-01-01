# Notices

ViceWalker is based on [LeonidaWalker](https://github.com/Atlantic1929/LeonidaWalker) by Atlantic1929. The original [MIT licence](../LICENSE) and copyright notice are retained. World editor development by suvyy. Parts of the project come from others:

## OpenVI

The lists of names in `data` (`rpf9_names.tsv`, `pso_names.json`, `bone_names.tsv`, `ptfx_behaviour_members.tsv`) are OpenVI's, unchanged.

The readers of the game's files (`src/rpf9.*`, `src/pres.h`, `src/pso.cpp`, `src/readers.cpp`, `src/decode.h`, `src/texdict.*`, and parts of `src/service.cpp`,
`src/native_mesh.cpp`, `src/world_index.cpp`, `src/special.cpp`, `src/effects.cpp`) and the scripts in `tools/python_reference` are derived from or built on
[OpenVI](https://github.com/PhialsBasement/OpenVI) by Phial. The author allowed derivations to be published, asking for a link back to OpenVI. OpenVI itself carries
no licence: for its own code ask its author, and keep the link.

## AMD addrlib

The texture layout rules in `src/texdict.cpp` come, by way of OpenVI, from AMD's addrlib:

> Copyright (c) Advanced Micro Devices, Inc. All rights reserved.
>
> Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"), to deal in the
> Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense, and/or sell copies of the Software,
> and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
>
> The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
>
> THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, FITNESS FOR A
> PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE COPYRIGHT HOLDER(S) OR AUTHOR(S) BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN
> ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.

## Dear ImGui, bcpack-rs

See `third_party/imgui/LICENSE.txt` and the licence files in `third_party/bcpack-rs`.

## cgltf

The glTF reader uses [cgltf](https://github.com/jkuhlmann/cgltf) 1.15 under the MIT license. The license is included in third_party/cgltf/cgltf.h.

## Vehicle research references

Phase 71 reviewed these projects for vehicle discovery, component recipes,
wheel placement and material interpretation. Research credit does not imply
endorsement. No implementation code from the following GPL projects was
incorporated for this phase.

- [OpenSix](https://github.com/mybugga/OpenSix) — mybugga and contributors, GPL-3.0.
- [OpenVI](https://github.com/TheoBIET/OpenVI) — TheoBIET and contributors, GPL-3.0. This is a separate project from Phial's OpenVI credited above.
- [SixNG](https://github.com/holdmysocks/SixNG) — holdmysocks and contributors, GPL-3.0.
- [openRAGE](https://github.com/Two-Play/openRAGE) — Two-Play and contributors, GPL-3.0.
- [ViceViewerVI](https://github.com/rpfexplorer/ViceViewerVI) — rpfexplorer and contributors, MIT. Its vehicle recipe and wheel research informed the investigation. Retain its copyright and license if incorporating its code in future.

Original LeonidaWalker credit and existing third-party notices remain above.
See each upstream repository for its complete contributor list and notices.

## Additional workflow references

- [CodeWalker](https://github.com/dexyfex/CodeWalker) by dexyfex and contributors — functional reference for world and resource editing.
- [Blender](https://www.blender.org/) and [Autodesk 3ds Max](https://www.autodesk.com/products/3ds-max/overview) — external DCC workflows supported by the editor's interchange tools.

## Additional research acknowledgements

The following projects informed investigation of resource formats, texture
decoding and clothing rendering. These are research credits and do not imply
endorsement or code inclusion. License findings and pinned revisions are
recorded in [the native resource audit](NATIVE_RESOURCE_RESEARCH.md) and
[Jaxe clothing research](JAXE_CLOTHING_RESEARCH.md).

- [PercyStar](https://github.com/rpatty-dev/PercyStar) by rpatty-dev and contributors
- [gta6-explorer](https://github.com/HolyRoses/gta6-explorer) by HolyRoses and contributors
- [6to5m](https://github.com/DesignWithTommy/6to5m) by DesignWithTommy and contributors
- [rpf9](https://github.com/zeozeozeo/rpf9) by zeozeozeo and contributors
- [forge9](https://github.com/nineforge0/forge9) by nineforge0 and contributors
- [flordia-dc](https://github.com/shatter9652/flordia-dc) by shatter9652 and contributors
- [XSXEmu](https://github.com/daeken/XSXEmu) by daeken and contributors
- [Jaxe](https://github.com/JaxeMaster/Jaxe) by JaxeMaster and contributors
- [Research index](https://github.com/Ahmet-Dedeler/awesome-gta6-reverse-engineering) by Ahmet-Dedeler and contributors
- [ttpf-viewer](https://github.com/paryzius/ttpf-viewer) by paryzius and contributors
- [fast-bcpack](https://github.com/SergeAx/fast-bcpack) by SergeAx and contributors
- [bcpack-gpu-hlsl](https://github.com/POMXARK/bcpack-gpu-hlsl) and [bcpack-gpu-sdk](https://github.com/POMXARK/bcpack-gpu-sdk) by POMXARK and contributors

Consult each upstream license before reusing code. Research references do not
grant permission to redistribute third-party implementations or game assets.

## Further acknowledgements

- [vicerpf](https://github.com/0x000NULL/vicerpf) by Ethan Aldrich — research reference.
- [VISE](https://github.com/letilav0/VISE) by letilav0 — collision research.
- [leonida-unfolded](https://github.com/firtoz/leonida-unfolded) by firtoz — rendering research.
- [vi-interiors](https://github.com/PhialsBasement/vi-interiors) by PhialsBasement and [vi-interiors-win](https://github.com/CrumbleCode/vi-interiors-win) by CrumbleCode — interchange research.
- [rpf9-explorer](https://github.com/breadbbbb/rpf9-explorer) by breadbbbb — archive research.

See the [full contributor list](CONTRIBUTORS.md) for GitHub-listed upstream contributors. Included components retain all bundled copyright and license notices.

## rage9-re

Animation decoder and hash names from https://github.com/Ahmet-Dedeler/rage9-re, revision 30c6d2150ad9d3021802f509ff3ee232d466f499. Used under MIT. Full license in third_party/rage9_anim/LICENSE-MIT. The local FFI wrapper exposes read-only clip sampling.

## Bink 2 decoder
The [Bink 2 decoder](https://github.com/codingkoala/bink2-decoder) is included under Apache-2.0. Its license and pinned revision are in third_party/bink2_decoder.

## rusty-opus
The Opus decoder uses [rusty-opus 1.2.1](https://crates.io/crates/rusty-opus/1.2.1) under BSD-3-Clause. See third_party/rusty-opus-LICENSE.txt. SixNG was consulted as a format reference and its GPL code is not bundled.
