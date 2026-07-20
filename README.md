# HamArc — error-resilient archiver

A console archiver that packs several files into a single `.haf` archive **without compression**,
but with **Hamming codes** on top, so the archive can survive (and repair) bit-level corruption.
The on-disk archive format isn't based on anything existing — I designed it myself.

What it can do:
- create an archive from one or more files
- list the files inside
- extract all files or specific ones
- append and delete files
- merge two archives into one
- detect damage and recover it when the Hamming code allows, or report that it can't

Files can be large, so reading/writing is done in a streaming way rather than loading everything
into memory. The code is split into modules (archive format, Hamming encode/decode, CLI).

**Build & run**
```sh
cmake -B build && cmake --build build
./build/hamarc --create --file=ARCHIVE file1 file2 file3
./build/hamarc -l -f ARCHIVE
./build/hamarc --concatenate ARCHIVE1 ARCHIVE2 -f ARCHIVE3
```
Sources in [`src/`](src) / [`include/`](include), tests in [`tests/`](tests).
