# Media formats and validation

## Using Media

Open **Media** from the workspace bar or command palette. Open a local BK2, PCM WAV, or AWC file, or scan a folder. The browser searches discovered file paths. The Video and Audio tabs share the timeline and transport controls. Choose a Bink audio track or an AWC stream in the inspector. Frame capture and WAV export operate on the current decoded content. In RPF9 Archives, right-click a resolved member and choose **Open in Media Player**. Access uses the existing read-only archive service and requires its normal reader and permissions.

## Decoder and scope

The Bink decoder is pinned to [codingkoala/bink2-decoder](https://github.com/codingkoala/bink2-decoder/tree/2e709c23023d0af75eead5e93cdeb4e5c19f4128), Apache-2.0. The upstream LICENSE and provenance are retained under third_party/bink2_decoder. The Rust bridge links statically into the Windows executable. The C ABI is isolated from the renderer. The worker decodes frames and audio; the UI thread uploads RGBA to the existing D3D11 texture path.

Upstream describes float revisions a/d/f and integer g onward, with DCT Bink Audio mono/stereo versions 1 and 2. RDFT and Bink 1 are unsupported. Compatibility with real files remains unverified. The preview caps input at 512 MiB, dimensions at 4096 per axis and decoded audio at approximately 256 MiB. Seeking decodes from the preceding keyframe. Audio is decoded into memory before playback, so large tracks can take time. Audio output uses the Windows waveOut device and playback speed changes pitch. The video color conversion assumes limited-range BT.601 and nearest chroma sampling. Verify color and A/V sync against trusted reference media before release.

## Audio banks

The AWC reader inspects little-endian ADAT version 1 directories and stream IDs. Only unencrypted, non-multichannel PCM16 mono streams with the expected format and data chunks can be previewed. Encrypted, big-endian, ADPCM, Opus and XMA2 streams remain unsupported. No decryption or protection bypass is performed. Dialogue and effects can be selected by stream ID where supported, with no automatic dialogue classification.

[CodeWalker AWC implementation](https://github.com/dexyfex/CodeWalker/blob/master/CodeWalker.Core/GameFiles/FileTypes/AwcFile.cs) was reviewed as a format reference. [Opus documentation](https://opus-codec.org/docs/) distinguishes the codec from container handling. [Microsoft's XAudio2 guide](https://learn.microsoft.com/en-us/windows/win32/xaudio2/xaudio2-redistributable) limits XMA support to Xbox One. Neither Opus nor XMA2 decoding is supplied by the Bink decoder. No additional codec library is bundled.

## Validation

The Release build passes 25 CTest suites, including Rust bridge tests and C++ PCM and AWC directory tests. Synthetic tests cover seeking, repeat decoding, truncated input, color endpoints, PCM mono/stereo containers, and encrypted AWC rejection. An original synthetic BK2 fixture and generated PCM tones are used for local testing only. The application screenshot in docs/images/media is an actual capture with synthetic input. No game media is bundled.

Real BK2 variants, embedded audio synchronization, real AWC/ADAT banks and protected archive members still require authorized local samples and reference comparisons. No loose BK2 or AWC files were found in the searched local game folders. GPU VRAM attribution and reference-based sync accuracy were not measured. The build used the existing cached-table archive configuration; full encrypted archive access requires the separately supplied authorized reader. No claim of full format compatibility is made.

Run CTest from the configured Release build. To generate the original synthetic BK2 fixture, run the media_bridge make_fixture example with an output path. Use the Media workspace to open it. The command-line flags --media-file and --media-play also support local smoke testing. The latter loops silently for automated checks.

A 70-second application soak used an original 48 kHz stereo PCM tone with looping and mute enabled. Process private memory ranged from 210.75 to 211.07 MiB and working set from 142.00 to 142.27 MiB across 10-second samples. CPU time increased by 6.93 seconds between the first and last samples. This measures the whole process, including rendering. It does not establish audio output quality, video synchronization, or VRAM stability.

The pinned upstream decoder suite also passed 90 tests and one documentation test. Two reference-file tests were skipped because their authorized input files were unavailable.
