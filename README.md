<div align="center">

<img src="src/vicewalker-icon.png" alt="ViceWalker logo" width="200" height="200">

# ViceWalker

**World editor development by suvyy** — [Editor guide](docs/WORLD_EDITOR.md) · [Workspace and navigation](docs/WORLD_WORKSPACE.md) · [Changelog](CHANGELOG.md)

**An experimental world and interior authoring toolkit developed by suvyy, based on [LeonidaWalker](https://github.com/Atlantic1929/LeonidaWalker).**

![Windows](https://img.shields.io/badge/Windows-10%20%7C%2011-0078D6)
![C++17](https://img.shields.io/badge/C%2B%2B-17-00599C)
![Direct3D](https://img.shields.io/badge/Direct3D-12%20%2B%20DXR%201.1-5C2D91)
[![Licence: MIT](https://img.shields.io/badge/licence-MIT-green)](LICENSE)

[What it does](#what-it-does) · [Requirements](#requirements) · [Build](#build) · [Run](#run) · [Technical notes](docs/TECHNICAL.md)

## Vehicle showroom

![Toros rotating in the ViceWalker showroom](docs/images/turntable/toros-turntable.gif)

<sub>Toros · 4K (3840 × 2160), 48 rendered frames · blue preview paint and experimental wheel fitting. The looping turntable is a presentation preview. [Capture details](docs/TURNTABLE_CAPTURE.md)</sub>

<img src="docs/film/day.gif" alt="A whole day over downtown in eight seconds: dawn, moving light and shadows, sunset, street lamps at night" width="100%">

<sub>A day downtown in eight seconds</sub>

</div>

ViceWalker builds on [LeonidaWalker](https://github.com/Atlantic1929/LeonidaWalker), created by **Atlantic1929**. The original project is a map, model and texture explorer for the files of the game (Xbox Series build). The map streams in around you as you fly. It is written in C++
with Direct3D and [Dear ImGui](https://github.com/ocornut/imgui).

The name is a nod to [CodeWalker](https://github.com/dexyfex/CodeWalker), which showed how good such a tool can be. This is a separate project:
it is not connected to CodeWalker and uses none of its code.

> **Unofficial.** Not affiliated with, endorsed by or supported by Rockstar Games or Take-Two Interactive. This repository contains no game files,
> texture files, models or keys, and it does not run, unlock or modify the game. You need your own copy of the game. For learning and
> interoperability.

## Development status

ViceWalker is currently a research and visualization toolkit while native resource interpretation, MLO editing and native authoring are still being verified.

ViceWalker is an experimental world and asset editor built on the [LeonidaWalker](https://github.com/Atlantic1929/LeonidaWalker) renderer and read-only resource readers. Recent work includes the vehicle showroom, texture inspection, clothing diagnostics and project editing.

- Project entities, collision editing, undo/redo and project persistence are implemented.
- Project model import/export, archetypes, rooms, portals and DCC interchange are available for supported static assets.
- Resource graphs and validation cover project data. Native dependency discovery remains incomplete.
- Native game resource export is disabled. LWResource and LWRS are editor-owned formats.
- Windows Release and 16 regression suites passed for the showroom turntable build. Native material mapping and wheel placement remain under investigation. See [limitations](LIMITATIONS.md).

See [CHANGELOG.md](CHANGELOG.md), [ROADMAP.md](ROADMAP.md) and [LIMITATIONS.md](LIMITATIONS.md).

### Phase 66 — Full-body comparison

![Legacy, Natural, High Fidelity and individual rendering feature comparisons](docs/character-previews/phase66-all-comparison.png)

### Face and lighting close-ups

![Matched face close-ups showing presets and individual feature toggles](docs/character-previews/phase66-face-comparison.png)

The last five panels disable the named feature from High Fidelity. All captures use the same character, outfit, camera and supplied synthetic studio HDR.

The HDR comparison uses an original synthetic studio environment. Experimental occlusion remains disabled by default because layered meshes show artifacts.
## Interface themes

Choose a theme from the **Theme** menu. ViceWalker remembers your selection.

<img src="docs/theme-previews/theme-comparison.png" alt="ViceWalker interface comparison showing Original, Vice Neon, Modern Graphite and Ocean Teal" width="100%">

[Original](docs/theme-previews/original.png) · [Vice Neon](docs/theme-previews/vice-neon.png) · [Modern Graphite](docs/theme-previews/modern-graphite.png) · [Ocean Teal](docs/theme-previews/ocean-teal.png)

Screenshots use the same camera position for comparison.

## World collision overlay

![ViceWalker showing decoded collision bounds over a house and driveway in the world viewport](docs/img/world-collision-house.png)

The Collision inspector overlays decoded bounds on the streamed world. Colors distinguish collision resources and do not represent native surface materials. Coverage is limited to supported collision geometry.

## Gallery

<table>
<tr>
<td width="50%"><img src="docs/film/city.gif" alt="Camera circling round the towers on the bay under big clouds"><br><sub>Round the towers on the bay</sub></td>
<td width="50%"><img src="docs/film/sky.gif" alt="Above a sea of clouds, the city in a gap between them"><br><sub>Above the game's volumetric clouds</sub></td>
</tr>
<tr>
<td><img src="docs/film/beach.gif" alt="Along the beach, seen from the sea, with hotels and clouds behind it"><br><sub>Along the beach</sub></td>
<td><img src="docs/film/sunset.gif" alt="The sun going down behind clouds over winding rivers"><br><sub>Sunset over the wetlands</sub></td>
</tr>
</table>

<img src="docs/img/harbour.jpg" alt="The harbour in the morning, seen from the air, with a cruise ship and the city behind it" width="100%">

<table>
<tr>
<td width="50%"><img src="docs/img/sunset.jpg" alt="City streets at sunset with long shadows"><br><sub>Sunset downtown, ray traced shadows</sub></td>
<td width="50%"><img src="docs/img/night.jpg" alt="The same streets at night under orange and white street lamps"><br><sub>The same place at night, lit by the map's own lamps</sub></td>
</tr>
<tr>
<td><img src="docs/img/golf.jpg" alt="Mini golf course with a giant alligator and waterfalls"><br><sub>Mini golf: rock, foliage, flowing water</sub></td>
<td><img src="docs/img/beach.jpg" alt="Beach with sunshades in front of hotels"><br><sub>The beach</sub></td>
</tr>
<tr>
<td><img src="docs/img/marina.jpg" alt="Boats on storage racks at a marina"><br><sub>Marina: vehicle paint and wear</sub></td>
<td><img src="docs/img/kitchen.jpg" alt="Modern kitchen inside an apartment"><br><sub>Inside an apartment</sub></td>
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

#### Phase 68 accessory comparisons

Matched captures with experimental accessory settings enabled. The top row is before and the bottom row is after.

![Phase 68 character face comparisons](docs/character-previews/phase68-face.png)

![Phase 68 character body comparisons](docs/character-previews/phase68-body.png)

![Phase 68 watch comparison, before and after](docs/character-previews/phase68-watch.png)

The [material research notes](docs/ACCESSORY_MATERIAL_RESEARCH.md) explain the settings and remaining uncertainties.

## What it does

- **World:** the whole map (about 2.5 million objects and 25 million instances), loaded nearest first, with levels of detail that fade into each other,
  grass, far-away plant pictures, water, power lines, sign texts and building interiors.
- **Light:** time of day, weather, volumetric clouds with their shadows and the light of the city on them, cirrus, rain with wet ground and puddles, haze and exposure from the game's own data, street and room lamps, the city's lights from miles away and mirrored in the water, windows that are lit and go dark by the game's own timetable, ray traced sun shadows (DXR 1.1).
- **States of places:** the map starts as a new game does. The tab **Places** puts some 500 places into any state the game's scripts have for them: a tower standing or fallen, a shop open
  or with its shutters down, a building site at another stage.
- **Materials:** drawn by the rules of the game's materials: terrain and road blends, layered paint, decals, metal and gloss, vehicle paint and wear, foliage.
- **Vehicles:** browse and inspect vehicles, choose preview surface colors, use optional showroom lighting and turntable cameras, and save clean captures. Native paint assignments and wheel fitting remain experimental.
- **Model:** one model on its own, by name or by right-clicking it in the world. OBJ export.
- **Clothes:** the game's characters and everything there is to wear, in pictures beside them. Put it on, choose the colour from pictures, shave or dye the hair, and save a
  piece or the whole outfit as a GLB model with its textures and the game's skeleton.
- **Archives:** a tree of the game's archives with search, hex and decoded views, textures and 3D.
- **Textures:** `.ttpf` texture packs: preview, channels, mips, PNG export.

<img src="docs/img/window.jpg" alt="The program's window at dusk: the map in the middle, at the right the tab Places with a light show switched on" width="100%">

Project edits are saved separately. Original game files remain read-only. It shows the map, without traffic or people. Some effects are stand-ins; the
[technical notes](docs/TECHNICAL.md) say which.

## Download

Ready-made for Windows on the [releases page](https://github.com/SUVYY101/VICEWALKER/releases): unpack the zip into a folder you can write to and start
`ViceWalker.exe`. GitHub builds it from the source here
([log](https://github.com/SUVYY101/VICEWALKER/actions)). It is not signed, so Windows may warn before the first start. What it needs besides is listed next.

## Requirements

- Windows 10 or 11 (64-bit) and a Direct3D 12 graphics card (without one it draws with Direct3D 11, but no ray traced shadows). 8 GB of video memory is what it was made on (RTX 4070 Laptop, 32 GB of RAM); the program itself uses 3 to 4 GB of RAM. Ray traced
  shadows need DXR 1.1 and can be switched off.
- Your own copy of the game (build 1.0.2.1). The program asks once for its folder; nothing else has to be set up. Texture packs open without it.

What comes along in `data`: lists of names from [OpenVI](https://github.com/PhialsBasement/OpenVI), `plants.bin`, which says which pictures plants far away show, `hair.bin`, the colours and shaved patterns of the characters' hair, `weathermaps.bin`, which says where over the map the air is dirty or lit at night, and `places.bin`, which says where in the archives each
file lies (a hash of its name, place, size and type). The archives' own tables of contents are encrypted; this repository has nothing that decrypts, no keys
and no game files. After an update of the game the `.bin` files have to be made again: look for a newer release, or have OpenVI, set up as its README says, make the
tables with `python make_tables.py OPENVI_FOLDER GAME_FOLDER` (`tools`); the **Set up** window tells when that is needed. The few files that are encrypted themselves stay closed.

## Build

Visual Studio 2022 (desktop development with C++), CMake, and Rust (`cargo`) for the BCPack and BC6H decoders. Then:

```
build.bat
```

This makes `ViceWalker.exe`, which needs no further DLLs. Without `cargo` it is built without those two decoders.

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

## Development documents

- [Changelog](CHANGELOG.md)
- [Roadmap](ROADMAP.md)
- [Known limitations](LIMITATIONS.md)

## More

[docs/TECHNICAL.md](docs/TECHNICAL.md) has the file formats, material rules, what is still a stand-in, and the testing options. Some comments in the source are
in Turkish.

## Contributing

Found a bug, or something that does not look right? **Pull requests are welcome.** If you cannot fix it yourself,
[open an issue](https://github.com/SUVYY101/VICEWALKER/issues/new/choose). [CONTRIBUTING.md](CONTRIBUTING.md) says what helps, and what must stay out
(game files, keys).

## Credits and licence

- [suvyy](https://github.com/SUVYY101) develops ViceWalker’s world and interior editor and subsequent workspace improvements.
- [Atlantic1929](https://github.com/Atlantic1929) created [LeonidaWalker](https://github.com/Atlantic1929/LeonidaWalker), the foundation of this project. Its copyright notice is retained in [LICENSE](LICENSE).
- [Phial’s OpenVI](https://github.com/PhialsBasement/OpenVI) informed the original resource readers and supplied name lists. See [NOTICES.md](NOTICES.md) for the permission and attribution details.
- [CodeWalker](https://github.com/dexyfex/CodeWalker) by dexyfex inspired the name and workflow. ViceWalker is a separate project.
- Included components retain their own terms, including [Dear ImGui](https://github.com/ocornut/imgui), [bcpack-rs](https://github.com/Ahmet-Dedeler/bcpack-rs), [cgltf](https://github.com/jkuhlmann/cgltf) and AMD addrlib. See [NOTICES.md](NOTICES.md) and the bundled license files.

Research references include [OpenSix](https://github.com/mybugga/OpenSix), [TheoBIET’s OpenVI](https://github.com/TheoBIET/OpenVI), [SixNG](https://github.com/holdmysocks/SixNG), [openRAGE](https://github.com/Two-Play/openRAGE), [ViceViewerVI](https://github.com/rpfexplorer/ViceViewerVI), [PercyStar](https://github.com/rpatty-dev/PercyStar), [gta6-explorer](https://github.com/HolyRoses/gta6-explorer), [6to5m](https://github.com/DesignWithTommy/6to5m), [rpf9](https://github.com/zeozeozeo/rpf9), [forge9](https://github.com/nineforge0/forge9), [flordia-dc](https://github.com/shatter9652/flordia-dc), [XSXEmu](https://github.com/daeken/XSXEmu), [Jaxe](https://github.com/JaxeMaster/Jaxe) and the [reverse-engineering index](https://github.com/Ahmet-Dedeler/awesome-gta6-reverse-engineering). These references acknowledge research, and do not imply endorsement or code integration. See the [native research audit](docs/NATIVE_RESOURCE_RESEARCH.md) for revisions and license findings.

Texture research also references [ttpf-viewer](https://github.com/paryzius/ttpf-viewer), [fast-bcpack](https://github.com/SergeAx/fast-bcpack), [bcpack-gpu-hlsl](https://github.com/POMXARK/bcpack-gpu-hlsl) and [bcpack-gpu-sdk](https://github.com/POMXARK/bcpack-gpu-sdk). [Blender](https://www.blender.org/) and [Autodesk 3ds Max](https://www.autodesk.com/products/3ds-max/overview) are supported interchange workflows.

Project code is distributed under the [MIT license](LICENSE), subject to the notices for included third-party components. Game assets belong to their respective owners.
