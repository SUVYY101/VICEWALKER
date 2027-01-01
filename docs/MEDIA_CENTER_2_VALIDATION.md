# Media Center 2.0 validation

## Automated checks

Windows Release build completed. CTest passed 25 of 25 tests. Media core tests cover classification, multipart grouping, FFT and channel waveforms. Existing suites remain enabled.

## Local playback

On the development machine, the authorized local resource `movies/movies/tv/show_trn_htl_p1.bk2` played in the Media workspace. Its header reports revision n, 1920×1080, 30 fps, 250.667 seconds and stereo audio at 48 kHz. The library indexed 803 named resources. This is one real video sample; broader revision and codec compatibility remains unverified.

A 70-second playback run sampled process memory and CPU every ten seconds. Private memory ranged from 747.7 to 749.4 MiB, working set from 674.1 to 674.6 MiB. CPU time ranged from 22.16 to 38.39 seconds per ten-second interval across all process threads. This includes rendering and decoding. No thermal or GPU hardware counters were collected. Audio quality and synchronization were not independently checked against a reference decoder.

## Export and limits

A synthetic video produced a PNG sequence. H.264 export failed for the 32×32 synthetic fixture. A 12-frame export from the local 1080p BK2 produced a 99,531-byte MP4 with an MP4 file header. Independent playback validation remains outstanding. Windows Media Foundation availability and accepted dimensions vary. MP4 export is video-only. Full audio streaming, gapless playback, subtitles, XMA2 decoding and comprehensive AWC/ADAT validation remain unavailable or unverified.

## Visual evidence

Actual application captures are in [images/media-center-2](images/media-center-2/). The video and fullscreen captures use locally loaded media. The audio spectrum capture uses an original generated stereo WAV. No raw game media is included.

The private candidate preserves the existing stable executable and archive read-only access.

