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

> **Testing `buddy_init` in GDB:**
> 1. Run `make debug` in one terminal and `riscv64-elf-gdb kernel.elf` in another, then connect with `target remote localhost:1234`.
> 2. Set a breakpoint on `buddy_init` (`b buddy_init`), continue (`c`), and step until the end of the function (`finish` or `n`).
> 3. Inspect the saved bounds and free page count:
>    - `p/x ram_base`
>    - `p/x buddy_start`
>    - `p/x ram_end`
>    - `p free_pages` (should equal `(ram_end - managed_start) / PAGE_SIZE`)

> 4. Inspect the free lists with `p free_list`: only the orders that actually received aligned initial blocks should be non-null (`!= 0x0`). You can verify any block's page alignment by checking `(block_addr - ram_base) / PAGE_SIZE % (1 << order) == 0`.
> 5. Check `p allocated[0]` (and a few other indices): all entries must still be `0` right after `buddy_init`, since no block has been allocated yet.

> **Expected output (`p free_list`):**
> ```text
> {0x0, 0x0, 0x0, 0x0, 0x80050000, 0x80060000, 0x0, 0x80080000, 0x80100000, 0x80200000, 0x80400000, 0x80800000, 0x81000000, 0x82000000, 0x84000000, 0x0}
> ```
> Not all orders are populated because `buddy_init` greedily packs the free RAM (`0x80050000`–`0x88000000`) into the largest naturally aligned power-of-2 blocks:
> * **Order 15 (`0x0`):** represents all 128 MiB, which cannot be free since the kernel and `.bss` occupy the first 320 KiB (`0x80000000`–`0x80050000`).
> * **Orders 0–3 (`0x0`):** empty because free RAM starts cleanly on a 16-page boundary (page `80`), so no smaller leftover blocks are needed.
> * **Order 6 (`0x0`):** skipped because after order 5 (`0x80060000`), the cursor lands on `0x80080000` (page `128`), which is already aligned to order 7.
> * **Orders 4, 5, 7–14:** sum to `127.6875 MiB` (`128 MiB - 320 KiB`), matching the exact free RAM available. Empty lower orders will only be filled later when `buddy_alloc_pages` splits larger blocks.

