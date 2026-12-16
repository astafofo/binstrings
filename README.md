# binstrings

Extract printable byte sequences from local files with offsets and optional output.

## Features

- Configurable minimum length
- hexadecimal offsets
- text export
- streaming reads.

## Requirements

C11 compiler and CMake 3.16+.

## Installation

```sh
cmake -S . -B build
cmake --build build
```

## Usage

```sh
binstrings --help
binstrings -n 6 sample.bin -o strings.txt
```

## License

MIT. See [LICENSE](LICENSE).

## Author

Astafofo: [GitHub](https://github.com/astafofo)
