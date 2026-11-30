# pocketfft (vendored)

`pocketfft_hdronly.h` from https://github.com/mreineck/pocketfft, branch `cpp`,
commit 4d865cba24359b05b37da4e75aee24498c3b78e7, unmodified.

BSD-3-Clause, copyright Max-Planck-Society and the contributors named in the
header; see `LICENSE.md` and the notice at the top of `pocketfft_hdronly.h`.

Used by `src/convolution_filter.cpp` for the partitioned FFT convolution on
platforms without Accelerate (everything but Apple). Header-only, no runtime
dependency; it is included with `POCKETFFT_NO_MULTITHREADING` and
`POCKETFFT_CACHE_SIZE 0`.
