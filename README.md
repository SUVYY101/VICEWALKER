<div align="center">

<img src="src/vicewalker-icon.png" alt="ViceWalker logo" width="200" height="200">

# ViceWalker

Private development candidate · [Supported features](docs/project/SUPPORTED_FEATURES.md) · [Installation](docs/project/BUILD_INSTALL.md) · [Limitations](docs/project/LIMITATIONS.md) · [Acceptance tracker](docs/project/BETA_ACCEPTANCE_TRACKER.md)

[Archived engineering reports](docs/history/README.md) · [Project guides and status](docs/project/README.md)

Vehicle Porter: [Guide](docs/VEHICLE_PORTER_GUIDE.md) · [Research](docs/VEHICLE_PORTER_RESEARCH.md) · [Validation](docs/VEHICLE_PORTER_VALIDATION.md)

**ViceWalker — Leonida beyond the surface.**

An experimental world and asset editor by suvyy, built on [LeonidaWalker](https://github.com/Atlantic1929/LeonidaWalker). Explore the world editor, Vehicle Porter, Animation Studio and Media Center within the [documented feature scope](docs/project/SUPPORTED_FEATURES.md).

![Windows](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D6)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C)
![Direct3D](https://img.shields.io/badge/Direct3D-12%20%2B%20DXR%201.1-5C2D91)
[![Licence: MIT](https://img.shields.io/badge/licence-MIT-green)](LICENSE)

[What it does](#what-it-does) · [Requirements](#requirements) · [Build](#build) · [Run](#run) · [Technical notes](docs/TECHNICAL.md)

## Vehicle showroom

<a href="docs/images/turntable/toros-turntable.gif"><img src="docs/images/turntable/toros-preview.webp" alt="Toros rotating in the ViceWalker showroom" width="100%"></a>

<sub>Toros · 4K (3840 × 2160), 48 rendered frames · lightweight preview · blue preview paint and experimental wheel fitting. The looping turntable is a presentation preview. [Capture details](docs/TURNTABLE_CAPTURE.md)</sub>

<a href="docs/images/cinematic-world/loaded-4k/downtown-day-4k.gif"><img src="docs/images/cinematic-world/previews/downtown-day.webp" alt="A ViceWalker downtown day cycle from night through dawn and sunset" width="100%"></a>

<sub>A day downtown in eight seconds · lightweight preview · <a href="docs/images/cinematic-world/loaded-4k/downtown-day-4k.gif">Full 4K GIF</a> · approximate reference framing</sub>

</div>

> **Unofficial.** Independent of Rockstar Games, Take-Two and CodeWalker. Requires your own game files. Archives are read-only.

## Gallery

### World · Cinematic gallery

Gallery previews link to actual ViceWalker exports at 3840 × 2160, captured after visible world loading settled. The captures use a custom high-quality configuration with 200% render scale, 1.28× geometry distance, 16× anisotropy, high AO with a 4× radius, clouds, fog, bloom and ray-traced sun shadows. Camera positions and weather are approximate where reference settings are unavailable. Cloud coverage, lighting and some viewpoints differ from the references.

[Compare the references with the loaded captures](docs/images/cinematic-world/loaded-4k/reference-comparison.jpg) · [Original gallery](docs/film) · [Original stills](docs/img)

[![Downtown bay skyline](docs/images/cinematic-world/previews/city.jpg)](docs/images/cinematic-world/loaded-4k/city.jpg)

<table>
<tr>
<td width="50%"><a href="docs/images/cinematic-world/loaded-4k/city.jpg"><img src="docs/images/cinematic-world/previews/city.jpg" loading="lazy" alt="Bay skyline"></a><br><sub>Bay skyline</sub></td>
<td width="50%"><a href="docs/images/cinematic-world/loaded-4k/sky.jpg"><img src="docs/images/cinematic-world/previews/sky.jpg" loading="lazy" alt="Cloud layer study"></a><br><sub>Cloud layer study</sub></td>
</tr>
<tr>
<td width="50%"><a href="docs/images/cinematic-world/loaded-4k/beach-water.jpg"><img src="docs/images/cinematic-world/previews/beach-water.jpg" loading="lazy" alt="Beach from the water"></a><br><sub>Beach from the water</sub></td>
<td width="50%"><a href="docs/images/cinematic-world/loaded-4k/wetlands.jpg"><img src="docs/images/cinematic-world/previews/wetlands.jpg" loading="lazy" alt="Wetlands at sunset"></a><br><sub>Wetlands at sunset</sub></td>
</tr>
<tr>
<td width="50%"><a href="docs/images/cinematic-world/loaded-4k/harbour.jpg"><img src="docs/images/cinematic-world/previews/harbour.jpg" loading="lazy" alt="Harbour"></a><br><sub>Harbour</sub></td>
<td width="50%"><a href="docs/images/cinematic-world/loaded-4k/golf-waterfall-4k.gif"><img src="docs/images/cinematic-world/previews/golf-waterfall.webp" loading="lazy" alt="Mini golf alligator and waterfall" width="100%"></a><br><sub>Mini golf and waterfall</sub></td>
</tr>
<tr>
<td width="50%"><a href="docs/images/cinematic-world/loaded-4k/street-sunset.jpg"><img src="docs/images/cinematic-world/previews/street-sunset.jpg" loading="lazy" alt="Downtown at sunset"></a><br><sub>Downtown at sunset</sub></td>
<td width="50%"><a href="docs/images/cinematic-world/loaded-4k/street-night.jpg"><img src="docs/images/cinematic-world/previews/street-night.jpg" loading="lazy" alt="Same camera at night"></a><br><sub>Same camera at night</sub></td>
</tr>
<tr>
<td width="50%"><a href="docs/images/cinematic-world/loaded-4k/along-the-beach-4k.gif"><img src="docs/images/cinematic-world/previews/along-the-beach.webp" loading="lazy" alt="Along the beach from the sea"></a><br><sub>Along the beach</sub></td>
<td width="50%"><a href="docs/images/cinematic-world/loaded-4k/marina.jpg"><img src="docs/images/cinematic-world/previews/marina.jpg" loading="lazy" alt="Marina"></a><br><sub>Marina</sub></td>
</tr>
<tr>
<td width="50%"><a href="docs/images/cinematic-world/loaded-4k/kitchen.jpg"><img src="docs/images/cinematic-world/previews/kitchen.jpg" loading="lazy" alt="Apartment kitchen"></a><br><sub>Apartment kitchen</sub></td>
<td width="50%"><a href="https://raw.githubusercontent.com/SUVYY101/VICEWALKER/main/docs/images/cinematic-world/loaded-4k/hall.jpg"><img src="docs/images/cinematic-world/previews/hall.jpg" loading="lazy" alt="Interior hall"></a><br><sub>Interior hall</sub></td>
</tr>
</table>

### Clothes

<img src="docs/img/clothes.jpg" alt="The Clothes mode: pictures of jackets at the left, a character wearing one in the middle, its colours at the right" width="100%">

<table>
<tr>
<td width="50%"><img src="docs/img/outfits.jpg" alt="Three character outfit previews side by side"><br><sub>Outfits the game puts together, or your own</sub></td>
<td width="50%"><img src="docs/img/cut.jpg" alt="Side of a head with lines shaved into short hair"><br><sub>Hair grown strand by strand, with patterns shaved into it</sub></td>
</tr>
<tr>
<td><img src="docs/img/hair.jpg" alt="Portrait showing highlights in dark hair"><br><sub>Highlights, under the game's own light on hair</sub></td>
<td><img src="docs/img/watch.jpg" alt="Smartwatch on a wrist"><br><sub>Watches, jewellery, glasses, hats</sub></td>
</tr>
</table>

<sub>Images are captures from ViceWalker. Character assets belong to their respective owners.</sub>

<details>
<summary>Phase 68 accessory comparisons</summary>

#### Phase 68 accessory comparisons

Matched captures with experimental accessory settings enabled. The top row is before and the bottom row is after.

![Phase 68 character face comparisons](docs/character-previews/phase68-face.png)

![Phase 68 character body comparisons](docs/character-previews/phase68-body.png)

![Phase 68 watch comparison, before and after](docs/character-previews/phase68-watch.png)

The [material research notes](docs/ACCESSORY_MATERIAL_RESEARCH.md) explain the settings and remaining uncertainties.

</details>

<details>
<summary>Rendering, interface and collision comparisons</summary>

### Phase 66 — Full-body comparison

![Legacy, Natural, High Fidelity and individual rendering feature comparisons](docs/character-previews/phase66-all-comparison.png)

### Face and lighting close-ups

![Matched face close-ups showing presets and individual feature toggles](docs/character-previews/phase66-face-comparison.png)

The last five panels disable the named feature from High Fidelity. All captures use the same character, outfit, camera and supplied synthetic studio HDR.

The HDR comparison uses an original synthetic studio environment. Experimental occlusion remains disabled by default because layered meshes show artifacts.
</details>

## Development status

ViceWalker is a research and visualization toolkit while native resource interpretation, MLO editing and native authoring are still being verified. Native export is disabled.

[Changelog](docs/CHANGELOG.md) · [Roadmap](docs/ROADMAP.md) · [Limitations](docs/LIMITATIONS.md)

Join the [ViceWalker Fluxer community](https://fluxer.com/channels/1587898844031483908/1587898844031483940) for updates, support and discussion.

## Animation Studio 2.0 preview

![ViceWalker Animation Studio playback and cinematic timeline](docs/images/animation-studio-loop.gif)

The local preview supports layered clips and camera keys for one character. [Validation](docs/ANIMATION_STUDIO_2_VALIDATION.md) · [Limitations](docs/ANIMATION_STUDIO_2_LIMITATIONS.md)

## Media Center

Browse indexed media, play supported BK2 videos, inspect audio tracks and explore waveforms and spectra. Playback uses buffered frames to improve pacing.

![Animated tour of the Media Center video and audio views](docs/images/media-center/media-center-preview.gif)

<sub>Animated tour of actual application screenshots. Audio spectrum shown with an original stereo test signal.</sub>

[Media Center guide](docs/MEDIA_CENTER_2_GUIDE.md) · [Format support and validation](docs/MEDIA_CENTER_2_VALIDATION.md)

## Interface themes

Choose a theme from the **Theme** menu. ViceWalker remembers your selection.

<img src="docs/theme-previews/theme-comparison.png" alt="ViceWalker interface comparison showing Original, Vice Neon, Modern Graphite and Ocean Teal" width="100%">

[Original](docs/theme-previews/original.png) · [Vice Neon](docs/theme-previews/vice-neon.png) · [Modern Graphite](docs/theme-previews/modern-graphite.png) · [Ocean Teal](docs/theme-previews/ocean-teal.png)

Screenshots use the same camera position for comparison.

## World collision overlay

![ViceWalker showing decoded collision bounds over a house and driveway in the world viewport](docs/img/world-collision-house.png)

The Collision inspector overlays decoded bounds on the streamed world. Colors distinguish collision resources and do not represent native surface materials. Coverage is limited to supported collision geometry.



## What it does

- **World and interiors** — Stream the map, inspect collision and edit project entities, rooms and portals.
- **Vehicles** — Inspect models, preview surface colors and use showroom cameras, lighting and captures.
- **Clothes** — Browse characters, outfits and accessories, and inspect material bindings.
- **Models and archives** — Inspect resources and export supported project models.
- **Textures** — Inspect channels, mips and subresources and export authorized textures.

Project edits are saved separately. See the [technical notes](docs/TECHNICAL.md) for rendering approximations and supported formats.

## Feature status

Animation reads local clip dictionaries and previews matching skeletal channels on the selected character. Cinematic Studio adds original scene timelines, layers and camera keys. Compatibility varies by rig. See the [Animation guide](docs/ANIMATION_STUDIO_2_GUIDE.md), [Cinematic guide](docs/CINEMATIC_STUDIO_GUIDE.md) and [limitations](docs/ANIMATION_STUDIO_2_LIMITATIONS.md).

| Feature | Status |
| --- | --- |
| World and interiors | Preview; indexing needs a name list |
| Vehicles and Showroom | Preview; native material mapping and wheel fit remain experimental |
| Clothes and characters | Preview; some positioned graphics remain unresolved |
| Animation Studio | Native clip browsing and character previews; layered timelines and camera keys, with rig-dependent compatibility |
| Media Center | BK2 playback and supported audio inspection and export; codec coverage is partial |
| Models, collision and textures | Inspection available for supported resources |
| Native resource writing | Disabled |

[Report a bug](https://github.com/SUVYY101/VICEWALKER/issues/new?template=bug_report.yml) · [View issues](https://github.com/SUVYY101/VICEWALKER/issues)

## Validation

The Windows Release regression run passed **25/25 CTest suites**, including Animation Studio, native animation decoding, Media Center, world graphics, Discord presence and diagnostics. This run was performed on an Intel i7-11700F, Radeon RX 6750 XT and 32 GB RAM. See [validation details](docs/VALIDATION.md), [Animation validation](docs/ANIMATION_STUDIO_2_VALIDATION.md) and [Media Center validation](docs/MEDIA_CENTER_2_VALIDATION.md) for scope and limitations.

Validated Showroom previews include studio and HDR lighting, shadow maps, ambient occlusion, floor reflections, camera presets, depth of field and 16-sample 4K/8K capture. Material assignments and wheel fitting remain experimental.

## Download

Ready-made for Windows on the [releases page](https://github.com/SUVYY101/VICEWALKER/releases): unpack the zip into a folder you can write to and start
`ViceWalker.exe`. GitHub builds it from the source here
([log](https://github.com/SUVYY101/VICEWALKER/actions)). It is not signed, so Windows may warn before the first start. What it needs besides is listed next.

## Requirements

- Windows 10 or 11 (64-bit). Direct3D 12 is recommended, with DXR 1.1 for ray-traced shadows. Direct3D 11 fallback is available without ray-traced shadows.
- Tested on Intel i7-11700F, AMD Radeon RX 6750 XT (12 GB VRAM) and 32 GB RAM. The original development system used an RTX 4070 Laptop with 8 GB VRAM and 32 GB RAM. These are tested configurations, not minimum specifications.
- Your own copy of the game (build 1.0.2.1). Select its folder in Set up. A name list is optional for available previews and required for world indexing. Archive access depends on supported table data. Texture packs open without a game folder.

What comes along in `data`: lists of names from [OpenVI](https://github.com/PhialsBasement/OpenVI), `plants.bin`, which says which pictures plants far away show, `hair.bin`, the colours and shaved patterns of the characters' hair, `weathermaps.bin`, which says where over the map the air is dirty or lit at night, and `places.bin`, which says where in the archives each
file lies (a hash of its name, place, size and type). The archives' own tables of contents are encrypted; this repository has nothing that decrypts, no keys
and no game files. After an update of the game the `.bin` files have to be made again: look for a newer release, or have OpenVI, set up as its README says, make the
tables with `python make_tables.py OPENVI_FOLDER GAME_FOLDER` (`tools`); the **Set up** window tells when that is needed. The few files that are encrypted themselves stay closed.

## Build

Visual Studio 2022 (desktop development with C++), CMake, and Rust (`cargo`) for the BCPack, animation and media decoders. Then:

```
build.bat
```

This makes `ViceWalker.exe`. Rust and Cargo are required for the Windows build. The portable CMake test configuration can be built separately without the Windows renderer.

## Run

- `ViceWalker.exe` opens texture packs: **Open file**, **Open folder**, or drop them on the window.
- **RPF9 archives**, **World**, **Model** and **Clothes** are in the top-right corner. At the first start a window asks for the folders and
  says what is missing; later it is under **RPF9 > Settings**.
- `LeonidaWorld.cmd` opens the world directly.

The first start of the whole map builds an index with its interiors and lamps (under a minute, some 6 GB on the disk). It is kept in
`~/.cache/openvi/world/`.

| World controls | |
|---|---|
| Drag | look around |
| W A S D / arrows, E or Space, Q | move, up, down |
| Shift / Ctrl, wheel | faster / slower, speed |
| Right click | what is this object (tab **Info**) |
| Tabs at the right | **Options**, **Places**, **Info** |
| H | back to the start |

If it stutters, switch off **RT shadows** and close other programs that use video memory.

## Documentation

[World editor](docs/WORLD_EDITOR.md) · [Workspace guide](docs/WORLD_WORKSPACE.md) · [Technical notes](docs/TECHNICAL.md) · [Changelog](docs/CHANGELOG.md) · [Roadmap](docs/ROADMAP.md) · [Limitations](docs/LIMITATIONS.md)

Join the [ViceWalker Fluxer community](https://fluxer.com/channels/1587898844031483908/1587898844031483940) for updates, support and discussion.

## Contributing

Report issues or submit a pull request. See [CONTRIBUTING.md](docs/CONTRIBUTING.md) for guidelines.

## Credits and licence

Built by [suvyy](https://github.com/SUVYY101) on [Atlantic1929’s LeonidaWalker](https://github.com/Atlantic1929/LeonidaWalker). [Phial’s OpenVI](https://github.com/PhialsBasement/OpenVI) supplied resource-reader foundations and name lists. [CodeWalker](https://github.com/dexyfex/CodeWalker) by dexyfex inspired the name and workflow.

The native animation decoder uses [rage9-re](https://github.com/Ahmet-Dedeler/rage9-re) by Ahmet Dedeler under its MIT license. SixNG and openRAGE informed the animation workflow.

Included components include [Dear ImGui](https://github.com/ocornut/imgui), [bcpack-rs](https://github.com/Ahmet-Dedeler/bcpack-rs), [cgltf](https://github.com/jkuhlmann/cgltf) and AMD addrlib. [Full contributor credits](docs/CONTRIBUTORS.md) list upstream contributors and research authors. [NOTICES.md](docs/NOTICES.md) records attribution and license terms.

Project code uses the [MIT license](LICENSE), subject to third-party terms. Game assets belong to their respective owners.

## Community


## Project scope and attribution

ViceWalker does not include GTA 6 game source code, decompiled game code, game executables, or game scripts.

The source repository contains the explorer code, build files, documentation, lookup metadata, and screenshots. The Windows alpha package includes third-party notices. Game archives and raw model, texture, audio, and movie files are not bundled in the alpha. Screenshots show the application displaying locally loaded files.

This project is not affiliated with, endorsed by, or sponsored by Rockstar Games or Take-Two Interactive. GTA 6 and related names belong to their respective owners.
