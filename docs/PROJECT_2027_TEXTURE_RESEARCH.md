# Independent BC block comparison

The optional `bcdec_comparison` tool compares the existing CPU block decoder against [bcdec](https://github.com/iOrange/bcdec/tree/80859ed3b7afb1c527a2a99d70c61457bea72d0c). The reference offers MIT or Unlicense terms. The [license](https://github.com/iOrange/bcdec/blob/80859ed3b7afb1c527a2a99d70c61457bea72d0c/LICENSE) must accompany any redistributed copy. No reference code is bundled in ViceWalker.

Configure CMake with `-DBCDEC_REFERENCE_DIR=<local checkout>` and build `bcdec_comparison`. The tool uses deterministic synthetic BC blocks. It does not exercise BCPack entropy decoding, tiled layouts, native texture bindings or HDR tone mapping.

## Results

| Format | Differing blocks / 4096 | Maximum 8-bit channel difference |
| --- | --- | --- |
| BC1 | 4083 | 2 |
| BC3 | 4093 | 2 |
| BC4 | 0 | 0 |
| BC5 | 0 | 0 |
| BC7 | 0 | 0 |

With the local BCPack library linked, an additional 4,096 synthetic blocks each of signed and unsigned BC6H matched bcdec's half-float output exactly. Both runs reported zero decoder errors.

The BC1 and BC3 differences are consistent with different endpoint expansion and interpolation rounding. This is a comparison against one software reference, and does not establish exact GPU behavior. BC6H was compared before tone mapping. The production decoder remains unchanged.
