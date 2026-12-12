# Contributing to LSB Image Steganography (C CLI)

Thank you for your interest in contributing to this project.

## Development Workflow

1. Fork the repository and create a feature branch from `main`:
   ```bash
   git checkout -b feat/your-feature-name
   ```
2. Build with strict C11 warnings enabled and confirm zero warnings:
   - Windows (MinGW): `mingw32-make clean && mingw32-make`
   - Linux / macOS: `make clean && make`
3. Verify both encoding (`-e`) and decoding (`-d`) round-trips against `beautiful.bmp` and sample files (`secret.txt`, `hide.c`), confirming identical file hashes after extraction.
4. Do not commit compiled binaries (`*.o`, `*.exe`, `*.out`, `steganography`) or real confidential files.
5. Follow [Conventional Commits](https://www.conventionalcommits.org/) for commit messages (`feat:`, `fix:`, `docs:`, `refactor:`).
