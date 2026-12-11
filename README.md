## custom-http-c

A lightweight C library for making HTTP requests. This project provides simple APIs to perform GET, POST, and other HTTP methods, making it easy to integrate HTTP functionality into your C applications.

### Features

- Minimal dependencies
- Supports HTTP/1.1
- Easy-to-use API for GET and POST requests
- Customizable headers and request bodies

### Usage

1. Clone the repository:

```sh
git clone https://github.com/yourusername/custom-http-c.git
```

2. Include the header in your project:

```c
#include "custom_http.h"
```

3. Link against the library and use the provided functions to make HTTP requests.

### Building

Install required build tools and dependencies (for example, on Ubuntu):

```sh
sudo apt update
sudo apt install build-essential make gdb # essentials
sudo apt install clang clangd clang-format # alternative compiler, lsp, formatter
sudo apt install manpages-dev manpages-posix-dev
```

Use the provided Makefile to build the library:

```sh
make
```

Use the provided Makefile:

```sh
make
```

### License

MIT License
