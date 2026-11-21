# SDIO request failure tests

Run on Windows with Python and the Visual Studio C compiler installed:

```powershell
python tests/sdio/run_fault_tests.py --out C:/scratch/sdio-fault-tests
```

The runner initializes the MSVC x86 environment. A 32-bit test process preserves
the SDK's pointer-to-`uint32_t` conversions. Build products, logs, generated
translation units and source hashes go to `--out`.

The runner selects unchanged function bodies directly from the current SDK
sources and emits `#line` mappings to those source files. It compiles:

- SDIO request submission, completion/IRQ handling, DMA setup callbacks,
  controller recovery, retry and driver bounce copy paths.
- MMCSD request submission and block-device reads, including block bounce copies.
- HAL DMA abort, poll, channel ownership checks and channel release.

MMIO registers and RTOS services are deterministic fakes. DMA Init/Start are the
fault injection boundary. Request retry, error propagation, abort/poll and bounce
copy decisions are production code, not a second implementation of that logic.
The tests include an occupied preferred DMA channel and a different actual
channel so cleanup cannot silently target the preferred channel.

The 25 cases cover normal SD reads/writes and CMD53 reads/writes, first data or
command timeout followed by complete reconfiguration and success, response-index
retry, retry exhaustion, event timeout, CRC failure, multi-block STOP, DMA
DeInit/Init/Start failures, late writes, abort ownership failure, both bounce
layers and the 512 KiB boundary path, HAL poll timeout and DMA transfer error.
Ownership-failure cases intercept the assertion and verify that request/buffer
ownership has not been released. The production fallback also does not return
when assertions are disabled.

Use `--case NAME` to select cases. To compare an earlier revision, save its three
files as `baseline_drv_sdio.c`, `baseline_block_dev.c` and
`baseline_bf0_hal_dma.c` in a separate directory, then pass `--baseline DIR`.
The normal cases emit a deterministic `TRACE` for comparing hardware operation
order and timeout arguments. Failure cases should reject the vulnerable code.

`sources.json` records source hashes and selected function locations;
`results.json` records case results. A ten-second subprocess bound catches a
test that becomes stuck. This harness validates software sequencing under the
SDK HAL register semantics; real interrupt latency, bus transactions and card
behavior still require target validation. It does not build or link firmware.
