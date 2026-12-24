# Tests

The host-side test suite covers the common string and memory helpers, number
formatting helpers, and `power2exp`. These functions can be tested without
booting the RISC-V kernel or accessing memory-mapped hardware.

Run the suite from the project root with:

```sh
make test
```

The tests are compiled with the host C compiler (`gcc` by default). Override
`HOST_CC` to use another compatible compiler:

```sh
make test HOST_CC=clang
```

Kernel, interrupt-controller, UART, process-switching, and virtual-memory
behaviour still require a RISC-V build and a QEMU run; they are not covered by
this host-side suite.
