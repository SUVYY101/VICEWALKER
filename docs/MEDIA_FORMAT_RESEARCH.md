# Media formats and validation

## Using Media

Open **Media** from the workspace bar. The **Game archives** browser automatically indexes named BK2, AWC, ADAT and WAV members from the configured game archives. The first scan can take time. Search and select a result to open it directly. Use Game settings to configure the game folder and archive reader if needed. Refresh index rebuilds the catalog. Unresolved names and unsupported or encrypted members may remain unavailable. Embedded banks without a recognized filename are not discovered automatically. Local files remains available for loose files. The Video and Audio tabs share the timeline and transport controls. Choose a Bink audio track or AWC stream in the inspector. Frame capture and WAV export operate on decoded content. The RPF9 context menu remains available as an additional entry point.

## Decoder and scope

The Bink decoder is pinned to [codingkoala/bink2-decoder](https://github.com/codingkoala/bink2-decoder/tree/2e709c23023d0af75eead5e93cdeb4e5c19f4128), Apache-2.0. The upstream LICENSE and provenance are retained under third_party/bink2_decoder. The Rust bridge links statically into the Windows executable. The C ABI is isolated from the renderer. The worker decodes frames and audio; the UI thread uploads RGBA to the existing D3D11 texture path.

Upstream describes float revisions a/d/f and integer g onward, with DCT Bink Audio mono/stereo versions 1 and 2. RDFT and Bink 1 are unsupported. Compatibility with real files remains unverified. The preview caps input at 512 MiB, dimensions at 4096 per axis and decoded audio at approximately 256 MiB. Seeking decodes from the preceding keyframe. Audio is decoded into memory before playback, so large tracks can take time. Audio output uses the Windows waveOut device and playback speed changes pitch. The video color conversion assumes limited-range BT.601 and nearest chroma sampling. Verify color and A/V sync against trusted reference media before release.

## Audio banks

The reader supports little-endian ADAT directories, including the GTA VI optional header fields. GTA VI format chunks with codec 11 use length-prefixed Opus packets in 2 KiB blocks. Supported streams decode to 48 kHz PCM for preview and WAV export. The decoder infers mono/stereo from packet headers and applies a 312-sample pre-skip when enough samples are available. Verify timing and channel layout against real banks. Plain PCM16 is supported when the format and data chunks match the expected layout.

Music stems with stream-format chunks, float PCM, ADPCM, XMA2, encrypted and big-endian banks remain unsupported. No decryption or protection bypass is performed. Stream IDs can be searched. Dialogue and effects are selected by stream ID without automatic classification.

[SixNG](https://github.com/holdmysocks/SixNG/tree/8c78027fff030427d07b541190fae4183673de1c) was reviewed as a format reference. Its GPL-3.0 source is not bundled. The bank reader and bridge here are independently implemented. [rusty-opus 1.2.1](https://crates.io/crates/rusty-opus/1.2.1) supplies the BSD-3-Clause Opus decoder, pinned by Cargo.lock. Its license is in third_party/rusty-opus-LICENSE.txt. [Microsoft's XAudio2 guide](https://learn.microsoft.com/en-us/windows/win32/xaudio2/xaudio2-redistributable) limits XMA support to Xbox One. XMA2 decoding is unavailable here.
## Validation

The Release build passes 25 CTest suites, including Rust bridge tests and C++ PCM and AWC directory tests. Synthetic tests cover seeking, repeat decoding, truncated input, color endpoints, PCM mono/stereo containers, and encrypted AWC rejection. An original synthetic BK2 fixture and generated PCM tones are used for local testing only. The application screenshot in docs/images/media is an actual capture with synthetic input. No game media is bundled.

Real BK2 variants, embedded audio synchronization, real AWC/ADAT banks and protected archive members still require authorized local samples and reference comparisons. No loose BK2 or AWC files were found in the searched local game folders. GPU VRAM attribution and reference-based sync accuracy were not measured. The build used the existing cached-table archive configuration; full encrypted archive access requires the separately supplied authorized reader. No claim of full format compatibility is made.

Run CTest from the configured Release build. To generate the original synthetic BK2 fixture, run the media_bridge make_fixture example with an output path. Use the Media workspace to open it. The command-line flags --media-file and --media-play also support local smoke testing. The latter loops silently for automated checks.

A 70-second application soak used an original 48 kHz stereo PCM tone with looping and mute enabled. Process private memory ranged from 210.75 to 211.07 MiB and working set from 142.00 to 142.27 MiB across 10-second samples. CPU time increased by 6.93 seconds between the first and last samples. This measures the whole process, including rendering. It does not establish audio output quality, video synchronization, or VRAM stability.

The pinned upstream decoder suite also passed 90 tests and one documentation test. Two reference-file tests were skipped because their authorized input files were unavailable.
