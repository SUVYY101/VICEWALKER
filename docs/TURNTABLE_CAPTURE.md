# Vehicle turntable capture

![Toros 4K showroom turntable](images/turntable/toros-turntable.gif)

The looping GIF contains 48 frames rendered at 3840 × 2160 with four-sample
accumulation. It uses an explicit blue preview paint override and experimental
wheel fitting. It does not establish native paint or wheel accuracy. GIF is
limited to 256 palette colors, so fine gradients can still show banding.

To repeat, place a `vehicle-capture-plan.txt` next to the executable containing
`#turntable` on the first line and `toros` on the next. Launch with
`--vehicles`. Frames and results are written to `vehicle-captures` beside the
executable. Encode the frames with `tools/make-turntable-gif-4k.ps1` using
`-Ffmpeg`, `-FrameDirectory` and `-OutputFile`. Keep source PNGs locally for
full-color inspection. The older compact GIF encoder remains available.
