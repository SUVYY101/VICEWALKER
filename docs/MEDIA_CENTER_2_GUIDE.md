# Media Center 2.0 guide

Open **Media** from the workspace bar. Game archives are indexed automatically using the configured read-only RPF9 service. Local files and folder scanning are available separately.

## Library

Search by filename, archive path or resolved entry hash. Use Category, Folders, Grid and Sort to narrow the library. Television, news, advertisements and promotional categories use explicit filename prefixes. Cinematics uses explicit directory names. Unclassified entries remain Other. Parts groups adjacent files with matching `_p<number>` suffixes in the same folder. Right-click an item to favorite it or add it to the queue. Recent items, favorites and the queue are saved locally.

Open **Filters > Index video metadata** to populate duration and resolution information for the current library. Indexing reads and decodes one thumbnail at a time. Filters and sorting use known metadata, so index first for complete video results. Archive sizes come from the archive index. The thumbnail texture cache is bounded.

## Playback

Select a video and use the transport at the bottom. Space toggles playback, Left/Right seek five seconds, F toggles fullscreen, M toggles mute and Escape exits fullscreen. Frame buttons step by one video frame. The display selector offers fit, native pixels, 16:9 and 4:3. Speed ranges from 0.25x to 2x. Speed changes alter audio pitch. Choose an audio track in the inspector. Enable Loop and Region to set loop boundaries.

For audio, use the waveform to seek, enable Spectrum for a windowed frequency view and choose stereo, left or right output. The inspector shows decoded PCM rate, channels, output bitrate and peak level. AWC bank entries show codec identifiers and availability. Queue entries play sequentially; gapless playback is unavailable.

## Export and archive navigation

Use Locate in RPF9 to inspect the originating entry. Embedded Bink tracks appear in the audio-track selector. Export WAV writes the selected decoded track. Capture frame writes a lossless PNG. PNG sequence and Windows H.264 MP4 export accept a first frame and frame count and write into a new directory under the chosen folder. MP4 is video-only and requires a working Windows Media Foundation H.264 encoder. Cancel retains completed output. Original files are read-only.

## Format matrix

| Resource | Status |
| --- | --- |
| Bink 2 | Supported decoder revisions and variants only. DCT mono/stereo audio where supported. |
| Bink 1 / RDFT | Unsupported |
| PCM WAV | 16-bit mono/stereo |
| AWC / GTA VI ADAT | Directory inspection, supported PCM and GTA VI Opus streams |
| XMA2 | Identified when present; decoding unavailable |
| Subtitles | No verified subtitle mapping |
| MP4 | Windows H.264 video-only export when encoder is available |

Unresolved archive entries, encrypted streams and unnamed embedded banks may be unavailable. No archive writing is enabled. No game media is bundled. Use only media you are authorized to inspect or export.

## Performance and limitations

Playback uses a background decoder and a bounded frame buffer. The audio device clock drives synchronization when available. Decoder and upload submission timings and seek latency appear under Playback diagnostics. Upload timing measures CPU submission, not GPU execution. Clock-skipped frames are an estimate of skipped presentation times. Audio decoding currently retains the selected decoded track in memory. Full audio streaming, gapless transitions, subtitle extraction and external reference comparisons remain future work. Actual throughput and device support depend on the machine and source file.
