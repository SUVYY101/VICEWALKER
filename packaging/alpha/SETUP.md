# ViceWalker v0.1.2 Public Alpha

Unofficial Windows x64 research and visualization tool. Use only game files and other resources you are authorized to access. The data folder contains project lookup tables. No game archives, raw game assets, keys or private settings are included. Native resource writing is disabled.

## Setup
1. Extract the entire ZIP to a writable folder. Keep the executable and accompanying folders together.
2. Run ViceWalker.exe on 64-bit Windows 10 or 11 with a supported Direct3D 11/12 GPU and current drivers.
3. Choose your own authorized game folder when prompted. Use File > Open Game Folder to change it. The public build does not include the optional encrypted archive reader.
4. Open Help > About ViceWalker for version information. Use Help > Export sanitized diagnostics to save a report.

No installer or administrator access is required. This package uses Windows system graphics libraries. If Windows reports a missing Microsoft Visual C++ runtime, install the official x64 Visual C++ Redistributable from Microsoft.

## Known issues
The optional encrypted archive reader is unavailable in this public build. Some archives, names, textures and dependencies may be unavailable. User caches are excluded. Included lookup tables cover the archive versions they were generated for. Vehicle paint and wheel fit, showroom effects and clothing graphics remain experimental. Native shader mappings and some positioned graphics are unverified. Large captures can exceed GPU memory budgets. Interchange exports are separate from native resource writing, which is disabled.

## Privacy
Diagnostic reports contain only version, active workspace, renderer, elapsed seconds and the native-writing status. They exclude file paths, account names, raw logs, device names and game data. Review any files you choose to attach to a bug report.
