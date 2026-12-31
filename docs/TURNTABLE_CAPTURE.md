# Vehicle turntable capture

![Toros showroom turntable](images/turntable/toros-turntable.gif)

The animation contains 48 frames rendered by ViceWalker at 960 × 540 and
resized to 640 × 360 for GIF delivery. It uses an explicit blue preview paint
override and experimental wheel fitting. It is a presentation preview, and
does not establish native paint or wheel accuracy. GIF colors are quantized.

To repeat, place a `vehicle-capture-plan.txt` next to the executable containing
`#turntable` on the first line and the indexed vehicle name on the next line.
Launch with `--vehicles`. Frames and results are written to `vehicle-captures`
beside the executable. Run `tools/make-turntable-gif.ps1` with
`-FrameDirectory` and `-OutputFile` using Windows PowerShell 5.1 to encode the
48 Toros frames. The optional `-Pattern` selects a different vehicle's frames.
