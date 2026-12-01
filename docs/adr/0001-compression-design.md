# 0001. LZ77 and an image model over one adaptive range coder

Status: accepted (2026)

## Context

The subject asks for two programs: `antman file type` compresses, `giantman file type` gives
the original back, both on the standard output. The types are song lyrics (1), HTML pages (2)
and plain PPM images (3). The grading compares the compressed size, and any difference after
decompression is a failure. The tools must also behave well on any other input: binary data,
empty files, damaged compressed files.

Plain PPM (P3) is text: each sample is written in decimal, so an 8 bit pixel takes about 12
bytes. Text compressors find little to repeat in a photograph written this way.

## Decision

One binary range coder (the arithmetic coder of LZMA, with 11 bit adaptive probabilities)
codes every decision. Three models sit on top of it:

- **General model** (types 1 and 2, and anything that is not a clean P3 file): LZ77 with hash
  chains and one step of lazy matching. Each position is a literal byte, a match (length and
  distance) or a repeat of the last distance. Literals are coded bit by bit with the top 3 bits
  of the previous byte as context; lengths and distances use the slot scheme of LZMA.
- **Image model** (type 3, when the file parses as a P3 image whose exact bytes can be written
  back): the header, the blanks between samples and whatever follows the last sample go through
  the general model. Each pixel is then coded as "same colour as the left, upper, upper right or
  upper left pixel, or as the pixel that followed the same four neighbours last time", or else
  "one of the last 16 colours", or else sample by sample: the median edge predictor of LOCO-I
  (JPEG-LS) plus the error just made on the previous channel, and the error coded by its number
  of bits then its bits, in a context chosen by how busy the neighbourhood is.
- **Stored**: when neither model makes the file smaller, its bytes are kept as they are.

The type given on the command line only chooses the model: any file can be compressed with any
type, and comes back identical.

### Format (version 1)

| Offset | Size | Content |
|---:|---:|---|
| 0 | 3 | `ANT` |
| 3 | 1 | format version, 1 |
| 4 | 1 | type given to antman: 1, 2 or 3 |
| 5 | 1 | model: 0 general, 1 image, 2 stored |
| 6 | 4 | original size, little endian (at most 1 GiB) |
| 10 | 4 | CRC-32 (IEEE) of the original bytes, little endian |
| 14 | | range coder stream, or the original bytes when stored |

In image mode the stream holds, in order: the header (32 bit length, then general model
tokens), the separators (each sample's blanks followed by a zero byte, same coding), the
trailer (same coding), then the pixels row by row.

`giantman` refuses a file whose magic, version or fields are wrong, whose stream ends early or
goes on after its end, whose references point outside the data, whose size differs from the
header or whose CRC-32 does not match. It writes nothing until all of this is checked.

## Alternatives considered

- **Huffman coding alone**, the usual choice for this project: simple, but it only uses
  character frequencies, so HTML and repeated lyrics keep their repeats. On the HTML sample and
  the HTML page of the Canterbury corpus it cannot go below 63 % of the size (their order 0
  entropy); this design reaches 12.8 % and 31.8 %.
- **Deflate (LZ77 plus Huffman)**: what gzip does. The range coder adapts its probabilities
  after every bit instead of once per block: antman is smaller than `gzip -9` on 18 of the 23
  non empty published test files, and at most 1.3 points behind it on the 5 others.
- **Context mixing** (several predictions mixed for each bit): smaller on English text, but
  slower and harder to explain and to test. The general model stays a plain LZ77.
- **Image model on the PPM text without parsing it**: the sample values are the information;
  parsing them, and keeping the blanks aside, lets the model predict values instead of digits.

## Consequences

- The PPM samples compress to 10.3 % of their size, against 15.8 % for xz (8.7 % against
  15.2 % on the Epitech images, measured locally: those files are not published).
- Text and HTML land between gzip and xz: smaller than gzip, slightly larger than xz on long
  English text (see the README for the measured figures).
- A damaged compressed file is refused rather than decoded into wrong bytes: the CRC-32 makes an
  undetected change unlikely (about one in four billion).
- Decoding memory follows the data actually produced, not the size a header claims: a forged
  header cannot make giantman allocate gigabytes.
- The format has a version byte: a future model can be added without breaking old files.
