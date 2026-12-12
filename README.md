![LSB Image Steganography Banner](docs/images/project-banner.jpg)

# LSB Image Steganography (C11 CLI)

A modular command-line **Least Significant Bit (LSB) Image Steganography** tool written in C11 for embedding secret files (`.txt`, `.c`, `.sh`) inside uncompressed 24-bit `.bmp` images and extracting them back byte-for-byte with zero perceptible visual distortion.

---

## Table of Contents

- [1. Project Title](#1-project-title)
- [2. Project Overview](#2-project-overview)
- [3. Key Features](#3-key-features)
- [4. Illustrations, Charts & Visual Demonstrations](#4-illustrations-charts--visual-demonstrations)
- [5. Technology Stack](#5-technology-stack)
- [6. Project Architecture](#6-project-architecture)
- [7. Project Folder Structure](#7-project-folder-structure)
- [8. Installation and Setup](#8-installation-and-setup)
- [9. How to Run](#9-how-to-run)
- [10. Usage Guide](#10-usage-guide)
- [11. Working Methodology](#11-working-methodology)
- [12. Testing](#12-testing)
- [13. Future Improvements](#13-future-improvements)
- [14. Author](#14-author)
- [15. License](#15-license)

---

## 1. Project Title

**LSB Image Steganography (C11 CLI)** — BMP Bit-Level Data Embedding & Extraction (`lsb-steganography-c`)

---

## 2. Project Overview

**LSB Image Steganography** solves the problem of covertly transporting small source files, shell scripts, or text payloads inside standard uncompressed 24-bit BMP images (`beautiful.bmp`). By replacing only the **Least Significant Bit (Bit 0)** of consecutive RGB pixel bytes (`±1` channel intensity change per modified byte), the output image (`stego.bmp`) remains visually indistinguishable from the original cover image while carrying structured metadata (magic signature, file extension, payload size, and raw bytes) that the decoder extracts cleanly.

---

## 3. Key Features

- **Dual CLI Modes (`check_operation_type`)**:
  - `-e` (**Encode**): Embeds a secret file inside a `.bmp` cover image to produce a stego `.bmp` image.
  - `-d` (**Decode**): Extracts hidden metadata and reconstructs the original secret file with its original extension.
- **Multi-Format Secret File Support**: Validates and embeds `.txt`, `.c`, and `.sh` secret files (`read_and_validate_encode_args`).
- **Pre-Encode Image Capacity Check (`check_capacity`)**: Reads BMP width and height at byte offset `18` (`width * height * 3` RGB bytes) and verifies the image can accommodate the 54-byte header, metadata, and secret payload before writing.
- **Self-Describing Embedded Metadata**:
  - **Magic String (`MAGIC_STRING = "$&"`)**: Authenticates whether the BMP contains embedded stego data.
  - **Extension Size & Extension**: Encodes the secret file's extension length (32-bit integer) and extension characters (e.g., `.txt`).
  - **Secret Payload Size & Data**: Encodes the byte length (32-bit integer) followed by every secret byte at 8 RGB bytes per secret byte.
- **Cross-Platform Binary I/O & Safety**: Uses `"rb"` / `"wb+"` binary file streams, NULL-safe `strrchr` extension checks, bounded buffers (`MAX_FILE_SUFFIX = 5`, `output_fname[256]`), and clean `FILE *` closure on both success and failure.

---

## 4. Illustrations, Charts & Visual Demonstrations

### Bit-Level LSB Embedding Illustration

Each 8-bit secret character (MSB-first, bit `7` down to bit `0`) is written into the Least Significant Bit (`Bit 0`) of 8 consecutive RGB bytes in the BMP pixel array:

![LSB Bit Embedding Diagram](docs/images/lsb-bit-embedding.jpg)

### Cover vs. Stego Visual Comparison (`1024 × 768` BMP)

Modifying only Bit 0 of the first `304` pixel bytes out of `2,359,296` available RGB bytes (`~0.013%` of pixels) produces no human-visible difference between the original cover image and the generated stego image:

| Original Cover Image (`beautiful.bmp`) | Stego Image (`stego.bmp` with `secret.txt` embedded) |
| :---: | :---: |
| ![Cover Sample Preview](docs/images/cover-sample-preview.png) | ![Stego Sample Preview](docs/images/stego-sample-preview.png) |
| `2,359,351 bytes` (`1024 × 768`, 24-bit RGB) | `2,359,351 bytes` (`24-byte` payload embedded) |

### Stego Frame Byte-Budget Chart (`secret.txt`, 24 bytes)

The chart below illustrates the exact BMP byte allocation when embedding `secret.txt` (`24` bytes, `.txt` extension) into `beautiful.bmp` (`358` bytes touched out of `2,359,350` bytes):

```mermaid
xychart-beta
    title "BMP Stego Frame Allocation for 24-Byte Payload (Bytes)"
    x-axis ["BMP Header", "Magic ($&)", "Extn Size", "Extn (.txt)", "File Size", "Secret Data"]
    y-axis "Image Bytes Used" 0 --> 210
    bar [54, 16, 32, 32, 32, 192]
```

| Segment | Logical Data | Encoding Ratio | BMP Bytes Consumed |
| :--- | :--- | :---: | :---: |
| **BMP Header** | Unmodified 54-byte DIB/file header | `1:1` copy | `54` |
| **Magic String** | `"$&"` (`2` bytes) | `8 RGB bytes / byte` | `16` |
| **Extension Size** | `4` (`int`, 32 bits) | `1 bit / RGB byte` | `32` |
| **Extension** | `".txt"` (`4` bytes) | `8 RGB bytes / byte` | `32` |
| **Secret File Size** | `24` (`int`, 32 bits) | `1 bit / RGB byte` | `32` |
| **Secret Payload** | `secret.txt` (`24` bytes) | `8 RGB bytes / byte` | `192` |
| **Remaining Pixels** | Unchanged cover pixel tail | `1:1` copy | `2,358,993` |

---

## 5. Technology Stack

| Category | Technology | Purpose |
| :--- | :--- | :--- |
| **Language** | C (`-std=c11`) | Bitwise LSB manipulation, CLI argument parsing, file I/O |
| **Compiler** | GCC (`gcc`, verified with MinGW GCC 6.3.0) | Compilation and linking |
| **Build Automation** | GNU Make (`mingw32-make` / `make`) | Cross-platform build via `makefile` |
| **Standard Libraries** | `stdio.h`, `string.h` | Binary file streams (`fopen`, `fread`, `fwrite`, `fseek`) and string parsing |
| **Target Image Format** | 24-bit Uncompressed BMP | Predictable 54-byte header + raw RGB pixel array |

---

## 6. Project Architecture

The application splits CLI dispatch, encoding, decoding, and shared constants into modular C headers and translation units:

```mermaid
flowchart TD
    CLI["main.c<br/>CLI Dispatch (-e / -d)"] --> Types["types.h & common.h<br/>Status, OperationType, MAGIC_STRING"]
    CLI -->|"-e Encode"| Enc["encode.c / encode.h<br/>EncodeInfo Pipeline"]
    CLI -->|"-d Decode"| Dec["decode.c / decode.h<br/>DecodeInfo Pipeline"]
    Enc --> Cover["Cover BMP (beautiful.bmp) +<br/>Secret File (.txt / .c / .sh)"]
    Enc --> Stego["Stego BMP (stego.bmp)"]
    Dec --> Stego
    Dec --> Out["Recovered Secret File (output.txt)"]
```

### Encode & Decode Workflow Sequence

```mermaid
sequenceDiagram
    actor User
    participant Main as main.c
    participant Encode as encode.c
    participant Decode as decode.c
    participant BMP as stego.bmp

    User->>Main: steganography -e beautiful.bmp secret.txt stego.bmp
    Main->>Encode: read_and_validate_encode_args() + do_encoding()
    Encode->>BMP: Copy 54B header -> Embed "$&" -> Extn Size -> ".txt" -> Size -> Data -> Tail
    Encode-->>User: Encoded Secret Data to [stego.bmp]

    User->>Main: steganography -d stego.bmp output
    Main->>Decode: read_and_validate_decode_args() + do_decoding()
    Decode->>BMP: Skip 54B header -> Verify "$&" -> Read Extn & Size -> Extract Payload
    Decode-->>User: Decoded Secret Data to [output.txt]
```

---

## 7. Project Folder Structure

```text
lsb-steganography-c/
├── .gitignore                          # Excludes compiled binaries, object files, IDE/OS metadata
├── CHANGELOG.md                        # Version history and bug-fix summary
├── CONTRIBUTING.md                     # Build, test, and PR guidelines
├── LICENSE                             # MIT License
├── README.md                           # Project documentation with illustrations and charts
├── SECURITY.md                         # Security notes and reporting policy
├── beautiful.bmp                       # Sample 1024x768 24-bit BMP cover image
├── common.h                            # Defines MAGIC_STRING ("$&")
├── decode.c                            # LSB extraction and secret file reconstruction
├── decode.h                            # DecodeInfo struct and decoder prototypes
├── docs/
│   └── images/
│       ├── cover-sample-preview.png    # PNG preview of beautiful.bmp
│       ├── lsb-bit-embedding.jpg       # Bit-level LSB embedding diagram
│       ├── project-banner.jpg          # Repository hero banner
│       └── stego-sample-preview.png    # PNG preview of stego.bmp
├── encode.c                            # Capacity check and LSB embedding pipeline
├── encode.h                            # EncodeInfo struct and encoder prototypes
├── hide.c                              # Sample .c secret payload for testing
├── main.c                              # CLI entry point and argument router
├── makefile                            # Cross-platform GCC C11 build configuration
├── output.txt                          # Sample decoded output file
├── secret.txt                          # Sample .txt secret payload
├── stego.bmp                           # Sample stego BMP generated from beautiful.bmp + secret.txt
└── types.h                             # Status, OperationType enums and uint typedef
```

---

## 8. Installation and Setup

### Prerequisites

- **C Compiler**: GCC (`gcc`) supporting C11
- **Build Tool**:
  - **Windows**: MinGW with `mingw32-make` (verified with MinGW GCC 6.3.0)
  - **Linux / macOS**: `make` and `gcc`

### Build Steps

1. **Clone the repository**:
   ```bash
   git clone <repository-url>
   cd lsb-steganography-c
   ```

2. **Compile the executable**:
   - **Windows (PowerShell / CMD with MinGW)**:
     ```powershell
     mingw32-make
     ```
     Produces `steganography.exe`.
   - **Linux / macOS**:
     ```bash
     make
     ```
     Produces `steganography`.

3. **Environment Variables & Database Setup**:
   - No `.env` file, API keys, or external services are required.

---

## 9. How to Run

### Encode a Secret File into a BMP Image

- **Windows**:
  ```powershell
  .\steganography.exe -e beautiful.bmp secret.txt stego_out.bmp
  ```
- **Linux / macOS**:
  ```bash
  ./steganography -e beautiful.bmp secret.txt stego_out.bmp
  ```
*(If the 4th argument is omitted, the output defaults to `stego.bmp`.)*

### Decode a Secret File from a Stego BMP Image

- **Windows**:
  ```powershell
  .\steganography.exe -d stego_out.bmp recovered
  ```
- **Linux / macOS**:
  ```bash
  ./steganography -d stego_out.bmp recovered
  ```
*(If the 3rd argument is omitted, the output base name defaults to `output`, with the embedded extension appended automatically—e.g., `output.txt`.)*

To clean build artifacts:
- **Windows**: `mingw32-make clean`
- **Linux / macOS**: `make clean`

---

## 10. Usage Guide

### Supported Flags & Arguments

| Mode | Command Syntax | Supported Inputs | Default Output |
| :--- | :--- | :--- | :--- |
| **Encode** | `<bin> -e <cover.bmp> <secret.(txt\|c\|sh)> [stego.bmp]` | 24-bit `.bmp` cover; `.txt`, `.c`, or `.sh` secret | `stego.bmp` |
| **Decode** | `<bin> -d <stego.bmp> [output_name]` | Stego `.bmp` containing `$&` magic string | `output.<ext>` |

### Example Terminal Session

```text
> .\steganography.exe -e beautiful.bmp secret.txt test_stego.bmp
----Selected Encoding----
Read & validate arguements....[.txt][Done]
>>Opening Required files....[Done]
>>Checking Image Capacity....[width = 1024][height = 768][Done]
>>Copiying BMP header to output file....[Done]
>>Encoding Magic String....[Done]
>>Encoding secret file Extension Size....[Done]
>>Encoding secret file Extension....[Done]
>>Encoding secret File Size....[Done]
>>Encoding Secret Data....[Data]
>>Copying Remaining image data to output file....[Done]
----Enconded Secret Data to file [test_stego.bmp]----

> .\steganography.exe -d test_stego.bmp test_decoded
----Selected Decoding----
Read & Validate arguments....file::test_decoded
[Done]
>>Opening Required Files....[Done]
>>Skipping Header....[Done]
>>Deocoding Magic String....[$&][Done]
>>Decoding Extension Size....[4][Done]
>>Deconding Extension of secret file ....[.txt][Done]
>>Decoding Secret file Size....[24][Done]
>>Opening output file....[test_decoded.txt][Done]
>>Decoding Secret data....[Done]
----Decoded Secret Data to file [test_decoded.txt]----
```

---

## 11. Working Methodology

```mermaid
flowchart LR
    H["Bytes 0..53<br/>BMP Header (Copied)"] --> M["Bytes 54..69<br/>Magic String '$&' (16B)"]
    M --> ES["Bytes 70..101<br/>Extn Size int (32B)"]
    ES --> E["Bytes 102..133<br/>Extn '.txt' (32B)"]
    E --> FS["Bytes 134..165<br/>Secret Size int (32B)"]
    FS --> D["Bytes 166..165+8N<br/>Secret Payload (8*N B)"]
    D --> T["Remaining Pixel Tail<br/>Copied Verbatim"]
```

1. **Argument Validation**: `check_operation_type()` inspects `argv[1]` for `-e` or `-d`, then `read_and_validate_*_args()` checks file extensions via `strrchr`.
2. **Capacity Check**: `get_image_size_for_bmp()` seeks to offset `18`, reads `width` and `height`, computes `width * height * 3`, and confirms it meets `54 + (2 + 4 + 4 + 4 + size_secret_file) * 8`.
3. **Bit-Level Substitution**:
   - `encode_byte_to_lsb()` clears bit 0 of each image byte (`image_buffer[i] & 0xFE`) and inserts each secret bit from MSB to LSB.
   - `encode_size_to_lsb()` encodes 32-bit integers across 32 image bytes.
4. **Extraction**: `do_decoding()` skips 54 bytes (`skip_bmp_header`), reconstructs and compares `MAGIC_STRING` (`"$&"`), reads extension size, extension, and secret length, creates `<output_name><extn>`, and writes each decoded byte (`decode_byte_from_lsb`).

---

## 12. Testing

No automated unit-test framework is bundled; verification is performed through strict C11 compilation and end-to-end round-trip integrity checks:

1. **Clean Warning-Free Build**:
   ```powershell
   mingw32-make clean
   mingw32-make
   ```
   Compiles `main.c`, `encode.c`, and `decode.c` with `-Wall -Wextra -std=c11`.

2. **Encode/Decode SHA-256 Round-Trip Check (Windows PowerShell)**:
   ```powershell
   .\steganography.exe -e beautiful.bmp secret.txt test_stego.bmp
   .\steganography.exe -d test_stego.bmp test_decoded
   (Get-FileHash secret.txt).Hash -eq (Get-FileHash test_decoded.txt).Hash
   ```
   Verified output: `True` (exact byte-for-byte recovery of `"My password is SECRET ;)"`).

---

## 13. Future Improvements

- Add optional symmetric encryption (e.g., XOR/AES key-derived stream) before LSB embedding so payloads are both hidden and encrypted.
- Support arbitrary secret file extensions (e.g., `.png`, `.pdf`, `.bin`) with dynamic `extn` sizing rather than restricting to `.txt`, `.c`, `.sh`.
- Add CLI progress bars or quiet mode (`-q`) and automated unit/integration tests in CI.
- Support PNG/PPM cover images or multi-bit LSB (`2-LSB`) trade-offs with PSNR quality reporting.

---

## 14. Author

**Mahesh Sindam**

*(Original source header comments in `main.c` are preserved as provided.)*

---

## 15. License

This project is licensed under the **MIT License**. See the [LICENSE](LICENSE) file for full details.
