# Live stability report

The instrumented Windows interactive session ran from 18:14:40 UTC for 3,598.8 seconds on 2027-01-02. There were 1,727 process samples and zero sampled Windows nonresponding states. This signal does not measure individual UI stalls. The session included idle intervals and concurrent build/import testing.

Activities included cached world navigation and lighting, project editing and save/reopen, BMW import and cancellation, Jobs focus, character and outfit switching, animation and cinematic playback, indexed BK2 playback and seeking, audio track selection, fullscreen and Escape, vehicle preview, window resizing and Photo Mode. The test vehicle lacked wheels in its showroom preview and some clothing protruded. Fresh encrypted archive decoding and a complete texture workflow were not tested.

Peak process private bytes were 9,550,090,240 (8.89 GiB), peak working set 3,252,940,800 (3.03 GiB), and peak handles 1,399. Final private bytes were 9,265,393,664 and final handles 1,060. Peak sampled dedicated GPU usage was 6,145,581,056 bytes. The largest sampled GPU engine utilization was 93 percent. Process CPU time increased by 2,962.64 seconds across 16 logical processors. GPU counters were sampled approximately every 15 seconds.

Private memory rose substantially with asset loading and captures, then varied around a high plateau. This session does not establish absence of leaks. Thermal telemetry, device removal and other GPU vendors were not tested. The interactive build preceded the final capture guard and Jobs focus changes. Final-build BMW import, capture and regressions were tested separately. The 60-minute observation is meaningful partial coverage, with no claim of continuous interaction or complete acceptance.

Raw traces and screenshots are retained privately outside the source tree.
