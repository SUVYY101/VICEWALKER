# Project 2027 DDS export validation

DDS export now preflights dimensions, mip count, block rows, array size and the 1 GiB output limit before decoding. Each decoded subresource must match the expected dimensions and byte count. The output buffer is reserved once after validation.

Synthetic tests cover odd-sized BC mips, one-dimensional raw mip chains, cube-sized slice counts, invalid dimensions, excessive mip counts and oversized layouts. The Windows Release passed 21/21 CTest suites. Native archive export still needs verification with the separately supplied reader and representative local textures.
