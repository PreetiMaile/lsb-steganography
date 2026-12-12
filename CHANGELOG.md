# Changelog

All notable changes to this project will be documented in this file.

## [1.0.0] - 2026-12-12

### Added
- Command-line LSB BMP image steganography encoder (`-e`) and decoder (`-d`) in C11.
- Support for embedding and extracting `.txt`, `.c`, and `.sh` secret files inside uncompressed 24-bit BMP images.
- Capacity validation (`check_capacity`), magic-string verification (`$&`), and metadata embedding (extension size, extension, payload size).
- Cross-platform `makefile` building `main.c`, `encode.c`, and `decode.c` with `-Wall -Wextra -std=c11`.
- Documentation (`README.md` with illustrations and Mermaid charts, `LICENSE`, `CONTRIBUTING.md`, `SECURITY.md`, `.gitignore`).

### Fixed
- Switched all BMP and secret/output file streams from text mode (`"r"`, `"w+"`) to binary mode (`"rb"`, `"wb+"`) so Windows builds do not corrupt binary BMP payloads.
- Replaced unsafe `strstr(argv[i], ".")` calls with NULL-safe `strrchr` extension parsing to prevent segmentation faults on extensionless filenames and support multi-dot paths.
- Increased `MAX_FILE_SUFFIX` from `4` to `5` (fitting `.txt\0`, `.sh\0`, `.c\0`) and expanded `DecodeInfo.output_fname` to `256` bytes.
- Added missing `return` statements in `encode_magic_string` and `decode_secret_file_size`, `extn_size` bounds checks, and `FILE *` cleanup helpers (`close_encode_files`, `close_decode_files`).
- Removed stale compiled `a.out` binary from the repository.
