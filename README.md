# QR Code and Barcode Generator

## Overview

The QR code generator provides the QR code generation capability for OpenHarmony. QR code is a widely used encoding technology that has proven its worth in the market. It features large information capacity, high reliability, and strong confidentiality and anti-counterfeiting capabilities. The QR code generator is implemented in compliance with the [ISO/IEC 18004:2015 criterion](https://www.iso.org/obp/ui/es/#iso:std:iso-iec:18004:ed-3:v1:en), and supports the generation of QR codes from version 1 to version 40. It also provides flexible error correction levels.

The same component also provides a Code 128 barcode generator, implemented in compliance with the [ISO/IEC 15417 criterion](https://www.iso.org/standard/62005.html). It encodes a text string into a one-dimensional module sequence that can be rendered by any UI layer.

-   **Encoding mode**: The QR code generator supports the numeric, alphanumeric, and byte modes, enabling data encoding in different scenarios.
-   **Error correction**: Depending on the error correction level, the QR code can be successfully decoded even if 25% to 30% of the codewords are blocked. This ensures that the QR code can still be scanned even if it is partially damaged.
-   **Memory management**: The generator provides a custom memory allocation hook, allowing you to inject your own memory management functions to optimize memory usage on embedded devices.
-   **Form support**: The standard, mini, and small forms are supported. The **QRCode** component is used in the standard form, the **UIQrcode** component is used in the mini form, and no component is available in the small form.
-   **Barcode support**: The Code 128 barcode generator supports the A, B, and C character sets, automatically selects the shortest encoding, and folds the GS1-128 `[FNC1]`..`[FNC4]` aliases into their single-byte FNC characters. It outputs a raw module sequence without quiet zones or pixel data, so the caller decides the module width, height, foreground color, and background color.

## System Architecture

**Figure 1** Architecture of the QR code generator

![](figures/qrcode_generator.png "Architecture of the QR code generator")

-   **External API layer**: Provides internal APIs for generating QR codes and Code 128 barcodes, including image encoding and memory management, and returns the color of the module (pixel) at the given coordinates.

-   **Data encoding**: Parses and encodes the input character code stream information, including string parsing, version selection, data segmentation, assembling and encoding, RS coding, and mask selection.

-   **Barcode encoding**: Preprocesses the input string (drops spaces, folds `[FNC1]`..`[FNC4]`), finds the shortest Code 128 code sequence by dynamic programming over the A/B/C character sets, then expands every code into an 11-bit pattern and appends the MOD 103 checksum and the 13-bit stop pattern.


## Directory

```
/commonlibrary/qrcode_generator
├── interfaces/kits/qrcode_generator.h    # External API of the QR code and barcode generators
├── interfaces/innerkits/                 # Internal headers of the QR code generator
│       ├── qrcode_inner.h                # Internal data structure definition
│       ├── qrcode_version.h              # Version selection
│       ├── qrcode_stream.h               # Assembly coding
│       ├── qrcode_rscode.h               # RS coding
│       ├── qrcode_mask.h                 # Mask selection
│       ├── qrcode_item.h                 # Data segmentation
│       └── qrcode_list.h                 # Linked list operation
├── frameworks/                           # Core implementation code
│       ├── qrcode_generator.cpp          # Main entry of the QR code generator
│       ├── barcode_generator.cpp         # Main entry of the Code 128 barcode generator
│       ├── qrcode_version.cpp            # Version selection
│       ├── qrcode_string.cpp             # String parsing
│       ├── qrcode_stream.cpp             # Assembly coding
│       ├── qrcode_rscode.cpp             # RS coding
│       ├── qrcode_mask.cpp               # Mask selection
│       └── qrcode_item.cpp               # Data segmentation
├── test/unittest/common/                 # Unit test code
│       ├── barcode_generator_test.cpp    # Code 128 barcode tests
│       ├── qrcode_generator_test.cpp
│       ├── qrcode_version_test.cpp
│       ├── qrcode_stream_test.cpp
│       ├── qrcode_item_test.cpp
│       ├── qrcode_mask_test.cpp
│       └── qrcode_rscode_test.cpp
├── figures/                              # Architecture figures used by the READMEs
├── BUILD.gn                              # Build target (qrcodegen)
├── LICENSE                               # Apache License 2.0 text
├── README.md / README_zh.md              # English / Chinese documentation
├── bundle.json                           # Component metadata (Apache-2.0)
└── OAT.xml                               # Open source audit configuration
```

## Constraints

- The length of the input text is restricted by the version and error correction level. The actual available length is calculated at runtime. For example, with H-level error correction, the input character code cannot exceed the maximum data capacity of version 40 (about 1852 bytes). If the length exceeds this limit, the QR code cannot be generated.
- After the character code stream is entered, the QR code generator automatically selects the minimum version that can contain the data for encoding. When the version is 40, the maximum dimensions are 177 × 177 pixels.
- Only square QR codes are supported. Other shapes (such as rectangle and circle) are not supported.
- When the byte mode is used, UTF-8 encoding is used by default.
- For barcodes, the payload after preprocessing (spaces removed, `[FNC1]`..`[FNC4]` folded to one byte each) must not exceed 64 bytes. If the length exceeds this limit, the barcode cannot be generated.
- The barcode generator accepts ASCII 0x01..0x7F; 0x00 terminates the input string. Bytes greater than or equal to 0x80 (for example UTF-8 text) cannot be represented by Code 128 and make the encoder return `NULL`. Control characters 0x01..0x1F are encoded with code set A.
- The barcode generator emits modules only. It does not add quiet zones, and it does not produce pixel data or colors. The caller must reserve a quiet zone of at least 10 modules on both sides and scale each module to the required pixel width. Foreground and background colors are chosen by the caller.
- A barcode is one-dimensional, so only the horizontal module index is exposed. The caller renders every module with the full requested height.
- An empty string returns `NULL`. A string that becomes empty after preprocessing (for example only spaces) produces a valid empty-payload symbol of width 35.

## Compiling and Building

Run the following commands to perform compilation based on the target platform:

**Compile the QR code component for the 32-bit ARM system**

```bash
./build.sh --product-name {product_name} --ccache --build-target qrcode_generator
```

> **NOTE**
> **{product_name}** indicates the name of the supported platform, for example, **rk3568**. 

## Description

The component provides public APIs for system components or applications to generate QR codes and Code 128 barcodes.

### Data Structure Description

#### BarcodeImage

**BarcodeImage** is the return structure of the barcode generation function. The definition is as follows:

```c
typedef struct {
    uint32_t width;  /* Number of modules (bars and spaces) in the barcode */
    uint8_t *data;   /* Module data, 1 for bar and 0 for space, width bytes */
} BarcodeImage;
```

| Field| Type| Description|
|------|------|------|
| width | uint32_t | Number of modules (bars and spaces) in the barcode. Always at least 35.|
| data | uint8_t* | Pointer to the module buffer. Exactly **width** bytes long.|

**NOTE**
- Each byte represents one module. The value **1** indicates a bar, and **0** indicates a space.
- The buffer contains no quiet zone. The first module is the start code and the last module belongs to the stop pattern.
- `width` is always at least 35, and `(width - 13)` is always a multiple of 11, because every symbol character is 11 modules wide and the stop pattern is 13 modules wide.
- `data` is exactly `width` bytes long. The memory allocated to **data** must be released by calling **BarcodeImageFree()**; the function also releases the **BarcodeImage** structure itself.
- The generator keeps no global mutable state. After the optional memory hooks are initialized, `BarcodeImageEncodeString()` is safe to call concurrently from multiple threads.

#### QrcodeImage

**QrcodeImage** is the return structure of the QR code generation function. The definition is as follows:

```c
typedef struct {
    int32_t version;
    uint32_t width;
    uint8_t *data;
} QrcodeImage;
```

| Field| Type| Description|
|------|------|------|
| version | int32_t | QR code version for actual use. The value ranges from 1 to 40. (The version is automatically selected based on the input data.)|
| width | uint32_t | Width of the generated QR code image, in pixels.|
| data | uint8_t* | Pointer to the data buffer area of image pixels.|

**NOTE**
- The size of the **data** buffer is equal to **width** × **width** bytes.
- Each byte represents a pixel value. The value **0** indicates white, and a non-zero value indicates black.
- The memory allocated to **data** must be released by calling **QrcodeImageFree()**.

### API Description

<table><thead align="left"><tr id="row1"><th class="cellrowborder" valign="top" width="50.22%" id="mcps1.1.3.1.1"><p id="p1"><a name="p1"></a><a name="p1"></a>Name</p>
</th>
<th class="cellrowborder" valign="top" width="49.78%" id="mcps1.1.3.1.2"><p id="p2"><a name="p2"></a><a name="p2"></a>Description</p>
</th>
</tr>
</thead>
<tbody><tr id="row2"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p3"><a name="p3"></a><a name="p3"></a>QrcodeImage *QrcodeImageEncodeString(const char *text, QRCODE_ECC qrEcc)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p4"><a name="p4"></a><a name="p4"></a>Encodes the string code stream and outputs the QR code data.</p>
</td>
</tr>
<tr id="row3"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p5"><a name="p5"></a><a name="p5"></a>bool QrcodeGetModule(const QrcodeImage *qrCode, int32_t xPos, int32_t yPos)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p6"><a name="p6"></a><a name="p6"></a>Returns the color of the module (pixel) at the given coordinates, which is false, for light or true for dark. The top left corner has the coordinates (x=0, y=0).If the given coordinates are out of bounds, then false (light) is returned.</p>
</td>
</tr>
<tr id="row4"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p7"><a name="p7"></a><a name="p7"></a>void QrcodeImageFree(QrcodeImage *qrImage)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p8"><a name="p8"></a><a name="p8"></a>Releases the memory of the QR code data.</p>
</td>
</tr>
<tr id="row5"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p9"><a name="p9"></a><a name="p9"></a>void QrcodeMemInitHooks(const QrcodeMemHooks *hooks)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p10"><a name="p10"></a><a name="p10"></a>Initializes the custom memory allocation hook. The hook is shared by the QR code and barcode generators.</p>
</td>
</tr>
<tr id="row6"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p11"><a name="p11"></a><a name="p11"></a>BarcodeImage *BarcodeImageEncodeString(const char *text)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p12"><a name="p12"></a><a name="p12"></a>Encodes the string into a Code 128 barcode module sequence. The "[FNC1]".."[FNC4]" aliases are folded into their single-byte FNC characters and spaces are dropped. The payload after preprocessing must not exceed 64 bytes. ASCII 0x01..0x7F is supported; 0x00 terminates the input and bytes >= 0x80 make the function return NULL. Returns NULL on failure.</p>
</td>
</tr>
<tr id="row7"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p13"><a name="p13"></a><a name="p13"></a>bool BarcodeGetModule(const BarcodeImage *barcode, uint32_t xPos)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p14"><a name="p14"></a><a name="p14"></a>Returns the color of the module at the given horizontal index, which is false for a space or true for a bar. If the index is out of bounds, false (space) is returned.</p>
</td>
</tr>
<tr id="row8"><td class="cellrowborder" valign="top" width="50.22%" headers="mcps1.1.3.1.1 "><p id="p15"><a name="p15"></a><a name="p15"></a>void BarcodeImageFree(BarcodeImage *barcode)</p>
</td>
<td class="cellrowborder" valign="top" width="49.78%" headers="mcps1.1.3.1.2 "><p id="p16"><a name="p16"></a><a name="p16"></a>Releases the memory of the barcode data.</p>
</td>
</tr>
</tbody>
</table>

#### Error Correction Level Description

<table><thead align="left"><tr id="row5555555555555"><th class="cellrowborder" valign="top" width="20%" id="mcps1.1.3.2.1"><p id="p1111111111112"><a name="p1111111111112"></a><a name="p1111111111112"></a>Level</p>
</th>
<th class="cellrowborder" valign="top" width="20%" id="mcps1.1.3.2.2"><p id="p2222222222223"><a name="p2222222222223"></a><a name="p2222222222223"></a>Value</p>
</th>
<th class="cellrowborder" valign="top" width="20%" id="mcps1.1.3.2.3"><p id="p3333333333334"><a name="p3333333333334"></a><a name="p3333333333334"></a>Correction Capability</p>
</th>
<th class="cellrowborder" valign="top" width="40%" id="mcps1.1.3.2.4"><p id="p4444444444445"><a name="p4444444444445"></a><a name="p4444444444445"></a>Use Scenario</p>
</th>
</tr>
</thead>
<tbody><tr id="row6666666666666"><td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.1 "><p id="p7777777777778"><a name="p7777777777778"></a><a name="p7777777777778"></a>M (medium)</p>
</td>
<td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.2 "><p id="p8888888888889"><a name="p8888888888889"></a><a name="p8888888888889"></a>QRCODE_ECC_MEDIUM</p>
</td>
<td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.3 "><p id="p9999999999999"><a name="p9999999999999"></a><a name="p9999999999999"></a>About 15%</p>
</td>
<td class="cellrowborder" valign="top" width="40%" headers="mcps1.1.3.2.4 "><p id="p1010101010101"><a name="p1010101010101"></a><a name="p1010101010101"></a>General-purpose scenario, balancing capacity and error correction capability.</p>
</td>
</tr>
<tr id="row7777777777777"><td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.1 "><p id="p1111111111113"><a name="p1111111111113"></a><a name="p1111111111113"></a>H (high)</p>
</td>
<td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.2 "><p id="p2222222222224"><a name="p2222222222224"></a><a name="p2222222222224"></a>QRCODE_ECC_HIGH</p>
</td>
<td class="cellrowborder" valign="top" width="20%" headers="mcps1.1.3.2.3 "><p id="p3333333333335"><a name="p3333333333335"></a><a name="p3333333333335"></a>About 30%</p>
</td>
<td class="cellrowborder" valign="top" width="40%" headers="mcps1.1.3.2.4 "><p id="p4444444444446"><a name="p4444444444446"></a><a name="p4444444444446"></a>High-reliability scenarios (such industrial and healthcare).</p>
</td>
</tr>
</tbody>
</table>

**NOTE**
- A higher error correction level indicates a larger proportion of damage that can be recovered, but the available data capacity decreases accordingly.
- The error correction algorithm uses Reed-Solomon (RS) code.


### How to Use

Call the QR code generator API to encode the text into a QR code image.

```
QrcodeImage *qrImage = QrcodeImageEncodeString("https://openharmony.cn", QRCODE_ECC_MEDIUM);
if (qrImage != NULL) {
    // Use qrImage->data to generate a QR code image.
    // qrImage->width is the image width.
    // qrImage->version is the QR code version for actual use.
    // The qrImage data needs to be released after being used.
    QrcodeImageFree(qrImage);
}
```

To customize memory allocation:

```
QrcodeMemHooks hooks = {
    .mallocFunc = myMalloc,
    .freeFunc = myFree
};
QrcodeMemInitHooks(&hooks);
```

### Barcode Input Rules

| Input | Behavior |
|------|------|
| ASCII 0x21..0x7F | Encoded with code set A, B, or C, whichever is shortest |
| ASCII 0x01..0x1F | Encoded with code set A |
| `[FNC1]`..`[FNC4]` | Folded into the single-byte characters 0xF1..0xF4 |
| Literal 0xF1..0xF4 | Accepted as FNC characters |
| Space (0x20) | Dropped before encoding |
| Byte >= 0x80 (for example UTF-8) | Cannot be represented; the function returns `NULL` |
| Empty string | Returns `NULL` |
| String that becomes empty after preprocessing | Produces a valid empty-payload symbol of width 35 |
| Payload > 64 bytes after preprocessing | Returns `NULL` |

The encoder runs dynamic programming over code sets A, B, and C. It chooses the
start code and the switch characters that produce the shortest symbol, so
numeric runs are packed two digits per code and letter runs use code set B.

### Barcode Output Invariants

- `width >= 35`.
- `(width - 13) % 11 == 0`; every symbol character is 11 modules and the stop
  pattern is 13 modules.
- `data` contains exactly `width` bytes, each 0 (space) or 1 (bar).
- No quiet zone is included. The first module is the start code and the last
  module belongs to the stop pattern.

### How to Use the Barcode Generator

Call the barcode generator API to encode the text into a Code 128 module sequence.

```
BarcodeImage *barcode = BarcodeImageEncodeString("12345678");
if (barcode != NULL) {
    // barcode->width is the number of modules.
    // barcode->data[x] is 1 for a bar and 0 for a space.
    // Render each module with the required pixel width and the full height.
    BarcodeImageFree(barcode);
}
```

Query a single module instead of reading the buffer directly:

```
if (barcode != NULL) {
    for (uint32_t x = 0; x < barcode->width; x++) {
        bool isBar = BarcodeGetModule(barcode, x);
        // Draw the module at column x.
    }
}
```

Render the modules into an RGB565 buffer. The width is rounded down to an
integral multiple of the module count, matching the legacy behavior:

```
uint32_t dataPixel = targetWidth / barcode->width;   /* pixels per module */
if (dataPixel == 0) {
    /* The target is too narrow; enlarge it or reject the request. */
}
uint32_t alignWidth = barcode->width * dataPixel;
/* Fill the buffer with the background color, then paint the bars. */
```

GS1-128 payloads use the `[FNC1]` marker. `[FNC2]`, `[FNC3]`, and `[FNC4]` are
also accepted:

```
BarcodeImage *barcode = BarcodeImageEncodeString("[FNC1]0112345678");
```

### Rendering and Colors

The library returns modules only. The caller decides how each module becomes a
pixel, including the foreground (bar) color and the background color:

```
/* Foreground: bar color. Background: quiet zone and space color. */
uint32_t barColor = 0x000000;   /* RGB888 black */
uint32_t bgColor  = 0xFFFFFF;   /* RGB888 white */

/* 1. Fill the whole target rectangle with bgColor. */
/* 2. For every module x, if BarcodeGetModule(barcode, x) is true, paint the
 *    module-width column from top to bottom with barColor. */
/* 3. Reserve at least 10 modules of bgColor on both sides as the quiet zone. */
```

A barcode is one-dimensional: every module uses the full target height. The
caller may leave the background transparent only if the UI layer supports it;
the library itself has no alpha channel.

### Error Handling

| Situation | Return value |
|------|------|
| `text == NULL` | `NULL` |
| `text[0] == '\0'` | `NULL` |
| Payload > 64 bytes after preprocessing | `NULL` |
| Any byte >= 0x80 | `NULL` |
| Allocation failure | `NULL` |
| Success | Valid `BarcodeImage`, release it with `BarcodeImageFree()` |

`BarcodeGetModule()` returns `false` for a `NULL` barcode, a `NULL` data
pointer, a zero width, or an out-of-range index. `BarcodeImageFree()` accepts
`NULL` and a barcode whose `data` pointer is `NULL`.

**NOTE**
- The barcode generator does not add quiet zones. Reserve at least 10 modules on both sides when rendering.
- The barcode generator shares the memory hook with the QR code generator, so **QrcodeMemInitHooks()** only needs to be called once.
- The barcode generator keeps no global mutable state and is safe to call concurrently from multiple threads after the optional memory hooks have been initialized.
- The Code 128 symbol patterns are defined by **ISO/IEC 15417**. They are factual encoding tables, not copied from a third-party implementation.
- Colors are a rendering concern: the library exposes module values only. The `UIQrcode` component in `arkui_ui_lite` maps bars and spaces to `qrColor` and `backgroundColor`.

## Repositories Involved

- [third_party_bounds_checking_function](https://gitcode.com/openharmony/third_party_bounds_checking_function)
- [arkui_ui_lite](https://gitcode.com/openharmony/arkui_ui_lite)
- [arkui_ace_engine](https://gitcode.com/openharmony/arkui_ace_engine)
