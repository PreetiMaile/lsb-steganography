# Security Policy

## Supported Versions

The latest commit on the `main` branch is actively maintained.

## Scope & Usage Notes

This project is an educational/portfolio C11 CLI tool implementing Least Significant Bit (LSB) steganography in uncompressed BMP images.

- **Obfuscation vs. Cryptography**: Standard LSB substitution hides data perceptually inside pixel LSBs but does **not** encrypt the payload. If confidentiality against active steganalysis is required, encrypt the secret file before embedding.
- **Safety Controls**: File extension parsing, output path buffer sizing (`256` bytes), decoded extension/file-size bounds validation, and binary file I/O checks are enforced to prevent buffer overflows and crashes on malformed inputs.

## Reporting a Vulnerability

If you discover a memory safety issue or parser bug, please report it via a private GitHub Security Advisory rather than disclosing exploit details publicly.
