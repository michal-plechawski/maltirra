# macOS ARM64 platform

This directory contains the native macOS ARM64 implementations and build entry
point. The build compiles every C++
translation unit below `src/` except for the Windows-only
`src/platform/Windows_x64` subtree.

The main menu follows the Windows layout as closely as possible and is built
from the same `src/Altirra/res/menu_default.txt` resource. Keep command names,
groups and ordering there; avoid independent native top-level menu definitions.
The macOS application/Edit/Window conventions are additions around this layout.
Commands whose native frontend is unfinished remain visible and disabled.

Run it on Apple Silicon macOS with:

```sh
bash src/platform/macOS_arm64/build.sh
```

Objects and the build manifest are written to `obj/macOS_arm64`. The portable
test runner is written to `out/macOS_arm64/AltirraPortableTests`. Object reuse
is content-based, so a restored GitHub Actions cache remains useful after a
fresh checkout with different file timestamps.

For local test development, build just the runner:

```sh
bash src/platform/macOS_arm64/build.sh --tests-only
out/macOS_arm64/AltirraPortableTests Altirra_Happy810ConfigDefaultsAndRate
```

This mode compiles the runner's sources and links its executable, sharing the
same content-based object cache as a full build. It skips application and
firmware linking, help generation, signing and ZIP packaging. The app bundle
and the full-build manifest are updated by the default command only. Both modes
report the time spent checking/compiling objects and linking the runner; the
full build also reports application and packaging times.

The full shared `ATSimulator` now boots the bundled Altirra OS and ATBasic on
macOS through the real CPU, memory bus and peripheral services. Integration
tests type a BASIC calculation through POKEY, execute XEX code, restore complete
snapshots and rewind, and display CPU-driven firmware frames in an AppKit view.
The build also creates the standalone `out/macOS_arm64/Altirra.app` and
`Altirra-macOS-arm64.zip` for Apple Silicon macOS 15 or later. Open the app in
Finder, or run its `Contents/MacOS/Altirra` executable. It uses its own AppKit
renderer, native menus and keyboard/text input, with real media loading,
snapshot save/restore, pause/reset, BASIC and PAL/NTSC controls, device status,
watches, indicator layout and the audio monitor/oscilloscope. F2/F3/F4 are
Start/Select/Option in the default layout (or 1200XL F1-F4 when enabled);
F5 resets (Shift-F5 cold resets), and F7 is Break. The shared shortcut tables
also provide held F1 warp, F9 pause, Ctrl-F7 PAL/NTSC, Alt-Backspace slow motion
and Alt-Return fullscreen. Command-key menu equivalents remain native macOS
shortcuts.

The View menu also provides the original filter/sharpness/stretch choices and
interactive Pan/Zoom Tool, including native trackpad magnification. Input >
Recalibrate Light Pen/Gun uses the original two-trigger calibration flow with
native crosshair/prompt presentation; Escape cancels the active display tool.
Input > Light Pen/Gun... provides the original correction/noise configuration
in a native modal panel, with persistent settings and calibration offsets in
the shared default profile.

Firmware, mechanical audio samples, images, HTML help and licenses are packaged
inside the app. `python3 src/platform/macOS_arm64/smoke-app.py
out/macOS_arm64/Altirra.app` validates the resources, copies the app outside the
repository, then boots BASIC and enters `PRINT 2+2` through its actual
`NSTextInputClient`, requiring the answer `4` and another `Ready` prompt. CI
runs the same check and uploads the app ZIP, preserving executable permissions.

The rest of the native configuration/frontend, debugger, native host tracing
and remaining platform features are still in development.
The component notes below record successive porting checkpoints; the final
section describes the latest integration and validation.

The shared GTIA scanline renderer (`src/Altirra/source/gtiarenderer.cpp`) now
uses platform-specific SSSE3 kernels on Windows and bounded NEON kernels on
macOS. `Altirra_GTIARenderer` checks pixel output, partial spans, register
timing, SECAM, priority, light-pen sensing, and JSON snapshot continuation
(including in-flight GTIA mode transitions) on both platforms.

`Altirra_GTIADisplayMac` connects actual indexed GTIA output and the Atari
palette generator to a native AppKit window/display and checks its rendered
pixels against captures. The separate `Altirra_SimulatorMacBootFrame` integration
test drives that same production presentation path from the complete machine.

The full software artifacting engine (`src/Altirra/source/artifacting.cpp`)
is shared too: indexed/RGB conversion, NTSC/PAL artifacting (including 14MHz
high artifacting), signed output, color correction, scanlines, frame blending,
monochrome persistence, and adaptive deinterlacing. The existing SSE2 and NEON
kernels remain selected for their respective CPUs. Portable tests cover the
engine, every default artifacting parameter, and exact fixed-point kernel
oracles. Suspend/resume is checked against uninterrupted processing, including
PAL delay history and palette/filter changes during temporary updates.

The native GTIA display test additionally submits processed NTSC/PAL output
through the AppKit RGB display path at both resolutions.

Diagnostic text formatting and file logging are shared in `consoletext.cpp`.
Both formatted APIs work without a GUI when a log is open; timed messages use
the real Windows ANTIC or an explicitly installed machine-timing provider.
macOS does not fabricate beam positions before machine integration.

The native macOS diagnostic console (`console_macos.mm`) uses a read-only,
selectable NSTextView in a resizable AppKit window, with monospaced text and
horizontal/vertical scrolling. Output does not implicitly open a window.
Call `ATOpenConsole()` or `ATConsoleCreateMac()` on the main thread; serialize
shared output and hook changes on that thread too. Each Write accepts a complete
UTF-8 message, falling back to Latin-1 for legacy byte strings. This is the
diagnostic output panel, not yet a debugger command interpreter.

`Altirra_ConsoleText` checks formatting, beam tags, buffer limits, and actual
log-file bytes on both platforms. `Altirra_ConsoleMac` exercises native text,
Unicode, resizing, closure/reopening, and closure during text-storage callbacks.

The complete VBXE core and device wrapper (`src/Altirra/source/vbxe.cpp`) are
shared: MEMAC A/B mappings, CPU/ANTIC access, blitter DMA and scheduled IRQs,
XDL overlays (bitmap and 80-column text), palettes, and device snapshots. The
core keeps the original algorithms and uses the shared diagnostic console.
Packed character-generator stores no longer alias byte arrays as uint32.

`Altirra_VBXEMemory`, `Altirra_VBXEBlitter`, `Altirra_VBXEVideo`, and
`Altirra_VBXEDevice` use the real memory manager, scheduler, IRQ controller,
palette generator, artifacting engine, and production device factory. Tests
cover MEMAC priority/access bits/window truncation, wrapped multi-row DMA,
completion/ack/reset/shutdown IRQs, guarded SR/HR/text scanlines, palette RAM,
text attribute fetches across the end of RAM, pending-register snapshots,
U1MB register-page overrides, and live backing-RAM
changes. Owned RAM is saved; externally shared RAM is intentionally not saved
by the VBXE device. This is component verification, not a booted Atari machine:
Simulator/application wiring remains to be ported.

The complete GTIA emulator (`src/Altirra/source/gtia.cpp`) is now shared too:
registers, players/missiles, collisions, trigger/switch callbacks, scanlines,
frame allocation/recycling, artifacting, and VBXE RGB rendering. The shared
core calls platform playfield unpackers: Windows retains SSE2 for complete
aligned blocks, while macOS uses bounded NEON blocks; tails never access
padding around the caller's buffers. Empty playfield spans are no-ops.
Standalone heap instances explicitly initialize synchronization, sprite lists,
output pointers, and scanline state instead of relying on static zeroing.

`Altirra_GTIARegisters`, `Altirra_GTIASnapshot`, and `Altirra_GTIAPlayfield`
cover callbacks, SECAM line-edge trigger timing, real serialized snapshots,
pending register changes on repeated restoration, and exact kernel bytes and
bounds. GTIA snapshots now preserve the synchronization cursor; older snapshots
without it default to the start-of-line baseline.

`Altirra_GTIAFrameMac` drives actual 262-line GTIA frames into an attached
AppKit display, then checks captured playfield/background pixels. It also binds
the real VBXE, programs a repeated SR XDL in its RAM, and checks both the
produced RGB frame and native capture against color-corrected palette output.
The deterministic test clock supplies ANTIC-facing inputs; this is not yet a
CPU-driven/booted machine. The display queue and rendering are production code.

The complete ANTIC emulator (`src/Altirra/source/antic.cpp`) is shared:
display-list execution, bitmap/text decode, scrolling, player/missile DMA,
refresh, WSYNC/RDY, NMI timing, tracing, and save states. Its platform kernels
keep SSE2 on Windows x64 and use bounded NEON text decode on macOS; the scalar
refresh contract is also checked on Windows, including the last valid refresh
cycle (106). The 128-byte DMA-pattern alignment and ring-buffer padding remain
intact. ANTIC cancels all scheduler callbacks at shutdown; the Windows simulator
explicitly detaches it before its scheduler and bus are destroyed.

`Altirra_ANTICRegisters`, `Altirra_ANTICTiming`, `Altirra_ANTICSnapshot`, and
`Altirra_ANTICKernels` cover masks and delayed CHBASE writes, WSYNC, DLI/VBI/RNMI,
serialized mid-line buffer/cursor continuation, repeated restoration, pending
event replacement, malformed queue/offset rejection, shutdown cancellation,
and exact SIMD/scalar bytes and bounds. Snapshot restoration fixes include the
queued-write index, copying the actual line buffers, retaining ring offsets,
and remembering the WSYNC held-bus value.

`Altirra_ANTICFrameMac` runs a real RAM-resident text display list through ANTIC
DMA and GTIA, then captures its native AppKit display. It checks display-list,
screen-name and glyph fetches, display-list history, indexed framebuffer bytes,
and captured palette RGB values. The test supplies a memory bus and clocks, not
a CPU or the full simulator; booting a machine and application wiring still
remain to be implemented.

The complete PIA core (`src/Altirra/source/pia.cpp`) is shared: port direction
and output registers, combined external and dynamic inputs, output callbacks,
CA/CB control and IRQ latches, floating port-B input decay, tracing, and saved
states. Counted-input kernels retain SSE2 on Windows x64 and use NEON on macOS;
both operate on exactly 32 aligned bytes and keep the original wrapping counts.

`Altirra_PIAInputs`, `Altirra_PIARegisters`, `Altirra_PIAIRQ`,
`Altirra_PIAFloating`, `Altirra_PIASnapshot`, and `Altirra_PIACountedInputs`
cover input allocation/exhaustion/reuse, callback filtering, dynamic inputs on
both ports, control edges and IRQ acknowledgement, scheduler-relative decay,
real JSON snapshot restoration, and scalar/SIMD equivalence with buffer guards.
Removing a non-final dynamic port-B input now moves the last entry from port B,
not port A. Restored PIA latches also reconcile their shared IRQ contributions
during `PostLoadState`, including loading a clear state over an asserted IRQ.

`Audio_PokeyRegisters` and `Audio_PokeyTimers` exercise the existing production
POKEY core with its real scheduler and renderer tables. Timer tests check the
cycle immediately before and at IRQ assertion for fast timer 1 and slow timers
2/4 at both 64 kHz and 15 kHz, retaining the divider phase after SKCTL reset and
STIMER reload. They also verify active-low status and IRQEN acknowledgement.
These remain component tests: complete simulator/application wiring is still
needed before a machine can boot on macOS.

CPU profiling's complete history-analysis layer is shared in
`src/Altirra/source/profilebuilder.cpp`: sessions and ownership, instruction,
function, call-graph, basic-block and BASIC-line profiling, auxiliary counters,
automatic frame boundaries, frame merging, and inclusive call-graph statistics.
The original live `ATCPUProfiler` collector is also shared and now receives
history from the real main CPU. CPU status flags live in
the shared `cpuflags.h`, with their original values retained.

`Altirra_ProfileBuilder`, `Altirra_ProfileCounters`, `Altirra_ProfileFrames`,
and `Altirra_ProfileCallGraph` verify all five analysis modes, overlapping
history batches, global addresses, taken/untaken branches and page crossings,
redundant operations, call/return and IRQ contexts, PC/function/VBlank frame
boundaries, discarded intervals, and exact exclusive/inclusive cycle totals.
Session reuse and self-move retain correct ownership. Merging now preserves
separate main/interrupt rows at the same PC; BASIC-line and call-graph address
records explicitly initialize their context instead of exposing allocator bits.
These are deterministic history-analysis tests. Separate main-CPU tests below
exercise execution and live collection; full simulator wiring remains unfinished.

The CPU heat-map analysis (`src/Altirra/source/cpuheatmap.cpp`) is now shared:
64K memory provenance/access/bit-validity tracking, register and stack
propagation, the original opcode coverage, early/normal trap configuration,
and diagnostic output through the real simulator event manager and console.
Its common entry point takes the post-instruction stack pointer; the Windows
adapter retains the existing CPU-shaped API and obtains that value from the
real CPU. No substitute CPU or reduced opcode implementation is used.

`Altirra_CPUHeatMapMemory`, `Altirra_CPUHeatMapPropagation`,
`Altirra_CPUHeatMapStack`, `Altirra_CPUHeatMapTraps`, and
`Altirra_CPUHeatMapDiagnostics` cover full-map/range clipping, all load/store
and memory ALU addressing variants, all 24 memory read-modify-write variants,
known/unknown data, stack wrapping, isolated trap flags, early/normal switching,
and separately known N/V diagnostic bits. Large test instances are heap-owned
for Windows' default stack limit. Regression fixes include LDX Z validity
using X instead of A, hardware-store trap selection, hardware RMW classification
and preservation, INC/DEC RAM provenance, and the diagnostic V-bit mask.
Immediate arithmetic keeps the original heat-map lineage behavior.
This layer analyzes completed instructions; it does not itself execute a CPU.
The main CPU and its heat-map adapter are now shared too; complete
simulator/application integration remains to be ported.

The complete CPU verifier (`src/Altirra/source/verifier.cpp`) is shared,
including address-zero, non-canonical hardware, indexed 64K wrap, stack,
IRQ/NMI register preservation and recursion, kernel-entry, SIO calling and
display-list loading checks, plus abnormal-DMA notifications. Its connections
read explicit CPU observations and machine services; the Windows adapter binds
them to the real CPU, simulator memory/ROM queries, and ANTIC. Observations and
flag/mapping queries remain live across synchronous failure callbacks, rather
than caching an instruction-wide snapshot. CPU mode definitions now share the
original byte-sized `cpumode.h` enum.

`Altirra_CPUVerifierAddressing`, `Altirra_CPUVerifierStack`,
`Altirra_CPUVerifierInterrupts`, `Altirra_CPUVerifierKernel`, and
`Altirra_CPUVerifierMachine` cover all original indexed-opcode lists, hardware
alias boundaries, emulation/native stack checks, IRQ/NMI bookkeeping and reset,
callback registration/reinitialization/shutdown, sorted kernel exceptions,
live callback changes, and actual ANTIC display-list enable/address state with
modular half-open SIO read ranges. Large ANTIC fixtures are heap-owned for the
Windows stack limit. PEA/PEI now check two-byte pushes, not pops; legal kernel
entry exceptions no longer skip independent SIO checks. Out-of-range exception
addresses cannot truncate and corrupt the sorted 16-bit set. Display-list
overlap retains the original console-only warning behavior.
Reentrant shutdown from either notifying SIO/ROM check stops the current
instruction's remaining checks before accessing released machine connections;
later observer entry points are harmless after shutdown. A per-initialization
lifetime token also permits synchronous deletion by the failure callback
(the real simulator's disable path) without reading the destroyed observer.
These verify the original observer. Main CPU execution is now shared too;
remaining debugger dependencies and full machine/application wiring are unfinished.

The complete breakpoint manager (`src/Altirra/source/bkptmanager.cpp`) is shared:
per-target PC and instruction breakpoints, primary-CPU global XPC matching,
24-bit read/write breakpoints, half-open ranges, 256-byte memory trap layers,
event policies, and noisy/silent interrupt selection. A Windows adapter binds
the original CPU/simulator API to actual machine methods; secondary targets
retain the existing debugger breakpoint interface. Memory traps run through
the real shared memory manager and pass through to RAM; debugger/ANTIC reads
do not spuriously report CPU access breakpoints.

`Altirra_BreakpointPC`, `Altirra_BreakpointInstructions`,
`Altirra_BreakpointTargets`, `Altirra_BreakpointMemory`, and
`Altirra_BreakpointRanges` cover ID allocation/reuse, aliases and XPC, ordinary
and instruction traps, detach/reattach, synchronous one-shot removal and
pending-ID reuse, shutdown, overlapping ranges, bank isolation, and overflow-
safe range clipping. A real `ATCoProc6502` executes an LDA before stopping at
the next PC through the production target breakpoint implementation; its
scheduler has a bounded deadline. Separate main-CPU execution tests are
described below.

Clearing the final instruction breakpoint now restores the correct addresses
on its own target. Reattachment restores retained breakpoint metadata; clearing
a range preserves the attribute-gate union of all banks. Dispatch snapshots
and generations make one-shot mutation and immediate ID reuse safe. Shutdown
invalidates the dispatch lifetime and releases target handlers and memory
layers, including repeated shutdown/reinitialization. Both platforms run
`Altirra_MainCPUBreakpoints` against the actual main CPU: setting every
breakpoint retains the correct internal count, and clearing all removes only
the breakpoint bits before ordinary PC breakpoints are restored.

The full disassembler (`src/Altirra/source/disasm.cpp`) is shared, retaining
the 6502/65C02/65C816 tables, Z80 prefix families, 8048/8051 and 6809 decoders,
operand spans, live/history references, labels, opcode lengths, anchor search,
and width prediction. The explicit formatter takes optional symbol/path-label
services without global machine state. The Windows adapter retains the legacy
entry points bound to the real debugger, CPU and simulator; portable callers
use the explicit services and existing debug-target interface. CPU submode
definitions now share `cpumode.h` with their original byte-sized values.

`Altirra_Disasm6502`, `Altirra_DisasmOtherCPUs`, `Altirra_DisasmContext`,
`Altirra_DisasmReferences`, `Altirra_DisasmSymbols`, and
`Altirra_DisasmPrediction` check instruction goldens, every opcode in the
6502-family width states, all base-byte values for other decoders and Z80
prefixes, register conversion, bank-wrapped instruction capture, live versus
historical indirect addresses, access widths, symbol flags, namespaces,
operand/comment bounds, and exhaustive valid P/E prediction combinations.
The reference fixture has actual separate 24-bit RAM backed by the production
memory manager; fat fixtures are heap-owned. Address-read comparisons do not
depend on the compiler's evaluation order for independent debug reads.

Regressions fix NMOS indirect JMP's page wrap, 65C816 indirect JMP's PBK,
8051 context selection and AJMP's post-instruction 2K page, wrapped branch
symbol requests, disabled bit-branch symbols, and long `cart:` PC prefixes.
These are debugger-component tests. Complete simulator/application integration
still remains to be ported before an Atari can boot.

The complete main CPU is shared in `cpu.cpp`, `cpumachine.inl`, `cpu6502.cpp`,
`cpu6502ill.cpp`, `cpu65c02.cpp`, and `cpu65c816.cpp`. This retains the original
cycle engine, all decoder tables including undocumented 6502 instructions,
65C816 emulation/native widths, accelerated execution, slow-bus retries,
interrupts, hooks, debugger steps, execution history, and snapshots. The CPU's
heat-map binding and live profiler collector are shared as well. Windows keeps
its legacy simulator-bound disassembly console adapter; the macOS adapter reads
the attached CPU memory bus through explicit disassembler services.

`Altirra_MainCPU6502`, `Altirra_MainCPU65C02`, `Altirra_MainCPU816`, and
`Altirra_MainCPUAcceleration` execute real programs through the production CPU,
memory manager, and schedulers. They check addressing and bank/page crossings,
cycle counts, decimal arithmetic, stack/control flow, read-modify-write bus
transactions, undocumented instructions, native widths, DMA, and slow handlers.
`Altirra_MainCPUHistory`, `Altirra_MainCPUSnapshot`, and `Altirra_MainCPUDebug`
check wraparound at `$FFFF`, 24 snapshot cut points with continued bus timing
and memory comparisons, actual breakpoint/hook dispatch, and IRQ/NMI entry/RTI.
`Altirra_MainCPUDiagnostics` verifies bus-backed reference formatting and native
macOS diagnostic output without generating CPU accesses or inventing a clock.
Large fixtures are heap-owned for Windows' default stack limit.

`Altirra_CPULiveProfiler` collects real executing CPU history in all five modes,
checks frame lengths and BASIC line memory, the two-scanline sampling cadence,
restart/end, and destruction with pending scheduler callbacks. Regressions fix
debugger P/E/D setters' decode selection and index truncation, history-map
indexing at `$FFFF`, the reported breakpoint count, and accelerated snapshot
phase restoration. History register copies use `memcpy` to avoid aliasing byte
storage as a DWORD. Profiler restart/destruction cancels pending events and
BASIC sampling keeps its original two-scanline interval on every update.

This is real main-CPU execution on macOS, still within component tests. The
complete simulator, device/application lifecycle, debugger command handling,
and booted-machine connection to the native AppKit UI remain unfinished.

The full Covox DAC and both device wrappers (`src/Altirra/source/covox.cpp`)
are shared. This includes mono/four-channel register decoding, configurable
memory overlays and write passthrough, scheduler-timestamped audio edges,
stereo/mono mixing transitions, enable-controller notifications, latched-output
snapshots, and SimCovox's actual PIA port-A connection. The original edge
renderer processes the generated audio; no alternate DAC algorithm is used.

`Altirra_CovoxMemory`, `Altirra_CovoxAudio`, `Altirra_CovoxSnapshot`,
`Altirra_CovoxDevice`, and `Altirra_SimCovox` cover exact-range/alias decoding,
page crossings and the end of the 16-bit bus, passthrough/consumed writes,
scheduled edge coalescing and sample goldens, 32-bit clock wrap, reset,
serialized snapshot continuation and mode rejection, factory settings,
controller replacement, and PIA callback release/reinitialization. A real
6502 program writes through the shared memory manager into Covox, with the
resulting audio edges checked against its actual instruction cycles.

Mono mixing now discards the duplicate right-channel edges after submitting
the left buffer for both outputs, preventing their replay on later stereo
frames. A mono write always updates all four DAC latches even when their
summed output stays unchanged. Controller replacement removes the prior
notification; POKEY-page passthrough policy is consistent before/after Init.
Invalid ranges/settings cannot wrap or silently alias the 16-bit bus.
The existing exclusive high bound reported to the simulator's HLE overlap
checks is preserved; it differs from the older interface-header comment.
Native device configuration UI and full machine wiring remain unfinished.

The full SlightSID expansion (`src/Altirra/source/slightsid.cpp`) is shared,
including its device factory, `$D500-D51F` register mapping, three oscillators,
ADSR rate tables, pulse/triangle/saw/noise combinations, sync/ring controls,
5:9 clock divider, box downsampling, and recursive LP/BP/HP filter. This keeps
the original scalar synthesizer and its documented approximate noise, analog
filter, and gain behavior. It does not substitute another SID implementation.

`Altirra_SlightSIDTiming`, `Altirra_SlightSIDEnvelopes`,
`Altirra_SlightSIDWaveforms`, `Altirra_SlightSIDFilters`, and
`Altirra_SlightSIDDevice` check divider remainders, phase and scheduler wrap,
elapsed-time writes, TEST reset/hold, attack/sustain/release boundaries, reset
with pending time, repeatable noise, combined waveforms, voice-three disable,
filter linearity, volume scaling, additive mixing and guarded sample buffers
through the original 1536-sample capacity. Factory tests verify actual memory
reads/writes, reserved register decoding, diagnostics and paired shutdown/reinit.
A real main 6502 executes STA/LDA through the production memory manager to
program SID registers and read the board's constant `$33` value.

Regressions fix an always-zero TEST-bit expression and stop phase advancement
while TEST is set, flush old elapsed time before resetting voice state, and
retain the logical-AND pulse/noise result when saw is also selected. The TEST
phase contract follows the [MOS 6581 datasheet](https://myoldcomputer.nl/Files/mos_6581_sid.pdf).
Complete simulator/audio-output/UI wiring remains unfinished.

The complete MMU (`src/Altirra/source/mmu.cpp`) is shared. Its ROM control,
PORTB bank tables, separate CPU/ANTIC banking, 256K main-RAM aliases, RAMBO and
Compy layouts, XEGS game ROM, hidden RAM, Axlon selectors/mirrors, linear 65C816
RAM, mode overrides and ROM-mapping observers retain the original algorithms.
The dependency on `simulator.h` was only for constants; the shared core now
includes `constants.h` directly. Configuring banked memory while mapping is
detached no longer forms a pointer into a null backing allocation.

`Altirra_MMUROM` checks all 256 PORTB values for every hardware trait set,
using actual layered ROM/RAM reads. `Altirra_MMUBanking` checks every PORTB
value in all seven extended-memory layouts, independent CPU/ANTIC reads,
writes to the correct backing bank, physical offsets, BASIC/self-test gating,
and 256K main-RAM aliases. These fixtures supply explicit ROM contents and
memory layers; they do not emulate the still-unported complete simulator.

`Altirra_MMUAxlon`, `Altirra_MMUHighMemory`, `Altirra_MMULifecycle`, and
`Altirra_MMUConnections` check all supported Axlon bank widths, low/high control
decoding and gating, full 24-bit linear RAM bounds, replacement/removal,
overrides across detached mappings, reinitialization, immediate/coherent ROM
notifications and self-removal. Actual 6502 code programs real PIA DDRB/PORTB
registers to switch two extended banks while ANTIC retains base RAM; actual
65C816 long instructions access the MMU's bank-one mapping. CPU timing comes
from the production scheduler and the memory paths are the production manager.
Full machine lifecycle, firmware boot and native application wiring remain
unfinished.

Controller-port management is shared in `portmanager.cpp`. The original full
`ATLightPenPort` class and noise-mode enum were extracted from the Windows
controller implementation into `lightpen.h`/`lightpen.cpp`; the shared
controller types include that class. No alternate light-pen
model or controller-port implementation is used. GTIA's header now explicitly
includes its string member's definition instead of relying on a host PCH.

`Altirra_PortDirections`, `Altirra_PortTriggers`, `Altirra_PortPots`,
`Altirra_PortTiming`, `Altirra_PortLifecycle`, and `Altirra_LightPen` connect
the real PIA, GTIA, POKEY, ANTIC and scheduler. They cover merged direction
inputs, PIA output masks and callbacks, ports 3/4 gating, trigger counts and
overrides, real POTGO scans and grounded/minimum aggregation, NTSC/PAL beam
delays including wrapped coordinates, retained interfaces after shutdown,
callback-owned interface cleanup, and light-pen latching/calibration events.
POT tests advance the production chips and read POKEY's actual counters.

Trigger updates now apply the same merged state to GTIA and the light-pen
port, preserving overrides when controllers release. Grounded pots dominate
all other connections, and integer pot values clamp before conversion to
fixed point. Beam delays retain whole-line carries and use wide arithmetic.
Shutdown detaches directions, triggers and pots, releases callback captures,
and neutralizes outstanding interfaces before the hardware can be destroyed.
The complete `inputcontroller.cpp` implementation is now shared: joystick,
ST/Amiga mouse, CX80 trackball, paddles, tablet, driving controller, console
and flag routing, 5200 joystick/trackball and keypad, light pen/gun, keypad,
keyboard controller, and PowerPad. `inputpointer.h` supplies the common pointer
description. Windows retains only two constructors in `inputcontrolleradapter.cpp`
that bind console/flag callbacks to the Windows input manager; native hosts can
supply those callbacks directly.

Thirteen `Altirra_Input*` test groups exercise direction/trigger signals,
scheduled quadrature, both paddle halves, tablet stylus transitions, 5200
keypad scanning and IRQs, analog calibration jitter, light-pen pulse timing,
keyboard matrix selection and phantom keys, and the PowerPad's complete serial
packets and touch raster. These tests use actual PIA/GTIA/POKEY/ANTIC cores.
Mouse, trackball, 5200 and light-pen destructors detach while derived cleanup
is still available; pending events, sensor callbacks and selected POKEY keys
are released. Quadrature arithmetic uses explicit unsigned wraparound, and
tablet stylus-down restores the stored coordinates.

Host input acquisition, native configuration UI and complete machine/application
wiring remain unfinished. These component tests do not boot Atari firmware.

The complete input-manager implementation is shared. Its mapping engine, presets, unit
registration, condition flags and registry persistence now live in shared
`inputmanager.cpp`/`inputmanager.h`. Only keyboard display labels use host
implementations of `ATInputGetKeyName`: Windows retains the original accelerator
formatter and macOS labels the semantic codes directly. This does not yet
acquire physical keyboard, mouse or game-controller events from AppKit/IOHID.
Ten additional test groups cover map/unit lifecycle, persistence, digital
modes, relative/absolute analog motion, pointer routing, wheel separation and
key labels. The manager initializes restricted mode deterministically and
releases active non-UI controls when entering that mode. Horizontal wheel
events accumulate independently of vertical events. Device removal releases
only that unit's held buttons, including unit 31, and manager destruction
cleans up controllers and pending scheduled work. Persistence uses standard
containers for non-trivial pairs so it works with both MSVC and libc++.

The full firmware manager is shared in `firmwaremanager.cpp`. Six portable
test groups cover firmware type/ref parsing, persistent path IDs, built-in
ROM data and decompression, catalog/default/specific selections, custom file
loading and fill/change metadata, and read-only `special://` VFS views with
CAR headers. IDs retain the Windows UTF-16 hash on 32-bit-wchar hosts. The
catalog omits the unsupported HLE entry, internal references honor type
filters, and VFS handler ownership prevents callbacks into destroyed managers.

The macOS build now requires MADS (`MADS=/path/to/mads` if needed). It links
the existing native ATCompiler objects and builds 17 real firmware resources
from the Kernel/ATBasic sources using the original assembler/relocation/packing
recipes. `build-firmware.py` verifies ROM sizes and compression round trips,
caches input/output hashes under `obj/macOS_arm64/firmware`, and copies resources
beside the executable under `out/macOS_arm64/firmware`. Native resource loading
checks that directory in addition to bundle and source-tree locations. CI
downloads a revision-pinned ARM64 MADS binary, checks its SHA-256, and includes
the firmware and ATCompiler in its artifacts. Full machine boot remains pending.

The complete cassette emulator is shared in `cassette.cpp`/`cassette.h`.
Eight portable test groups cover transport/seek, CAS/WAV file round trips, block acceleration with
checksums and 16-bit address wrap, timed byte reception into real POKEY
SERIN/IRQs, recording through real POKEY SEROUT, turbo signals on real PIA
and joystick pins, audio against the production tape waveform, BASIC/binary
autodetection, and shutdown with queued callbacks. The fixtures use actual
tape images, memory maps, POKEY, PIA, ANTIC and fast/scanline schedulers.
SIO control-line and mixer registration probes provide the surrounding
boundaries; they do not implement disk command or machine lifecycle behavior.

Recording polls now consistently use the scanline scheduler. Seek operations
clamp before conversion; recording updates cached data/audio lengths, and
reloading an image already owned by the cassette retains it before release.
Shutdown stops scheduled work and releases raw SIO/audio registrations.
Deferred-event shutdown removes queued callbacks while preserving pending
notification state for reinitialization.

The complete SIO manager is shared in `siomanager.cpp`/`siomanager.h`, including
timed protocol queues, acceleration, raw-device control lines, clocks, tracing
and save states. Its explicit chip connections use the existing CPU, memory,
POKEY, PIA and cassette implementations. Simulator policies and UI activity
callbacks are bound by the Windows `siomanageradapter.cpp`; native machine
assembly will supply the corresponding connections on macOS.

Twelve portable SIO groups cover command checksums/polling/early deassertion,
timed sends into POKEY SERIN/IRQs, good/bad receive checksums, raw line ownership
and reentrant registration, external/bidirectional clocks, a complete command
sent through POKEY SEROUT, accelerated read/write/error/guard paths, SIOV/PBI
hooks, real cassette block operations, serialized partial commands/transfers,
and shutdown with pending work. Test devices exercise the production manager;
they do not replace its command queues or chip behavior.

Bad receive checksums now discard queued ACK bytes before replying NAK. Raw
device changes settle after notifications; releasing an unasserted line no
longer removes another device's assertion. Acceleration retains the device ID
across the chain and detects TIMFLG overlap across the 16-bit address wrap.
Shutdown cancels commands, unregisters chips and releases line/clock state.
The complete simulator and native application wiring remain to be connected.

The numbered disk-slot/media interface is shared in `diskinterface.cpp` and
`diskinterface.h`. Windows UI indicators and sector-breakpoint delivery are
bound by `diskinterfaceadapter.cpp`; the shared implementation owns the real
images, write policies, client/state notifications and lazy-flush timer.
Ten portable test groups cover media geometry and write modes, multiple drive
clients, swapping slots, indicators/breakpoints, observer removal during a
notification, ATR/XFD save/reload/revert/format, ZIP-backed images, DOS/SpartaDOS
folder mounts, real delayed saves, cancellation, I/O errors and shutdown.

Lazy flush now waits for inactivity and saves pending changes on unmount or
destruction. Image/path aliases are retained across reloads, client callbacks
tolerate removal during notification, and sector queries consistently use
one-based sector numbers. Folder mount markers accept native path separators.
The image loader compares the VFS leaf name with the host-file leaf name,
allowing full-path ATR/XFD loads to remain updatable while ZIP views stay
virtual. The full disk-drive emulator and simulator/application assembly are
still platform-specific work.

The complete standard disk-drive emulator is shared in `disk.cpp`/`disk.h`.
It retains all twelve profiles, command handling, timing, protection and
formatting behavior, Happy/Indus extensions, drive RAM, phantom/weak sectors,
stock-sample drive sounds, tracing and save states. Disk log channels now live
with the common SIO utilities and are reused by the device-library drives.

Fourteen portable groups exercise actual SIO acceleration and timed POKEY
SEROUT/SERIN transactions against real images and the real sample player.
Coverage includes all profiles, 128/256/512/8192-byte sectors, boot-sector
transfers, write/format protection, PERCOM and formatting, high-speed indices,
bad write checksums, Happy RAM/quiet commands, weak sectors and forced phantom
order with accurate timing, audio/command trace output, state validation and
resuming an in-flight buffered read in a fresh drive, and shutdown with a
pending motor event.

Motor callbacks are cancelled on shutdown and consistently owned by the slow
scheduler. Stopped rotation no longer advances in saved state. Snapshot timers
use the current clock, the buffered-command flag is serialized as a bool, and
an empty drive has a valid head position. Forced phantom selection accepts the
last sector, rejects invalid indices and marks a forced rotational match as
found. Full CPU-based drive devices, the complete simulator and native
application assembly remain to be ported/connected.

The complete cartridge emulator is shared in `cartridge.cpp`/`cartridge.h`,
including all 106 mapper modes, flash/EEPROM emulation, cartridge RAM, button
controls, debug views, image loading/saving, and the existing snapshot format.
Windows continues to read its current flash-chip preferences whenever a new
image is mapped. Native machines can supply their memory manager, scheduler,
indicator service, and per-cartridge flash options without a Windows simulator.

Sixteen portable groups exercise fixed ROM windows and cartridge-port gates,
XEGS/MegaCart and address-based banking, Bounty Bob read/write strobes, SIC and
SIC+, OSS combined banks, Telelink/Pronto NVRAM, The!Cart RAM and protection,
SuperCharger3D arithmetic, real 6502 execution from a cartridge, JSON bank
state and ZIP-backed RAM restoration, image save/reload and rejected loads,
and pending COS32K/flash events during replacement and shutdown. Every mapper
is constructed, read through CPU/ANTIC/debug windows, reset, snapshotted and
removed. The 5200 default cartridge uses the actual built-in firmware resource.

Image replacement now removes the previous memory layers while retaining an
aliased image safely; a rejected load preserves the inserted cartridge.
Unload clears the cartridge-port signal and dirty state, and cancels flash
and COS32K events before releasing their backing storage. Optional indicator
services are handled safely. New 2/4KB and OSS images allocate the same expanded
backing store used by file-loaded images, avoiding mapper buffer overruns.
The native build has 624 translation units and 339 portable groups. The full
simulator and native application still need assembly and boot validation.

The math-pack ABI (`decmath.cpp`/`decmath.h`), all 28 floating-point accelerator
hooks, and the kernel fast-boot hooks are shared. They retain the same CPU hook
manager, memory manager, decimal arithmetic and log channel on both platforms.
The hook-list API uses a regular vector because standard-library pairs are not
trivially copyable on libc++; the Windows debugger uses the same updated API.

Ten new portable groups check all 65,536 integer conversions, numeric parsing
and formatting, arithmetic and domain/overflow errors, polynomial/range
evaluation, register and pointer helpers, zero-page and 16-bit wrapping, hook
enable/disable and ROM gating, and actual 6502 JSR/RTS execution of an accelerated
math entry point. Fast-boot tests compare complete RAM and final CPU registers
and flags against the recognized routines executed by the production 6502,
including partial pages, read-only ROM, address wrapping and decimal-mode
fallback. They also check heat-map initialization, signature matching, the
last possible ROM signature position and destruction/unhooking.

These comparisons corrected fast-boot pointer aliasing/wrapping, memory-test
failure shifts and final carry/overflow/accumulator state. Math-pack indirect
accesses now wrap at 16 bits, and decimal conversion rejects NaN and infinity
before floating-to-integer conversion. The native build has 629 translation
units and 349 portable groups. Full simulator/application assembly and a
verified complete machine boot remain outstanding.

The CPU tracer and trace processor are shared in `cputracer.cpp`/`cputracer.h`.
They use the production CPU history ring, fast/slow schedulers, compressed
history channels, interrupt timestamp decoder and BASIC statement memory.
Eight portable groups cover synchronous/asynchronous history across 32-bit
clock wrapping, all instruction/BASIC recording combinations, IRQ/CIO/SIO
stack transitions, immediate/deferred VBI and DLI, idle/WSYNC classification,
BASIC line changes including edits and 16-bit wrapping, and actual scheduled
6502 and accelerated native 65C816 execution. Every retained entry after an
exact full-ring overflow is compared with the CPU's history buffer.

Instruction recording is now optional without a null dereference. Empty
batches are harmless, and stopping/reinitializing/destroying a tracer flushes
open context/BASIC spans, finishes asynchronous history work and cancels its
scheduled event. A separately enabled debugger history recorder stays active.
Full-ring overruns retain all available complete instructions and reset
analysis at the gap. BASIC spans carry the previous line number and support
time zero, in-place edits and final-span flushing. Windows trace loading now
initializes its final lookahead pointer as required by the processor contract.
The native build has 632 translation units and 357 portable groups. Complete
simulator/native application assembly and end-to-end boot validation remain.

The device manager is shared in `devicemanager.cpp`/`devicemanager.h`, retaining
device factories, services, interface enumeration, tree paths, callbacks,
reconfiguration, JSON configuration, snapshots, extended commands and NVRAM.
Twelve portable groups exercise registration/filtering, callback mutation,
initialization/reset failures, nested device trees and garbage collection,
configuration and snapshot round trips, internal-device settings, bus-specific
attachment, and integer/blob NVRAM through the registry abstraction. A real
cartridge is initialized through the manager's services and cartridge-port
callback, then its bank mapping and removal are checked on the production CPU
memory bus.

Failed initialization/reset now rolls back the failing device even when its
initialization added another device. Interface caches are refreshed on insertion
and rollback; owned devices survive callback dispatch and are released on manager
destruction. Observer removal during dispatch and device removal during a status
callback are safe. Indexed and nested paths parse correctly, including repeated
bus tags, and malformed/overflowing path indices are rejected. Deserialization
honors the requested bus and removes rejected attachments. Empty NVRAM blobs
survive registry save/load.

The BASIC and XEX loaders (`hlebasicloader.cpp`, `hleprogramloader.cpp`) are
shared. BASIC tests cover command injection, CIO channels 0/1/7, read-only
transfers, truncated reads, EOF, and replacement/reinitialization. The tape
loader's short-IRG shim executes on the production 6502 and restores the original
cassette handler table. XEX tests execute multiple INIT segments and RUN code
on the production CPU, checking memory, registers, events, and stack state.
They also cover partial/malformed segments, executable-format rejection,
symbol/directive/script callbacks, heat-map updates, randomized RAM and delayed
launch. Production SIO tests read boot-disk sectors and perform Type 3 polling,
poll reset, and handler transfer. Windows binds the same loader to its simulator
and debugger through a small platform adapter.

Reloading an image retains it before releasing the previous reference; rejected
input preserves a pending load. BASIC resets its open channel when replacing a
program with another program or tape, supports IOCB 0, and reports zero bytes
at EOF. XEX replacement removes its previous continuation hook, and randomized
RAM stops before MEMTOP. The 12 new groups also pass AddressSanitizer and UBSan.

The complete virtual E:/S: editor (`virtualscreen.cpp`/`virtualscreen.h`) is
shared too. Ten portable groups cover character output and sequential S: reads,
cursor control, escape/display flags, tabs and bell, insertion/deletion across
physical lines, logical-line scrolling, raw selection reads, and resize limits
from 40x24 to 255x255. A flat text model independently checks 64 edits; long
input lines are reconstructed at widths 40, 80, and 255. Keyboard tests exercise
the original scan-code table, shift/control lock, inverse, invalid keys, RETURN,
and EOF. Mode/display-list switching, BREAK, suspend, reset, and callbacks that
unregister themselves are also covered. An actual 6502 program waits through
the editor continuation loop, consumes a line, and returns with its stack intact.
The ten groups pass AddressSanitizer and UBSan.

The port corrects column-offset selection reads, S: cursor advancement and range
errors, 16-bit cursor/display-list addresses, lost characters during insertion,
tab-map persistence, input replacement/exhaustion, stale reset state, and cursor
and margin bounds after resize. The handler is also exercised through the shared
CIO manager described below.

Native socket and emulated socket-worker loopback tests use OS-assigned TCP/UDP
ports instead of fixed ranges that Windows runners may reserve. Both native
listener implementations expose the actual bound address through
`IATListenSocket::GetLocalAddress()`, synchronized with the socket worker.
The tests wait for binding before connecting, reject errors before accepting,
and still verify real bidirectional payload transfer and address translation.

The complete CIO manager (`hleciohook.cpp`/`hleciohook.h`) is shared. Explicit
connections supply the current virtual editor, cassette, and cassette-patch
setting; a small Windows adapter binds these to the existing simulator. The
original hook-page and PBI paths, generic devices, printer interception, bounded
burst transfers, accelerated records, ROM-vector discovery, and asynchronous
continuations remain implemented. Sixteen portable groups cover the manager,
full/holey HATABS tables, unit masks, memory services and 16-bit wrapping, command
dispatch, EOF, partial asynchronous progress, BREAK, reset/shutdown and device
removal (including callbacks that unregister their device). Production 6502
programs execute both the generic polling loop and the virtual editor through
discovered ROM vectors. Tape tests use the actual cassette image, SIO machine,
PIA motor line, and nine-second skip. ROM probes use exact-sized allocations at
the CFFF/FFFF boundaries; all sixteen groups pass AddressSanitizer and UBSan.

The port fixes failed/asynchronous open/close state, cancellation on reset/new
commands, unit selection, selected-IOCB permissions, zero-page IOCB copying,
interruptible accelerated writes, transfer-length bounds, and ROM-stub checks.
Only owned HATABS handler addresses are rewritten, and only unused owned entries
are removed. Foreign handler addresses and entries still referenced by native
IOCBs are preserved; table compaction updates IOCB IDs. The PIA overlay keeps
chip registers and writes accessible around the CIO ROM window. Full tables
and wrapped buffers are checked before access. The
native build has 713 translation units and 868 portable groups. Full simulator
and application assembly, BASIC interpreter boot, and complete boot validation
remain outstanding.

The complete H: host filesystem device (`hostdevice.cpp`/`hostdevice.h`) is shared
and connected to the production CIO manager. Native paths use the platform's
separator while Atari paths retain their `>` and `\\` syntax. H1-H4 roots and
H6-H9 text aliases support binary/text reads, create/append/update, directories,
wildcard rename/delete, lock/unlock, CWD, NOTE/POINT and SDX file length. Native
enumeration includes extensionless files and directories; long filenames without
extensions and case-insensitive directory remapping work on native filesystems.
Native file exceptions retain errno for CIO error translation, distinguishing
sharing conflicts from denied permissions.

Sixteen portable groups use isolated native directory trees and the actual
CIO/CPU implementation. They cover all eight channels, four independent drive
roots, CR/LF conversion and CRLF writeback, readonly state changes, directory
records, Unicode/long-name aliases, native errors and reset/shutdown. A real 6502
program opens a host file, reads its bytes through the hook page, observes EOF
and closes the channel. Regressions include a failed oversized text open followed
by a binary update (which previously could truncate the file), GETCWD selecting
the requested drive, CHDIR rejecting regular files, and readonly rename/write
enforcement. All sixteen groups pass AddressSanitizer and UBSan.

The full PCLink filesystem service (`pclink.cpp`/`pclink.h`) is shared and uses
the production SIO manager. Its canonical SpartaDOS paths retain backslashes;
native directory lookup uses platform separators, native entry case and escaped
reserved names. All original functions, fifteen handles, 24-bit file limits,
directory byte streams/FNEXT filters, file timestamps, mutations, diagnostics
and high-speed command variants remain available. Native macOS archive flags
persist as extended attributes, are visible through file/path/directory APIs,
and reset on writes through VDFile. Unlocking precedes metadata changes so a
single CHMOD can unlock a file and change Archive/Hidden.

Eighteen portable groups cover name/path parsing (including the legacy Windows
path cases), directory records and attribute filters, native file handles,
append/seek/limits, timestamp reuse, and complete PUT/STATUS/READ exchanges through
actual SIO. Tests exercise all fifteen handles, readonly changes, native errors,
mixed-case paths, reserved directories, file/directory mutations, settings and
shutdown/reset. Raw POKEY/SIO tests wait for ACK before sending packets and check
good/bad checksums. A 6502 program calls SIOV to read a real host file. All eighteen
groups pass AddressSanitizer and UBSan. Fixes include append's logical position,
stale timestamps/parameters, closed-handle replies, new/truncated-file OPEN
metadata, directory-name buffer bounds, native error preservation, and accelerated
request mode/length validation.

Full drive utilities (`diskdrivefullbase.cpp`/`diskdrivefullbase.h`) are shared.
They provide bit/byte SIO transmit queues, the COMMAND edge queue, disk-change
sensor timing, stock rotation/step audio, firmware loading, and controller debug
targets with memory, history, clock conversion and execution control. Eighteen
portable groups exercise all of these services with production schedulers,
sample playback, a real 65C02 and real POKEY/SIO byte reception. Debug tests run
JSR/RTS for step into/over/out, hit an actual breakpoint, wrap the 131072-entry
history buffer, and check three master/controller clock ratios, including past
and future 64-bit timestamps. All eighteen groups pass AddressSanitizer and UBSan.

The port fixes COMMAND's 31-bit time comparisons/rescheduling at wrap, earlier
assertions superseding queued deassertions, idle bit-queue progress after a rejected
baud rate, and reset callbacks draining their own queues. Empty/uninitialized
queue shutdown is safe. Disabling history clears its range; target shutdown
detaches the processor history buffer and cancels pending step notifications.
The remaining individual full drive models are being integrated.

The complete floppy controller (`fdc.cpp`/`fdc.h`) is shared, retaining the 1771,
2793, 2797, 1770 and 1772 command state machines, raw track rendering/formatting,
FM/MFM timing, weak sectors, side mappings, IRQ/DRQ and trace support. Twenty-four
portable groups use production disk images, disk interfaces and schedulers.
They exercise seek/restore, index/motor/head signals, normal/double clock rates,
128-8192-byte sectors with the controller's 4096-byte transfer limit, boot-sector
swapping, address CRCs, sector errors, write protection, lost data, raw tracks,
reset/shutdown and ATR save/reload. A real 6502 program polls controller registers
and copies a sector into RAM. All twenty-four groups pass AddressSanitizer and
UBSan.

Regressions cover stale write DRQ after reset, repeated trace detach, double-clock
seek timing, missing disk-interface status reads, short DD boot-sector padding
and swapping the last boot sector. Read callbacks now receive the valid byte and
status before DRQ notification, including synchronous acknowledgements during
sector and raw-track reads. Stock drive firmware boot and complete Atari boot
validation remain outstanding.

The full XF551 drive (`diskdrivexf551.cpp`/`diskdrivexf551.h`) is shared. Its
production 8048 executes ROM code, accesses the 1770 FDC through P1/MOVX and T1,
receives SIO through T0 and /COMMAND interrupts, and transmits through P1.7 and
the bit queue. Drive IDs, firmware selection/reload, side selection, disk-change
sensors, audio and debug/history/stepping interfaces retain their original APIs.

Eighteen portable groups load deterministic test ROMs from native files and run
the actual 8048. Programs restore the head and read/write real FM/MFM disk images,
select side two, check write protection, and echo a byte through production SIO
into real POKEY reception. Other groups cover both ROM banks and operand wrapping,
drive-select inputs, register strobes, image geometry, IRQ delivery, debug steps,
motor/step audio, firmware disappearance, media replacement and reset/shutdown.
All eighteen groups pass AddressSanitizer and UBSan. Stock XF551 firmware boot
remains unverified.

The port corrects disk-change intervals from 50 controller ticks to 50ms, keeps
the receive pin at its idle level before and after a frame or reset, and updates
motor indicators/rotation audio on peripheral reset. Shutdown cancels disk-change
and FDC events, stops the motor indicator and detaches the disk/SIO clients;
destruction also performs this cleanup.

The complete 810/1050 drive family (`diskdrivefull.cpp`/`diskdrivefull.h`) is
shared, including all sixteen configurations: stock 810/1050, Happy, Archiver,
US Doubler, Speedy, Super Archiver/BitWriter, TOMS, Tygrys, Duplicator, Turbo/Turbo
II, I.S. Plate and 810 Turbo. It retains the production 6502/65C02, RIOT, FDC,
PIA, firmware loading, memory maps, switches, serial pins, audio and debug/trace
interfaces. Tests run native-file test ROMs in every configuration; original
drive firmware boot and a complete Atari boot remain unverified.

Twenty-four portable groups cover all factories/configurations, drive-select
inputs, compact Happy and doubled Speedy/I.S. Plate ROMs, RAM/ROM mirrors and
banking, Happy switches/write protection, CPU steps/history, trace attachment,
stepper phases and actual FM/MFM sector reads/writes from drive CPU instructions.
Serial tests echo a byte from production SIO through RIOT and 6502 into POKEY.
BitWriter tests upload/read its RAM through PIA and write an entire raw track;
they also decode a 1024-byte sector spanning the index. Motor/audio, byte timing,
disk-change intervals and reset/shutdown are checked. All twenty-four groups
pass AddressSanitizer and UBSan.

Regressions fix Happy 1050's debugger mirror address translation, RAM bank-control
aliases and writable ROM mappings; 3KB Happy 810 firmware is mirrored into its
initial bank. Happy settings apply write protection immediately and on init.
The 810 reset position now uses the same half-track units as subsequent steps,
disk-change phases last 50ms at either controller clock, and reset releases the
receive pin. BitWriter's wrap buffer accommodates a full encoded 1024-byte field,
and missing data fields have deterministic initial state. Destruction shuts down
the device, including RIOT timer and PIA input/output allocations.

The full Speedy XF drive (`diskdrivespeedyxf.cpp`/`diskdrivespeedyxf.h`) is shared.
It retains its 65C02, RIOT, 1772 FDC, 64KB ROM with 32KB bank selection, RAM,
two-byte LED display, control latch/side selection, serial pins and debug/trace
interfaces. Twenty portable groups load native-file test ROMs and run actual
65C02 instructions, including FM/MFM sector reads/writes and side-two transfers
with reversed-track mapping. Serial tests echo a byte through production SIO,
RIOT and the drive CPU into POKEY reception. Other groups cover bank/reset
behavior, 32KB ROM duplication, firmware loss, memory/register access, LEDs,
geometry, CPU stepping/history, traces, READY/COMMAND and receive timing, motor
and step audio, disk changes and shutdown. All twenty groups pass AddressSanitizer
and UBSan, with the drive CPU and memory-map implementation instrumented too.

Regressions preserve bit 7 on non-status FDC debugger reads, restore ROM banking
and clear RIOT RAM on peripheral reset, and keep initial/stepped positions in
consistent half-track units with the correct track-zero sense. READY and COMMAND
are sampled when attaching to a running computer; warm reset releases DATA OUT.
Disk-change phases last 50ms and shutdown cancels the RIOT timer. Destruction
performs the same cleanup. Stock Speedy XF firmware boot and complete Atari
boot remain unverified.

The complete Indus GT (`diskdriveindusgt.cpp`/`diskdriveindusgt.h`) is shared,
including its production Z80, 2793 FDC, 2KB mirrored RAM, 64KB RAMCharger banking,
memory-mapped status/control/LED registers, port-controlled audio and SIO pins,
front-panel actions, firmware provider and debug/history interfaces. Twenty-four
portable groups load native-file test ROMs and execute actual Z80 code, including
indexed registers, IN/OUT, FM/MFM sector transfers and a COMMAND interrupt handler.
The serial test sends both SIO start/completion notifications and echoes a byte
through the Z80 into real POKEY reception. Other groups cover both memory maps,
latched/held buttons and overlapping density/CP/M actions, LEDs, head phases and
track-zero sense, write protection, speaker edges and sample audio, READY,
receive clock/truncation, geometry, byte timing, disk changes and reset/shutdown.
All twenty-four groups pass AddressSanitizer and UBSan with the Z80, decoder and
memory-map implementation instrumented.

Regressions keep density-action expiry from cancelling a later CP/M action,
restore idle serial state on reset and ignore zero-rate receives. READY follows
the current bus state and COMMAND is sampled on peripheral reset. Reset clears
virtual panel actions, LEDs and motor activity, uses the correct initial track
sensor state, and restores write protection from the actual image. Disk-change
phases last 50ms at 4MHz. Shutdown cancels disk-change/FDC events and clears motor
activity; destruction performs the same cleanup. Stock Indus GT firmware boot
and complete Atari boot remain unverified.

The complete Amdek AMDC (`diskdriveamdc.cpp`/`diskdriveamdc.h`) is shared,
including its production 6809, ACIA 6850, 2797 FDC, four physical drive positions,
mirrored RAM/ROM, configuration switches, printer register stubs, watchdog,
firmware provider, disk-change handling, audio and debug/history interfaces.
Twenty-four portable groups load native-file test ROMs and execute actual 6809
programs. They cover FM/MFM sector reads and writes on all four drives, side-two
mapping on 80-track media, independent head positions and seek limits, sparse
drive configurations, write protection, COMMAND/CTS timing, normal/fast serial
transmission and an echo through the real SIO manager and POKEY. Interrupt tests
transfer a sector through a real FIRQ handler and service the watchdog NMI.

Six additional ACIA groups check transmit buffering and timing, clock dividers,
receive acknowledgement and framing errors, IRQ transitions and reset during a
pending transmission. All thirty groups pass AddressSanitizer and UBSan with
the AMDC, FDC, ACIA, 6809, decoder and memory-map implementations instrumented.

Regressions clear both ACIA transmit stages on reset, mark the data register
empty and refresh IRQ when queuing a second byte. The 6809 debug state now
includes register B. AMDC logical disk IDs and labels follow the actual bindings
when physical slots are empty. Deselection avoids a negative bit shift, reset
resamples COMMAND, and shutdown cancels peripheral events and clears each motor
indicator; destruction performs the same cleanup. Stock AMDC firmware boot,
printer output beyond the existing register stubs and complete Atari boot
remain unverified.

The complete Percom controller (`diskdrivepercom.cpp`/`diskdrivepercom.h`) is
shared for RFD, AT-88 and AT88-SPD. This includes the production 6809, ACIA,
PIA, both AT-88 FDCs, four physical drive positions, mirrored memory maps,
reversed/off-by-one side-two mapping, firmware and debug/history interfaces,
disk-change handling, audio, RFD watchdog and AT88-SPD parallel printer bus.
Twenty-eight portable groups load native-file ROMs and execute real 6809 code
on all three variants. Sector tests read FM/MFM media, write every physical
drive, preserve neighboring images, and check both sides with 1793/1795 modes.
Other tests cover sparse physical slots, head positions and seek limits, write
protection including the PIA sensor, COMMAND/CTS, echo through real POKEY/SIO,
RFD double-clock byte timing and variant-specific IRQ/NMI routing. FIRQ handlers
transfer actual sectors; a separate regression switches FDCs while DRQ is active.

Printer tests drive PIA data and strobe registers into the production text-output
manager and a child raw-printer sink, including attach/detach, lazy output
creation and repeated peripheral resets. All twenty-eight groups pass ASan and
UBSan with the Percom, FDC, PIA, ACIA, 6809, decoder, memory map and child-bus
implementation instrumented.

Regressions preserve the 1795 option in settings, refresh the AT-88 PIA write
protect input from the actual media without pulling unrelated inputs low, and
route current DRQ/IRQ levels when switching FDCs. Deselection avoids a negative
bit shift, peripheral reset resamples COMMAND, and shutdown cancels both FDCs,
ACIA and watchdog events, detaches printers and clears motor/activity indicators.
Destruction performs the same cleanup. Stock Percom firmware boot and complete
Atari boot remain unverified.

The complete ATR8000 (`diskdriveatr8000.cpp`/`diskdriveatr8000.h`) is shared,
including the production Z80, CTC, 1793 FDC, 64KB RAM with mirrored switchable
ROM, simultaneous drive selection, 5.25/8-inch timing, bit-level SIO, serial and
parallel child buses, firmware provider, reset button, audio and debug/history
interfaces. Thirty portable groups load native-file test ROMs and execute actual
Z80 programs. Tests cover FM/MFM reads and writes on every drive, both sides,
multi-drive restore and seek limits, write protection and media changes, index
control and byte timing, IM2 interrupts from COMMAND and cascaded CTC channels,
and sector transfers through HALT/NMI. SIO transmit reaches the real POKEY;
receive tests sample the real input latch.

RS-232 tests cover idle and status lines, RTS/DTR and CTS/DSR selection, false
starts, receive-bit timing, transmit at 1200 baud and SIO-calibrated 19245 baud,
and detachment during active receive/transmit. Printer tests drive data/strobe
ports into the production output manager and an attached raw printer, including
lazy creation, duplicate strobes, reset and child removal. Regressions preserve
actual disk write protection, use 50ms disk-change phases at 4MHz, restore idle
receive state and sample COMMAND on reset, ignore zero-rate input, cancel pending
disk/serial events and detach children on shutdown, and clear motor/activity
indicators. RS-232 transmit edges use converted Z80 instruction times rather than
the host scheduler's synchronization batches.

Eight standalone CTC groups check both prescalers, external triggers, interrupt
enable, counter output pulses, zero-as-256 constants, cascade, reset, edge
selection and nested priorities with pending lower-priority requests. The CTC
fixes arm and schedule externally triggered timers, gate counter interrupts,
generate counter underflow outputs, cancel obsolete events and preserve higher-
priority preemption. Register semantics are checked against the CTC section of
the [Zilog Z80 Family handbook](https://bitsavers.trailing-edge.com/components/zilog/z80/Z80_Family_Product_Specifications_Handbook_Feb84.pdf).

All thirty-eight groups pass ASan and UBSan using a fully instrumented build of
all 690 translation units, including the host fixtures and STL template users.
This also avoids the documented [mixed-instrumentation container false positives](https://github.com/google/sanitizers/wiki/AddressSanitizerContainerOverflow#false-positives).
The regular native suite passes 665 groups. Stock ATR8000 firmware/CP/M boot and
complete Atari boot remain unverified.

The complete Atari 815 (`diskdrive815.cpp`/`diskdrive815.h`) is shared, with its
2MHz 6507, three RIOTs, MC6852 SSDA, both mechanisms, raw MFM track rendering
and write parsing, bit-level SIO, audio, firmware, and debug/history interfaces.
Thirty-two portable groups use native-file test ROMs and the production chips,
disk images, scheduler and SIO manager. Actual 6507 code finds sector headers
and copies all 256 payload bytes plus CRC through the SSDA; both mechanisms and
the optional data inversion are checked. Independently encoded raw MFM records
exercise sector writes and track formatting, CRC failures, write protection,
geometry preservation and separate drive/track caches.

Regressions cover SSDA FIFO index wrapping and bit phase after overflow, queued
transmit state after reset, truncated and interrupted sync sequences, writes
longer than two track buffers, data-splice padding, settings, both drive IDs,
stepping and spindle controls, media invalidation, per-drive sound preferences,
firmware trace invalidation, COMMAND and serial receive reset state, and
scheduled-event cancellation on shutdown. The FIFO oracle compares batched
reads against a continuously serviced receiver with identical media and time.
SIO transmit reaches the real POKEY receiver. The native suite passes all 697
groups. All thirty-two 815 groups also pass ASan and UBSan with all 694
translation units instrumented. Stock 815 ROM boot and complete
Atari/application assembly remain unverified.

The Atari 1025 device (`1025full.cpp`/`1025full.h`) is shared with its 7.37MHz
8051, 8155 RAM/port decoding, seven-pin head, half-step interpolation, paper
feed, printer sounds, UART/SIO, firmware and debugger interfaces. Twenty-four
portable groups run native-file test ROMs through the production device manager,
8051, scheduler, graphical printer output, audio samples and SIO/POKEY. They
check millimeter coordinates and pin masks, settled full/half steps and moving
head interpolation, the home stop, paper feed across counter wrapping, RAM/ROM
aliases, valid and rejected UART rates, truncated input, transmit completion,
COMMAND after reset, and stepping over calls in high ROM aliases. An end-to-end
ROM receives a byte, prints its pin pattern and replies through POKEY.

The port fixes the P0 latch, spurious interpolated movement at the home stop,
receive cancellation, COMMAND restoration after reset, the full 16-bit
breakpoint map, and UART completion measured in the host clock instead of
8051 cycles. Nine prerequisite 8051 groups cover architectural reset, all four
register banks, complete exposed debug state, call stacks, port-latch bit
operations, serial interrupt re-arming and receive-buffer protection, interrupt
priority/preemption, edge/level INT0 and Timer 0 mode-0 overflow/acknowledgement.
The core also fixes the `ANL direct,#data` instruction used to clear UART flags.
Reset and interrupt contracts follow the [Intel MCS-51 manual](https://bitsavers.trailing-edge.com/components/intel/8051/MCS-51_Users_Manual_Feb94.pdf)
([searchable text](https://manuals.plus/m/99a8d2b34144f47ee6ddd9110dea75b53d5982f100c402c8dcf72f21975a2365)).

The 8051 now executes all 255 documented instruction encodings. Twenty additional
portable groups compare every encoding against an independent scalar oracle,
including byte lengths, machine-cycle costs, register banks, RAM, flags, stack,
code reads and external-memory accesses. The matrix checks 64 input states per
encoding and repeats each at the last three ROM addresses with an exactly 64KB
ROM allocation. Exhaustive 8-bit ADD/ADDC/SUBB and MUL/DIV cases check defined
results and flags; 20,000 BCD input combinations check ADDC followed by DA A.
The reserved A5 encoding has an explicit deterministic one-cycle no-op policy.

Instructions retain partial execution across scheduler slices. Hardware interrupt
entry consumes two machine cycles; timers and external counter samples advance
during those cycles too. Fixes include automatic accumulator parity, POP SP,
ordinary MOV source-port reads versus latch-based DJNZ/bit operations, P2/P3
latches and MOVX addressing through P2, wrapped operands/targets, history port
labels, and the RLC/ADDC/MOV-bit/DIV length or timing table entries. The 1025 port
adapter now routes only P1 writes to its print pins. It samples T0 from COMMAND
edges replayed in the drive clock, retaining pulses that occur entirely between
host synchronizations; the CPU and input events share machine-cycle boundaries.

Both timers implement 13-bit, 16-bit and 8-bit autoreload modes, internal clocks,
external falling-edge counters and INT0/INT1 gating. Timer 0 split mode separates
TL0/TR0/TF0 from TH0/TR1/TF1; Timer 1 can continue counting without claiming TF1,
and its own mode 3 holds its count. Tests cover wrap, reload, partial instructions,
live register writes, split-mode independence, simultaneous pending interrupts,
INT1 vector/acknowledgement and reset cancellation. The UART retains its existing
externally completed byte interface.

The 8051/1025 milestone passed all 750 native groups. All 53 groups for 8051
and 1025 also passed ASan and UBSan in a fully instrumented build of all 700
translation units. Stock 1025
firmware boot, complete Atari boot and native application/printer-view
integration remain unverified.

The full Atari 1029 printer (`1029full.cpp`/`1029full.h`) is shared with its
10MHz MCS-48, two 2KB ROM banks, four banks of nibble-wide external RAM, GPIO,
dot timing wheel, Uni-Hammer pin geometry, motor and home solenoid, paper feed,
mechanical samples, bit-level SIO and debugger interfaces. Thirty-two portable
groups run native-file test ROMs through the production device manager, 8048,
graphical printer output, audio player and SIO/POKEY. A ROM receives a byte by
sampling T0, conditionally prints a dot and sends an ACK through P1.0; a rejected
byte produces no print or reply. Receive tests sample every bit, truncation,
zero-rate input, warm/cold reset, COMMAND restoration and READY interrupts.

Mechanical tests check millimeter coordinates after movement and stationary
pauses, all seven pin positions, the inter-column gap, forward/reverse feed
and initial motor phases, the home sensor, canceled/resumed retraction and
pending events across reset/shutdown. A separate polling ROM counts T1 falling
edges and agrees with the hardware counter across the seven-pulse gaps and
8-bit wrapping. The port connects the previously missing counter-enable
callback, schedules falling edges at the same phase read by T1, integrates
motion using the previous motor state, cancels stale retraction events and
restores idle serial and active-low COMMAND inputs.

Fourteen focused 8048 groups cover exposed debug state and output callbacks,
both register banks, independent PC/SEL-MB bank state, CALL/RET, interrupt
bank-zero confinement, RETR status/register-bank restoration, exact 2KB operand
wrapping and history, counter edges/stop/restart/overflow IRQ, timer switching,
prescaler restart, live timer writes, disabled overflow suppression and partial
instruction cancellation on reset. Step-over and step-out are tested in both
ROM banks. The timer and interrupt contracts follow the
[Intel MCS-48 manual](https://bitsavers.trailing-edge.com/components/intel/8048/9800255D_MCS-48_and_UPI-41_Assembly_Language_Manual_Dec1978.pdf)
and [user's manual](https://manuals.plus/m/61932ccb55267e059349d9bad16175301613fc508b97a30f69ddb75c88f496d2).

The 1029 milestone passed all 796 native groups. All 64 groups for 1029, 8048
and the affected XF551 also passed ASan and UBSan with all 704 translation units
instrumented. Stock
1029 firmware boot, complete Atari/BASIC boot, simulator/application assembly
and native printer-view integration remain unverified.

The Atari 1090 80-column video card (`1090.cpp`/`1090.h`) is shared with its
PBI firmware overlay, indexed CRTC registers, 2KB write-through VRAM aperture,
character ROM and inverse glyphs, scrolling, hardware cursor, raw ATASCII text
and video-manager registration. Twenty-one portable groups use the production
device manager, memory manager, PBI manager, video manager and main 6502. A RAM
bootstrap selects the card, enters a test program in its ROM, writes video RAM
and configures the display. Tests check all 32 aperture banks and relocation,
ROM selection and reload, missing/invalid firmware, image invalidation, glyphs
and inverse glyphs, VRAM wrapping, cursor geometry, reset/shutdown, text bounds,
caret conversion and NTSC/PAL scan rates. The port fixes indexed register reads,
charset reload invalidation, initial inverse glyphs, negative text lengths and
caret bounds without overflowing on extreme pixel coordinates.

Twelve prerequisite CRTC groups cover MC6845/SY6545 register masks, scan rates,
display geometry, image/timing invalidation, cursor position and blinking,
reset, transparent address wrapping, VBLANK and transparent-access deadlines.
A scalar raster oracle checks 16,896 cursor ranges over cell heights 1-32,
including inclusive ends, split cursors and an unreachable end comparator.
Fixes restore cursor end masking, full 32-bit masks, full-block cursor latching
and deterministic cursor/blink reset. Cursor behavior follows the
[Motorola MC6845 documentation](https://www.reenigne.org/crtc/mc6845.pdf) and the
[PC Emulation Book's cursor analysis](https://book.martypc.net/display-graphics/6845#cursor-management).
The CRTC retains its existing frame-level timing model.

`Altirra_Video1090Mac` sends the real card's Pal1 framebuffer through its
registered video output into a native AppKit window/display. It compares all
captured pixels and actual NSView drawing with the source bitmap at the native
backing scale, then changes a character and verifies the updated frame.

The 1090 milestone passed all 830 native groups. All 36 groups for 1090, CRTC,
PBI and the video manager also passed ASan and UBSan with all 709 translation
units instrumented.
Tests use generated firmware and fonts; stock 1090 firmware boot, complete
Atari/BASIC boot and native application assembly remain unverified.

The complete Atari 820 printer (`820full.cpp`/`820full.h`) is shared with its
1MHz 6507, RIOT, 128-byte RAM and ROM/IO aliases, seven print pins, bidirectional
line mechanism, paper feed, pin samples, bit-level SIO and debugger interfaces.
Twenty-eight portable groups use native-file test ROMs and the production
device manager, CPU, RIOT, SIO/POKEY, audio player and graphical printer output.
A ROM samples PB2 to receive a byte, accepts or rejects it, prints a pin and
returns an ACK through PB4 to the real POKEY receiver. Tests check every serial
bit, idle/zero-rate input, truncation and warm/cold receive reset, COMMAND after
reset, active-low READY, history, and stepping over/out of calls in both low
and high ROM aliases.

Mechanical tests check all seven pins, simultaneous pins, GPIO direction
transitions, millimeter coordinates in both stroke directions, exact print-ready
boundaries, multiple paper advances, stationary pauses and motor resume. A real
RIOT timer measures elapsed drive cycles to avoid host-clock rounding. The port
materializes movement before stopping the motor, cancels motor events on reset
and shutdown, restores the initial print-ready and serial inputs, and resamples
COMMAND after resetting its edge queue. The original estimated mechanical
timings and print-geometry model are retained.

Ten prerequisite RIOT groups cover port direction/input/latch merging, register
aliases, all four timer prescalers, 80 counter-read cases, exact underflow/IRQ
acknowledgement, input/output-driven PA7 edges, pending masked edges, combined
timer/edge IRQs, and reset/shutdown cancellation. Fixes make debugger counter
reads agree with normal reads, update IRQ immediately on edge detection and
acknowledgement, detect physical PA7 transitions caused by output writes, and
cancel the old timer event at reset. PA7 behavior follows the
[MOS 6532 documentation](https://bitsavers.trailing-edge.com/components/mosTechnology/_dataBooks/1982_MOS_Technology_Data_Catalog.pdf#page=127).

All 868 native groups pass. All 114 groups for 820, RIOT and the affected
810/1050, 815 and Speedy XF devices also pass ASan and UBSan with all 713
translation units instrumented. Stock 820 firmware boot, mechanical calibration
against a physical printer, complete Atari/BASIC boot and native application
assembly remain unverified.

The complete Bit 3 Full-View 80 card (`bit3.cpp`/`bit3.h`) is shared with its
sixteen banked 256-byte ROM pages, indexed SY6545 CRTC, transparent VRAM
read/write ports, prefetch latch, 2KB display RAM, character EPROM, inverse
characters, cursor and video-manager registration. Twenty-five portable groups
exercise the production device manager, memory manager, schedulers and 6502.
A generated ROM program switches banks while executing and writes different
characters from both ROM pages. Tests check all 4096 firmware bytes, read-only
mapping, firmware/charset reload and missing/invalid files, register selection,
14-bit update-address and 2KB RAM wrapping, non-destructive debugger reads,
blanking, pass-through, activity detection and repeated shutdown. Status tests
check blanking/ready boundaries within the existing CRTC timing model; the
original transparent-access timing approximation is retained.

Rendering tests compare every visible character byte with an independent font
oracle for normal and inverse text, scrolling across RAM boundaries, cursor
placement, 80x24 ten-line cells, 80x15 sixteen-line cells, and the maximum
255x127 screen with 32-line cells. Additional geometries exercise padded row
strides. The port fixes selected-register reads, initial inverse glyphs for a
zero-filled font, text/caret bounds, reset read-latch state, timing-only image
invalidation, row strides and VRAM/character-ROM bounds. Empty displays retain
a black, usable framebuffer and report an invalid signal. Character-ROM
addressing follows the [Bit 3 manual](https://www.atarimania.com/documents/Bit_3_Full_View_80_manual.pdf#page=31).

`Altirra_VideoBit3Mac` sends the registered card output into a native AppKit
window/display and checks every captured pixel and actual NSView drawing at
the native backing scale, including an updated inverse character.

All 894 native groups pass. All 62 groups for Bit 3, 1090, CRTC, PBI and the
video manager pass ASan and UBSan with all 717 translation units instrumented.
Tests use generated firmware and fonts; stock Bit 3 firmware boot, complete
Atari/BASIC boot and native application assembly remain unverified.

The full Atari 850 interface (`850full.cpp`/`850full.h`) is shared with its
6507, two RIOTs, 256 bytes of RAM, 4KB ROM, four serial ports, parallel printer
port, bit-level SIO, baud-rate detection and debugger target. Thirty-two
portable groups use native-file test ROMs, the production CPU, schedulers,
RIOTs, SIO/POKEY and device buses. A generated ROM receives and checks a byte
from SIO, sends it to the parallel and serial ports, and returns an ACK to the
real POKEY receiver. A rejected byte produces no output.

Tests cover all 64KB ROM/RAM aliases, independent RAM banks, read-only ROM,
firmware changes/missing/unusable images, settings, both RIOT register sets and
timers, history and stepping over/out of calls in both ROM aliases. Serial
tests exercise all four RX/TX ports, all sixteen speed settings, auto-baud,
framing errors, short start pulses, incoming queues, detach/reconnect, zero-rate
input, all port-1 status combinations, terminal controls and simultaneous RX
on all ports plus SIO. Parallel tests check all 256 bytes, strobe edge handling
and attached-printer detection. Reset tests cover receiver cancellation and
restart, COMMAND/serial/printer input restoration and cleared interrupt flags.

The port fixes overlapping DSR/CD/CTS input bits, TX transitions before the
next sample, cancellation after a false start, stale RX callbacks at reset,
board input levels and repeated/uninitialized shutdown. Signal assignments
follow the [Atari 850 field service manual](https://www.atarimania.com/documents/Atari_850_Interface_Module_Field_Service_Manual.pdf)
and [technical manual](https://www.atarimania.com/documents/atari-850-interface-module-technical-manual.pdf).
The existing byte/bit timing and automatic baud-selection model is retained.

All 926 native groups pass. All 146 groups for 850, RIOT, 820 and the affected
810/1050, 815 and Speedy XF devices pass ASan and UBSan with all 720 translation
units instrumented. Stock 850 firmware boot, native physical serial-port
integration, complete Atari/BASIC boot and native application assembly remain
unverified.

The BlackBox Floppy controller (`blackboxfloppy.cpp`/`blackboxfloppy.h`) is
shared with its 6504, 2KB RAM, 4KB ROM, transfer/status latches, host-facing VIA,
WD1770 FDC, disk-slot bindings, drive mechanics, audio and debugger target.
Twenty-five portable groups run the production device manager, CPU, schedulers,
VIA, IRQ controller, FDC, audio player and real disk images. Generated 6504 ROMs
execute in both ROM aliases and transfer sectors between the FDC and controller
RAM. Tests cover FM/MFM reads and writes at both controller clock settings,
all four drive selects, invalid select masks, all seven drive profiles and
three side mappings, write protection, eject/reinsert, seeks, manual index
division, live slot remapping, fast synchronization, audio toggling,
host/controller handshakes, IRQ masking, full memory/register aliases,
configuration round trips, history, stepping and repeated shutdown.

The port fixes configuration loss of the side-mapping mode, compact enumeration
of bound global disk slots, use of the supplied disk manager, initial VIA pin
levels, immediate audio-mode changes, and FDC configuration before scheduler
initialization. Side mapping follows the existing XF551/ATR8000/Percom model,
also described in the [Floppy Board review](https://www.atarimagazines.com/atariclassics/v2n4/fitting_room.php).
The upstream FDC type, clock-rate approximation and mechanical model are retained.

Twelve prerequisite VIA groups cover GPIO direction/output/input merging,
input latches, independent CA/CB edge selection, masked IRQ flags, independent
CA2/CB2 acknowledgement, the non-handshaking port-A alias, handshake and pulse
outputs, reset/shutdown, T1 one-shot/free-run/PB7, and snapshot continuation.
Fixes restore pending masked flags in debugger reads, the IER read marker,
CB1 polarity, secondary edge detection, output-driven port-A reads, alias
writes, active-edge handshake acknowledgement and pulse completion. T1 starts
on a counter-high write, counts through underflow/reload without division by
zero, keeps debugger reads current and saves its running phase/PB7 state.
Snapshot tests compare continued counters, IRQs and pins with uninterrupted
execution at a different scheduler epoch. GPIO and timer-mode behavior follows
the [Rockwell 6522 documentation](https://www.commodore.ca/wp-content/uploads/2018/11/1981_Rockwell_Electronic_Devices_Division_Data_Book.pdf#page=73).
The existing whole-cycle T1 model is retained: first underflow at N+1, then
N+2-cycle reload periods. T2 and shift-register emulation were outside this
milestone's verified coverage; the following milestone implements them.

All 963 native groups pass. All 55 groups for BlackBox Floppy, VIA and the
shared drive services pass ASan and UBSan with all 724 translation units
instrumented. Tests use generated ROMs; stock CSS firmware boot, integration
with the still-unported parent BlackBox, complete Atari/BASIC boot and native
application assembly remain unverified.

VIA T2 and the shift register now execute in the shared emulator. Thirty more
portable groups exercise T2's N+2-cycle interval, N+1 falling PB6 pulses,
one interrupt per high-byte load, live low/high counter reads, independent
interrupt acknowledgement, masked flags, low-latch changes, clock-source
changes, GPIO-driven PB6 transitions, reset/shutdown and snapshots. T2 keeps
counting after its one-shot interrupt. In T2 serial modes its low byte reloads
through $FF while borrowing from the high byte; the ordinary T2 interrupt and
the serial interrupt remain independent.

Serial tests cover all eight ACR settings: disabled, T2/PHI2/external input,
T2 free-running output, and T2/PHI2/external output. Output is MSB first and
recirculates through SR; input samples CB2 on the cycle after CB1 rises.
Externally clocked modes continue across bytes, free-running mode does not
raise a serial IRQ, and finite internal transfers park CB1 after eight bits.
Tests inspect clock/data pins and IRQ timing, receive every byte value, and
connect two production VIAs on one production scheduler to exchange all 256
byte values. SR accesses acknowledge and restart the bit counter without
moving a running clock; the T2 divider also retains its phase between bytes
without scheduling idle events. Pin ownership prevents PCR handshakes from
overriding serial CB2. Serialized snapshots preserve pending samples, divider
phase, active clocks and counters across different scheduler epochs, including
repeated loads and completed transfers.

The serial-mode contract follows the R6522 section of the
[1981 Rockwell databook](https://www.commodore.ca/wp-content/uploads/2018/11/1981_Rockwell_Electronic_Devices_Division_Data_Book.pdf#page=75).
The PB6 pulse count also matches the
[published hardware experiment](https://colorcomputerarchive.com/repo/Documents/Magazines/Compute%20%28Clean%29/Compute_Issue_002_1980_Jan_Feb.pdf#page=118).
The implementation uses whole PHI2 cycles. T2/SR counter borrowing, retained
divider phase and the simultaneous PB6-plus-serial setting use the
[MAME VIA model](https://github.com/mamedev/mame/blob/master/src/devices/machine/6522via.cpp)
as an additional implementation reference; the undocumented combined setting
is a compatibility model, not independently calibrated silicon behavior.
Changing serial ACR mode terminates the current transfer and cancels pending
samples; the next SR access starts a transfer in the new mode. Revision-specific
disabled-mode behavior and asynchronous subcycle clock glitches are not modeled.

All 993 native groups pass. All 85 groups for VIA, BlackBox Floppy and shared
drive services pass ASan and UBSan with all 726 translation units instrumented.
This verifies the shared component, not a booted Atari/BASIC system: stock
firmware boot, the parent BlackBox, simulator/application assembly and native
application integration remain unfinished.

The shared ACIA 6551 (`acia.cpp`/`acia.h`) is now linked into the portable test
runner. Thirty-eight groups cover register aliases, deterministic reset,
two-stage transmit buffering, transmit-empty interrupt cadence, all internal
baud selections including 3600, fractional 109.92/134.58 timing, receive-ready
callbacks, polling backoff, overrun, framing and parity errors, independent
status/data acknowledgement, DTR/RTS/CTS, modem-status latches, programmed reset,
echo, and byte delivery while transmit BREAK is selected. Timing uses the
configured scheduler rate, with 5/6/7/8-bit data masks, parity duration and the
documented one/two/one-and-a-half stop-bit combinations. An external 16x clock
can drive TX/RX, with independent RX clock selection; zero external frequency
supplies no clock.

The implementation initializes all state, preserves external modem inputs
through reset, exposes framing failures in status, retains errors until the
data register is read, and allows a new receive IRQ on overrun after the old
IRQ was acknowledged. DCD/DSR status remains latched until status is read,
then reports a subsequent physical change with another interrupt. DTR disables
new reception and aborts TX while allowing an already-started RX frame to
finish. CTS finishes the current TX character before holding a queued byte;
RTS high alone does not inhibit TX. Echo returns decoded bytes half a bit after
frame completion and stops on overrun. Tests exchange every byte value between
two production ACIAs on shared schedulers and exercise simultaneous TX/RX.
Unwired modem inputs default to enabled, preserving receive IRQ delivery for
the existing BlackBox and MIO models that expose modem status through their
PIA. Explicit DCD/DSR setters still model changes and disconnected inputs.

Serialized snapshots now preserve TX/RX shifters and remaining deadlines,
latched errors/IRQ sources, transmit-empty timer phase, polling backoff and
pending echo. Loading does not consume host input and retains externally
supplied line/clock states. Tests compare uninterrupted execution against
restoration at a different epoch, repeated loads and restoration over existing
activity. Callback tests reset, shut down or queue more data from IRQ, receive
and transmit callbacks, ensuring old event handlers cannot revive a stopped
device. Shutdown cancels both schedulers and is safe to repeat.

Register behavior follows the classic
[Rockwell R6551 documentation](https://www.retrodocs.fr/wp-content/uploads/pdf/Rockwell-R6551.pdf#page=3),
not the later WDC variant with permanently asserted TDRE. This remains the
emulator's byte-level interface: each started frame retains its initial format
and baud, and RX completion is represented at the end of the frame rather than
the physical stop-bit sampling point. Optional parity metadata comes from a
host decoder; bytes alone cannot reconstruct a stripped parity bit. TxD/RxD
waveforms, continuous BREAK waveforms and subcycle start-bit detection are not
modeled. Native physical serial-port integration and stock BlackBox firmware
have not yet been verified.

All 1031 native groups pass. All 129 selected ACIA, VIA, BlackBox Floppy and
drive-service groups pass ASan and UBSan with all 728 translation units
instrumented. The parent BlackBox, complete Atari/BASIC boot, simulator and
native application assembly remain unfinished.

The complete BlackBox device (`blackbox.cpp`/`blackbox.h`) is now shared. Its
PIA, VIA, ACIA, SCSI disks, floppy expansion, serial and parallel child buses
run behind the production memory manager and schedulers. Forty-four portable
groups cover mapped ranges, all ROM banks for 16/32/64KB images, both 16KB dump
layouts and ambiguous signatures, firmware reload and the built-in NoFirmware
fallback, 8/32/64KB RAM banking, live RAM configuration, PIA address swapping,
register aliases, pass-through accesses and actual main-CPU reads of the ROM.
The port fixes the ROM range report, the classic-layout signature mask, RAM
remapping after settings changes, initial button levels and button-state queries.

Serial tests transmit every byte, receive through the production ACIA, check
format timing and PIA-driven terminal lines, and acknowledge overlapping VIA
and ACIA IRQs in both orders. Attaching a serial child now samples its initial
status and subscribes to read-ready notifications; detach removes both callbacks.
Printer tests cover every byte, strobe edges, lazy fallback output and child
replacement. The floppy bridge forwards the host's decoded VIA accesses to the
production Floppy controller. SCSI tests issue commands through the BlackBox
VIA pins against production file-backed VHD devices, covering capacity, 256/512
byte reads/writes, preservation of the untouched half-sector, write protection,
request sense, reset, active detach, slot compaction and duplicate-child rejection.
Removal stops iterating after erasing an entry, and shutdown works before
initialization and when repeated, including pending IRQs and button events.

ZIP snapshots now include VIA and ACIA state alongside PIA, RAM and ROM bank
selection. Timer, transmit/receive and button-release deadlines continue at a
new scheduler epoch; repeated loads replace prior activity. Loading does not
print another strobe or pull a new host serial byte. Tests cover button overlap,
RAM/ROM restoration, pending IRQs, serial frames, printer state and missing-state
reset. Active SCSI transfers still report partial snapshot accuracy: the target
interface cannot serialize its active buffer. Loading aborts the old command,
cancels its delay and restores an idle bus before applying host pins; it does
not promise to resume an interrupted SCSI transfer or roll back VHD storage.

All 1075 native groups pass. All 174 selected BlackBox, SCSI disk, VIA, ACIA and
drive-service groups pass ASan and UBSan with all 732 translation units
instrumented. Tests use generated ROMs and VHDs. Stock CSS firmware boot,
physical serial-port integration, complete Atari/BASIC boot, simulator and
native application assembly remain unfinished.

The complete MIO device (`mio.cpp`/`mio.h`) is shared. Forty-six portable groups
run it behind the production memory manager, main CPU, schedulers, firmware
manager and device manager. Coverage includes all 4096 RAM pages (1MB), RAM
enable/pass-through and reset, four ROM banks and the bank-select gate logic,
8KB/16KB EPROM layouts, firmware reload and built-in NoFirmware fallback,
register aliases, mapped ranges, ROM protection and actual 6502 ROM reads.
The ROM range report now includes D800-DFFF, and snapshots encode the bank
selection in the register's actual bit positions.

Serial tests check attachment status, status changes, terminal controls,
read-ready notifications, all transmitted byte values, receive IRQ acknowledgement,
and frame formats. Printer tests check every byte, rising strobe edges, lazy
fallback output, child replacement and IRQ overlap with the ACIA. Attaching a
serial child samples its current status and installs both status and read-ready
callbacks; detach removes both. Shutdown cancels pending serial and SCSI events,
detaches children, removes memory layers and releases IRQs, including when
repeated or called before initialization. Removing a SCSI child stops iterating
after erasing its vector entry, and duplicate or already-parented disks are rejected.

SCSI tests issue commands through the mapped MIO registers against production
file-backed VHDs. They verify capacity, inverted data, deferred ACK release,
256-byte reads/writes, preservation of adjacent half-sectors, multiblock
transfers, write protection, request sense, reset, debug reads without bus side
effects, active detach and compacted target IDs. A multiblock test exposed a
shared SCSI bus deadlock: replacing a transfer buffer while retaining DATAIN
or DATAOUT phase did not start the next REQ/data byte. New transfers now start
their handshake even when the phase is unchanged. A direct SCSI disk test checks
three-block reads/writes for both 256-byte and 512-byte sectors.

MIO ZIP snapshots preserve the full RAM, selected and disabled memory windows,
ACIA transmit/receive deadlines, printer IRQ and output latch without emitting
another strobe or consuming a host serial byte. Host modem inputs retain the
attached child's current status. Loading aborts old SCSI buffers and delays
before applying restored host pins. Active SCSI transfers still report partial
snapshot accuracy; snapshots do not resume an interrupted command or roll back
VHD storage. Tests use generated ROMs and VHDs. Stock MIO firmware boot, physical
serial-port integration, complete Atari/BASIC boot, simulator and native
application assembly remain unfinished.

All 1122 native groups pass. All 221 selected MIO, BlackBox, SCSI disk, VIA,
ACIA and drive-service groups pass ASan and UBSan with all 736 translation
units instrumented.

The IDE task-file/PIO core (`ide.cpp`/`ide.h`) is shared. Forty portable groups
exercise it against production file-backed VHDs, with an observable host-device
adapter for geometry and IO failures. Tests cover register/reset signatures,
busy register reads and ignored writes, master/slave selection, data-latch peeks,
8-bit/16-bit transfers, single/multisector LBA and CHS reads/writes, encoded-zero
256-sector requests, media bounds, read-only media, host IO failures, diagnostics,
seek/recalibrate, multiple-mode settings, transfer features and debug sector IO.
The existing polled PIO transfer model is retained; this does not add a DMA
engine or claim full ATA command/timing conformance.

IDENTIFY now reports current heads and sectors/track in separate words 55 and
56 instead of overwriting word 55. WRITE and READ VERIFY accept the supported
256-sector maximum, matching READ and the count-register encoding. These field
and count contracts follow the [ATA-3 working draft, sections 5.2.11 and
7.7.23-25](https://www.scs.stanford.edu/10wi-cs140/pintos/specs/ata-3-std.pdf).
Rejected read-only writes stop before exposing a data transfer, and a restored
buffered write rechecks write permission before reaching the host disk. Invalid
CHS heads are rejected. Standalone instances initialize all state, an absent
indicator manager is supported, reset discards the old transfer, and closing an
image flushes pending writes before releasing it. Debug writes also schedule a
flush. The flush timer test checks actual delivery and cancellation; the macOS
portable runner now pumps its Core Foundation run loop through the common
`ATPortableTestPumpMessages()` entry point.

IDE ZIP snapshots now retain registers, features, CHS translation, hardware and
software reset, multiple/8-bit modes, command phase and relative deadline,
buffer contents and position, and write-completion status. A read or partially
buffered write can continue after repeated restoration at another scheduler
epoch; loading post-commit write latency does not submit the write again.
Malformed snapshots reject inconsistent write lengths/directions, oversized
buffers, invalid positions/geometry, excessive delays and unknown versions.
Older snapshots without command/buffer state load without stale BSY/DRQ flags.
Active transfers, including pending read data, continue to report partial
snapshot accuracy because the host disk contents are external and are not
rolled back by a snapshot. Integration with the remaining IDE devices, complete
Atari/BASIC boot, simulator and native application assembly remain unfinished.

All 1162 native groups pass. All 263 selected IDE/image, MIO, BlackBox, SCSI,
VIA, ACIA and drive-service groups pass ASan and UBSan with all 740 translation
units instrumented.

The XEL-CF and XEL-CF3 device (`xelcf.cpp`/`xelcf.h`) is shared. Twenty-eight
portable groups run its mapped registers through the production memory manager,
main CPU and schedulers against real file-backed VHDs. They cover the existing
decoded register ranges, bus pull-ups/signature, child enumeration and ownership,
two-disk capacity, master/slave selection, 8-bit PIO sector and multisector
reads/writes, write protection, debug reads without reset/data advancement,
variant-specific reset reads/writes, reset selection and the XEL-CF3 swap latch.
A real 6502 program issues an IDE command, polls BSY and reads a disk byte through
the mapped registers. Empty and full buses, replacement, a lone slave, optional
indicators, pass-through accesses and repeated/pre-initialization shutdown are
also checked. Duplicate or already-parented disks are rejected, enumeration no
longer dereferences empty slots, and destruction cleans up layers and children.

Resetting the IDE devices also resets the wrapper's cached drive selection to
match their reset task files. The shared IDE core no longer hides status for an
existing lone slave; its absent-slave special case applies to the master device.
A separate IDE test checks normal/debug/alternate status and actual data in
that configuration. XEL-CF2 no longer advertises the XEL-CF3-only swap button.
The existing reset-register decoding and swap-latch behavior are retained;
these tests verify the emulator's model rather than a physical board schematic.

The device now implements snapshots for both IDE cores, selected drive and swap
button/latch state. ZIP round trips resume partial reads and writes at another
scheduler epoch, preserve a held button, reset missing state, and serialize both
pending disk buffers in the same archive with distinct payload names. Transfer
accuracy flags propagate from both cores. Host disk contents remain external
and snapshots do not roll them back. Stock boot firmware, complete Atari/BASIC
boot, simulator and native application assembly remain unfinished.

All 1191 native groups pass. All 292 selected XEL-CF, IDE/image, MIO, BlackBox,
SCSI, VIA, ACIA and drive-service groups pass ASan and UBSan with all 743
translation units instrumented. The block-device interface header also compiles
standalone after declaring its wide-string return type.

The PBI Disk Patch (`pbidisk.cpp`/`pbidisk.h`) is now shared.
Twenty-four portable groups exercise its production PBI manager, memory map,
CPU, CIO and SIO managers. They cover ROM signatures/vectors and padding,
selection and reset, register-write interception, ROM protection, missing
services, initialization order and repeated shutdown. Bridge tests call all
six CIO entry points, asynchronous continuation, native-device fallback, SIO
read/write acceleration and its enable/interrupt guards. CPU tests execute the
included PBI firmware's initialization, IRQ, CIO, SIO and polling routines.

The device now dispatches DCE6 to the CIO continuation used by the firmware's
CIODoPoll loop, reports its D800-DFFF mapping, applies an early PBI selection
after memory-map initialization and releases resources on destruction.
Selection and writes tolerate missing layers/services during initialization.
The existing save-state-agnostic policy is retained: PBI selection and CIO/SIO
operation state belong to their respective managers.

All 1215 native groups pass. All 72 selected PBI, CIO, SIO, MMU, memory-manager
and device-manager groups pass ASan and UBSan with all 746 translation units
instrumented. The firmware-poll test reproduces the former DCE6 hang and now
returns through the real 6502 firmware with the expected byte and stack pointer.
Complete Atari/BASIC boot, simulator and native application assembly remain
unfinished.

Rapidus (`rapidus.cpp`/`rapidus.h`) is now shared. Fifty-three portable groups
exercise the production device with the real CPU, memory manager, MMU, PIA,
PBI manager, firmware manager and persistent device storage. Coverage includes
FPGA configuration and all sixteen low flash banks, both PBI firmware images,
6502/65C816 switching and both acceleration multipliers, SRAM/write-through
windows, PORTB/BASIC/self-test gating, linear and four-bank SDRAM, bank-zero
wrapping, RapidOS kernel overrides and U1MB pre-lock priority. Hardware-mirror
access bypasses Rapidus overlays and protection; protected CPU reads execute
the real 65C816 ABORT handler. Flash tests cover identification through both
windows, programming, sector/chip erase, dirty state, saving and cold reset.
EEPROM tests cover byte/address wrapping, invalid device addresses, reset and
profile persistence through the real storage manager.

CPU tests also load the built-in Rapidus bootstrap firmware and execute its
EEPROM initialization, default reset, byte reads, checksum and hardware-config
entry points with native 65C816 calls and a balanced stack. The firmware comes
from `src/Kernel/source/Rapidus`; these are component-level firmware calls and
do not establish a complete Atari/BASIC boot.

Regressions fix the missing PB4 mapping notification, synchronize flash control
reads across both windows when entering/leaving identification mode, reset the
EEPROM transaction state, and discard unfinished flash commands on cold reset.
Shutdown/destruction remove memory layers, PBI membership, PIA callbacks and
storage registration, and pre-initialization reset/selection are safe.

The shared virtual-storage helper and bus-signal implementation are also built
on macOS, with seven additional portable groups for profile load/save,
unregistration, reconnection, aggregation and lifetime. Bus-signal shutdown now
clears its aggregate counts before reuse. All 1275 native groups pass. All 118
selected Rapidus, core-service, main-CPU, memory, MMU, PIA, PBI and device-manager
groups pass ASan and UBSan with all 751 translation units instrumented.
Complete Atari/BASIC boot, simulator and native application assembly remain
unfinished.

The shared DS1305 RTC (`rtcds1305.cpp`/`rtcds1305.h`), needed by Ultimate 1MB,
is now built on macOS. Twenty-two portable groups drive its real serial pins
with both SPI clock polarities. They cover byte order, single and burst RAM
access, RTC/RAM address wrapping, CE gating, repeated clock levels, aborted
address/data transfers, output-bit stability, register access and diagnostics.
The existing 114-byte persistent image round-trips exactly, cold reset preserves
stored data, and initialization clears it.

An optional instance-local calendar provider makes time checks deterministic;
the default still reads the host's current local calendar. Tests cover all 24
hours in both formats, repeated 12-hour reads, midnight/noon, AM/PM, date/year
encoding and a stable calendar throughout a burst. Regressions preserve the
12-hour mode bit, correct the displayed hour, retain Alarm 0 seconds during
calendar reads, and ignore writes to the read-only status register. Register
semantics were checked against the
[manufacturer's DS1305 datasheet](https://www.analog.com/media/en/technical-documentation/data-sheets/ds1305.pdf).

The original host-clock model is retained: time/date writes are stored, while
subsequent RTC reads use the host calendar. Oscillator-stop, write-protect and
alarm-interrupt generation remain outside this model. All 1297 native groups
pass, and all 22 DS1305 groups pass ASan and UBSan with all 752 translation
units instrumented. Ultimate 1MB integration, complete Atari/BASIC boot and
native application assembly remain unfinished.

Ultimate 1MB (`ultimate1mb.cpp`/`ultimate1mb.h`) is now shared. Its flash-write
notification uses the portable indicator interface; the Windows caller still
resolves the existing flash-chip option and passes the chosen type explicitly.
Fifty-five portable groups exercise the complete production component on the
real CPU, MMU, PIA, PBI manager, cartridge port, flash, DS1305 and device storage.
They cover all four RAM configurations and PORTB values, all SDX/kernel/BASIC/
game/PBI banks, configuration lock, I/O RAM, external-cartridge pass-through and
sense, PBI-button mode, stereo/Covox signals and VBXE/SoundBoard notifications.
Flash tests include identification/programming for all four configured chips,
write protection, saving, erase, kernel/self-test/BASIC/game shadows, pre-lock
mapping and debugger peeks during erase. RTC tests use the actual D3E2 bridge
for both SPI polarities, burst/wrapped RAM access, aborted transfers, operation
after config lock and profile persistence. A real 6502 program changes the SDX
bank, locks configuration and reads both cartridge and kernel ROM.

Regressions correct pre-lock flash writes to target the visible ROM bank,
keep debugger reads from advancing erase status, initialize cartridge gating,
and remove hooks/PBI membership before deleting layers. Destruction and repeated
shutdown release the component's resources; pre-initialization resets are safe.
State loading now disables stale OS hooks when the restored kernel is invalid.

Version-1 architectural snapshots retain PBI enable and firmware bank, SDX module
enable separately from cartridge enable, and the correct external-cartridge
gate. JSON round trips verify those fields, signals, ROM selection and config
lock. Legacy files without a version are accepted with their old cart encoding
translated and recoverable PBI state restored. The old format omitted module
enable and the enabled/default-ID-1 PBI distinction, so those lost values cannot
be recovered exactly. Missing state invokes cold reset as required by the
snapshot interface; unsupported future versions reject before changing state.
The component reports partial snapshot accuracy: firmware contents, RTC NVRAM
and active flash/SPI transactions remain outside this register snapshot.

All 1352 native groups pass. All 170 selected U1MB, DS1305, core-service,
Rapidus, MMU, memory-manager, cartridge-port and PBI groups pass ASan and UBSan
with all 757 translation units instrumented. Full simulator/application wiring,
complete Atari/BASIC boot and native application assembly remain unfinished.

The POKEY audio monitor (`audiomonitor.cpp`/`audiomonitor.h`) is now shared.
Its view attachment uses an optional callback, with the Windows simulator
forwarding that callback to its existing renderer. Eighteen portable groups
exercise the production POKEY and audio renderer: register snapshots, all
channel masks, NTSC/PAL and bounded oversized frames, a generated tone,
mixed-sample capture/retrigger/resize and independent stereo buffers. Lifecycle
regressions retain preconfigured capture capacity, detach the previous POKEY
and view on rebinding, tolerate repeated/reentrant shutdown, and allow querying
an inactive monitor. Destruction detaches the audio engine before freeing its
buffers; view detachment can release the scope buffer safely.

The VGM player (`vgmplayer.cpp`/`vgmplayer.h`) is also shared. Twenty-one portable
groups use real POKEYs, schedulers, device services and the memory manager.
They cover PAL/NTSC clocks, stereo timing, waits and command skipping, control
ports, reset, malformed/truncated input and replacement of a playing song.
A real 6502 program reads the device's identification through its mapped
ports. A compressed-media test uses the production Deflate encoder and
`ATImageLoadAuto` to unpack VGZ, load the resulting VGM image and play it.

Successful loading atomically replaces the song and stops its old timer;
failed loading preserves the previous track. Shutdown/destruction remove
memory and timer callbacks. Equal-time writes keep file order, the sample
counter supports tracks longer than 2^32 samples, BCD timestamps retain hours,
and final waits contribute to duration and playback status. Parsing now skips
the fixed PCM-RAM-copy command without consuming subsequent commands, retains
DAC-command waits, and skips both operands of A1-AF commands. These details
were checked against the
[VGMRips VGM specification mirror](https://vgmrips.theclassicgamer.net/VGM_Specification).
The original player scope remains single-pass POKEY audio/SKCTL playback;
loop replay and sound synthesis for other chips are not implemented.

All 1391 native groups pass. All 43 selected audio-monitor, VGM, POKEY hardware,
trace and legacy-save groups pass ASan and UBSan with all 761 translation units
instrumented. Full simulator/application wiring, complete Atari/BASIC boot and
native application assembly, including native waveform views, remain unfinished.

The TCP modem worker (`modemtcp.cpp`/`modemtcp.h`) is now shared, together with
the RS-232 configuration header. Native transports preserve Winsock events on
Windows and use nonblocking sockets, `poll` and a wake pipe on macOS. Both
provide IPv4/IPv6 incoming and outgoing connections, hostname/service lookup,
numeric incoming peer addresses, TCP_NODELAY and inline TCP urgent data.
The public driver API is retained; callbacks run serially on its worker,
and owner-thread shutdown wakes and joins it before releasing resources.

Twenty-five portable groups use real local TCP peers. They cover bidirectional
transfer, refusal/bind-conflict errors, IPv4/IPv6 listening and peer addresses,
localhost lookup with address fallback, 4096-byte buffers and backpressure,
draining received bytes before a single dropped event, rebinding and stopping
an idle listener. Restarting on the same port is checked while the previous
remote peer remains open. Test port reservations wait for the native socket
worker to release its OS handle. Telnet coverage includes IAC escaping, NVT CR-NUL and CR-LF,
ATASCII detection, binary-mode and terminal-type negotiation, incoming line-mode
requests, repeated unsupported options, runtime configuration and log-only
notifications. Matching native peers send real MSG_OOB data; the same portable
test checks raw byte order and Telnet command filtering on both platforms.

Regressions reject an input byte unless its full wire encoding fits, without
advancing its consumed count or CR state. Toggling Telnet clears unfinished
negotiation state. The macOS adapter enables address reuse before binding so
the listener can restart during the previous connection's close handshake,
and tries the next resolved address after a failed connection. Collision tests
reserve the same wildcard listener endpoint used by the modem.
Received bytes remain available until drained on remote close. Protocol state
and configuration changes share the buffer mutex, and the wake handle remains
alive until the worker has joined. DNS resolution retains the original
worker-synchronous `getaddrinfo` behavior, so shutdown waits for an active
resolver call to return.

All 1416 native groups pass. All 27 selected modem and native-socket/worker
groups pass ASan and UBSan with all 765 translation units instrumented.
The same 27 groups pass a separate ThreadSanitizer build with all 765
translation units instrumented, without reported data races.
The higher-level modem emulator, its phone/modem-sound integration, 1400XL,
full simulator/application assembly and complete Atari/BASIC boot remain
unfinished.

The production telephone detectors (`ATEmulation/source/phone.cpp`) and modem
sound engine (`ATDevices/source/modemsound.cpp`) are now linked into the native
portable runner. Twenty-nine telephone groups drive real schedulers and PCM
input: pulse digits and rates, contact bounce, initial pickup, number limits,
dial deadlines, clock wrap, all sixteen DTMF keys, noise rejection and missing
interdigit gaps. They also cover cancellation, audio-tap ownership, reinitializing
with another host and resetting/shutting down from a digit callback.

Pulse validation now uses the existing minimum break and pulse-period limits,
keeps invalid-number state without an event subscriber and reports a completely
invalid first digit. Picking up the line no longer contributes a pulse. The
tone detector handles a terminating pound key without including it in the dialed
number, waits for a quiet gap after an invalid transition and discards buffered
input after dialing or a callback reset. Reset clears partial audio history;
reinitialization retires the previous host's timer and audio tap.

Nineteen sound groups use the real sample pool and sample player. Analytic
cosine references check all twelve generated DTMF keys, dial/ring/answer,
originating, training and echo-suppression tones. Other groups verify the
on/off-hook one-shot and built-in 1030 relay sample, modem mix-bus levels,
speaker/phase gates, primary/secondary stop and replacement, invalid keypad
indices, reset, destruction and host rebinding without stopping another
engine's sound.

V.32 replacement now stops the secondary sound ID. Detaching/rebinding retires
IDs through their original mixer, and shutdown clears the effective audio-enable
state. The existing approximate data-sound synthesis retains its phase and
symbol state across buffer boundaries, repeated stereo requests and skipped
audio windows. Symbol timing uses the actual mixing rate; unscrambled V.22
phase steps are also checked against an independent 600-symbol/s reference.

All 1464 native groups pass. All 50 selected telephone, modem-sound, raw-audio
and stock-sample groups pass ASan and UBSan, with all 767 translation units
instrumented. At that checkpoint, the higher-level modem emulator and 1400XL
still needed their own port and integration tests.

The complete modem emulator (`modem.cpp`/`modem.h`) is now shared. Its command
parser, serial buffers, flow control, ringing, dial/answer and handshake state
machine use the production TCP driver, sound engine and telephone detectors.
Status presentation uses `IATDeviceIndicatorManager`; the shared implementation
does not depend on the Windows renderer, console or debugger headers.

Thirty-five serial/device groups exercise real fast/slow schedulers, the async
dispatcher, audio sample player, production factory and device manager. Coverage
includes attention/echo/editing, numeric and quiet responses, S-register defaults,
queries and writes, custom terminators, invalid numbers and capacity limits,
last-command replay, stored profiles, warm/cold reset, command deadlines,
RTS/CTS, DTR/carrier control, read-ready notifications, baud mismatch and SX212
status. Initialization, shutdown, audio-host rebinding and the 1030 audio tap
are checked through the public interfaces.

Twenty-three additional groups use real localhost TCP peers. They cover binary
transfer across the 4096-byte buffers, fourteen connection rates and numeric
banners, IP dialing, outbound restrictions, refusal, IPv4/IPv6 incoming calls,
manual/automatic answer with DTR gating, guarded escape/resume and draining data
before NO CARRIER. The 1030 tests dial using physical hook pulses and PCM from
the production DTMF sound generator. All three network-simulation modes complete
their real connection flow; audio is sampled while ringing and after connection.

Regressions reject missing/out-of-range S-register values, overflowing numeric
parameters and overlong command lines. Timeouts return the parser to its idle
state, and cold reset discards old responses. Listeners start after host services
are installed and restart after a port/address-family change. The audio-output
interface now binds the modem's input tap as well as its sound engine, including
device-manager initialization and rebinding to another host.

The 1030 signals queued input after connection even without a CONNECT banner;
returning from online command mode also makes held input readable to an
event-driven serial parent. Tests exercise callbacks on the owner thread,
canceling a queued notification before destruction, and shutdown from the
notification itself. Scheduler/dispatched callbacks retain the device while
running, and a copied read-ready callback can safely clear its subscription.

A sound regression additionally mixes a window containing two successive tones.
Each queued tone retains its pitches until mixing, so a later tone cannot change
the preceding portion of an unrendered audio buffer.

All 1523 native groups pass. All 105 selected full-modem, modem-sound, TCP-driver
and native-socket/worker groups pass ASan and UBSan with all 770 translation units
instrumented. The same 105 groups pass a separately instrumented ThreadSanitizer
build without reported data races. 1400XL and 1450XLD integration, full simulator
assembly, complete Atari/BASIC boot and the native application UI remain unfinished.

The complete 1400XL V:/T: board (`1400xl.cpp`/`1400xl.h`) is now shared. Its two
PBI devices retain the original firmware banks, register decoding, SC-01 phoneme
completion/IRQ timing, disk-attention output, audio gates and ACIA-to-modem
connections. As in the original implementation, the Votrax portion models timing
and status; it does not synthesize speech.

Thirty-one portable groups use the real CPU, memory manager, PBI/IRQ managers,
device factory, firmware manager, schedulers and audio sample player. They cover
both 2KB banks through CPU/debug/ANTIC access, all selection masks, preselection,
read-only ROM and reload diagnostics. All 64 phoneme deadlines are checked one
cycle before and at completion, alongside latch masking, restrobing, IRQ enable,
disable, reset and debug-read behavior. Tests also cover write mirrors and
qualified address ranges, all audio-control combinations, disk-attention
notifications, actual dial-tone PCM, ACIA registers/TX IRQ, combined interrupt
sources, CPU execution and shutdown with pending or asserted interrupts.

Four further groups use actual localhost TCP peers through the board's registers
and owned modem. Incoming ringing drives ACIA DSR and the PBI IRQ; off-hook
answers the call, while on-hook drops carrier. Bidirectional binary transmission
at 300 baud checks ACIA debug/read side effects and interrupt acknowledgements.
Register-level hook pulses dial the configured TCP proxy. Shutdown cancels queued
read-ready work before the board is destroyed.

Regressions clear an asserted Votrax IRQ when detaching, detach modem callbacks
before retiring the ACIA, reject addresses below the board's register page and
require a successfully loaded complete ROM before reporting valid firmware.
Short-image tails are filled with FF instead of retaining a previous ROM's bytes.
The Windows test project now links the production modem from the application
once, avoiding duplicate definitions in the test library.

All 1558 native groups pass. All 140 selected 1400XL, full-modem, modem-sound,
TCP-driver and native-socket/worker groups pass ASan/UBSan and a separate
ThreadSanitizer build without reported data races; all 773 translation units
are instrumented in each build. The next board is 1450XLD. Complete simulator
assembly, Atari/BASIC boot and the native application UI remain unfinished.

The complete 1450XLD parallel disk controller (`1450xld.cpp`/`1450xld.h`) is now
shared in all three original configurations: high-level protocol emulation,
the full 8040/8048-plus-WD2797 controller, and the full TONG variant. It obtains
disk interface 0 through the existing `IATDiskDriveManager` service. The Windows
simulator already registers that service; the board no longer needs `g_sim` or
the Windows simulator header.

Fifty-six portable groups use actual firmware files, disk images, device/PBI
managers, machine/drive clocks and the audio sample player. Protocol tests cover
POST, selection and ROM mapping, attention/handshake, all supported commands,
SIO checksums, FM/MFM reads, writes with/without verification, read-only and
missing media, invalid/zero sector numbers, SD/ED formatting, receive deadlines,
byte-transfer/recovery timing, motor timeout, dirty-image notifications and
reset/shutdown cancellation. The firmware checks exercise missing, unavailable,
invalid, truncated and reloaded handler/controller ROMs.

Small real 8048 programs exercise both full controllers: CPU state, all 256
external RAM bytes and debugger maps, port inputs, busy/attention pins, latch
echo through register mirrors, the board variants' different bus-capacitance
behavior, FDC register selection and drive selection. Other programs transfer
a complete 128-byte sector in both directions through the actual FDC into/from
controller RAM, retaining Altirra's image/FDC data-inversion convention.
Tests additionally cover stepping/restoring the head, disk-removal write-protect
phases, removal during a command, history, debugger stepping, image-format
support, real rotation audio and shutdown during active controller work.
The attention integration test connects the real 1400XL control latch to the
1450XLD board through their production interfaces.

Regressions retain the data ACK before the operation result, report a bad data
checksum, reject sector zero before indexing an image, cancel an old transfer
on reset and notify the disk interface after a write. Only write-with-verify
adds its verification rotation. Full-controller reset reconciles the FDC with
the head position. Disk-change phases now use 50 ms converted to drive cycles;
shutdown cancels their event and detaches the FDC/debug target before disposal.

All 1614 native groups pass. All 91 selected 1450XLD and 1400XL groups pass
ASan/UBSan and a separate ThreadSanitizer build without reported data races,
with all 776 translation units instrumented in each build. These are board and
cross-board integration tests. Complete simulator assembly, Atari/BASIC boot
and the native application UI remain unfinished.

The full 835/1030 hardware emulation (`1030full.cpp`/`1030full.h`) is now
shared. Both variants retain the real 8048-family processor, firmware banks,
SIO bit/command queues and the production serial modem. Their distinct GPIO
maps connect to actual SIO/POKEY, audio services and the async dispatcher.
Unused Windows audio-player/debugger headers and the PCH dependency are removed.

Forty-one portable groups cover both device factories and interfaces, firmware
mapping/mirroring, stable reloads, missing/truncated ROMs, the 1030's 32 external
ROM pages, program-bank execution, 8048 state/debugger RAM, history and stepping.
GPIO tests cover loopback, carrier, Ready, command, interrupt and audio-input
gating, including independence from the ROM-address pins. SIO tests use real
POKEY reception at 300 baud, framed/unframed bytes, serial input bits, truncation,
host versus peripheral reset, an already asserted command line and command IRQs.
Lifecycle tests include reinitializing the same board and destroying a manually
attached device while receive work is pending.

Eight of those groups use real localhost TCP peers through the complete hardware
path. Small 8048 programs receive three consecutive bytes from the modem's T0
input and generate 300-baud TXD frames sent over TCP. Tests also cover bad stop
bits, short false starts and recovery, carrier/hook control, queued-callback
shutdown, connection and byte reception after peripheral cold reset, and physical
hook-pulse dialing through the configured TCP proxy.
The same programs and assertions run for both board variants.

Regressions restore an idle-high SIO input on reset, preserve the current command
level across peripheral reset and source Ready/data inputs from the real bus.
The 1030 audio gate now uses /ATE from P1 when SQT on P2 changes. The 835 firmware
reload compares equal-sized images, and incomplete internal/external ROMs are
unusable. Initialization validates host services; shutdown retains the modem's
configuration for a later reinitialization and destruction detaches pending work.

All 1656 native groups pass. All 151 selected full-835/1030, 1400XL serial-bridge,
serial-modem, modem-sound, TCP-driver and native-socket/worker groups pass ASan/UBSan and a
separate ThreadSanitizer build without reported data races, with all 780
translation units instrumented in each build. Full simulator assembly, Atari/BASIC boot and
the native application UI remain unfinished.

The 1400XL serial receive test advances its model clock in 10,000-cycle steps
without sleeping between them, yielding to the TCP worker instead. The unchanged
three-second real-time deadline and byte/ACIA/IRQ assertions still apply.
Failure output includes the received-byte count, ACIA status and elapsed model
cycles, with a failure prefix visible in the Windows CI annotations. Twenty
consecutive native executions pass after this change.

Answering an incoming call now cancels pending pulse and tone dialing. The
additional full-board reset regression exposed a hook transition interpreted as
the digit 1, whose delayed dial attempt interrupted the incoming call. A separate
serial-modem regression covers pending pulse and real PCM tone digits, preserves
the answered connection beyond both dial timeouts and verifies TCP data reception.
The full-board fixture uses the device manager's initialization/reset sequence
once; a separate test explicitly exercises a later peripheral cold reset. Its
wait loop advances in 10,000-cycle steps and yields to socket workers without
sleeping on every iteration, retaining the three-second deadline and bit-level
assertions. Incoming-call failure diagnostics distinguish TCP connection from
carrier detection and include GPIO, CPU state and elapsed model cycles.

The complete high-level 835/1030/XM301 implementation (`1030.cpp`) is now shared.
It retains the production serial modem, CIO T: handler, raw 300-baud SIO,
variant-specific dialing/audio/auto-answer commands, and all 1030 SIO emulation
levels. Full ModemLink and embedded-handler downloads retain their measured
per-block transfer rates and checksums. The existing optional loader mode is
preserved alongside the complete firmware-transfer mode.

Fifty-two portable groups use actual CIO/SIO managers with the same CPU, memory,
POKEY, PIA, fast/slow schedulers, firmware manager, async dispatcher and PCM player.
They cover factories/settings, complete/truncated/missing firmware, real CIO
hook registration/opening, all translation and parity modes, status/error flags,
buffer counts, backpressure and partial CR/LF retries, bounded input overflow,
carrier timeout, reopen/reset, initialization, reinitialization, service rebinding
and destruction with pending work. SIO tests cover baud tolerance, suspension,
PROCEED/carrier IRQs, loopback through POKEY, boot-sector probing and sector limits,
accelerated complete firmware/handler downloads and a real bus handler transfer.
Nine groups use localhost TCP peers for raw/CIO binary transfers, physical pulse
dialing, real PCM tone dialing, XM301 auto-answer, queued-input shutdown and a
closed CIO wait whose old timeout must not interrupt a new connection.

The tests expose and fix incorrect initial/reopened CIO command state, missing
output-memory counts, a CIO loopback path that bypassed reception, lost status
flags, unbounded loopback input and writes silently consumed during carrier wait.
Open now resumes the channel; close/reset detach scheduled work, and peripheral
reset clears pending FIFO data and handler counters. Incomplete firmware cannot
be downloaded as valid data. Factories apply their settings; shutdown retains
configuration for reinitialization, and CIO/SIO rebinding updates the channel and
removes registrations from the old host. MODEMDATA logging is defined once in
the shared modem module for both platforms.

All 1708 native groups pass. All 203 selected high-level/full 835/1030/XM301,
1400XL serial-bridge, serial-modem, modem-sound, TCP-driver and native-socket/worker
groups pass ASan/UBSan and a separate ThreadSanitizer build without reported data
races. All 784 translation units are instrumented in each sanitizer build.
Full simulator assembly, Atari/BASIC boot, additional devices and the complete
native application UI remain unfinished.

The complete Pocket Modem adapter (`pocketmodem.cpp`) is now shared. Its real SIO
implementation retains the four-bit MOTOR/COMMAND control protocol, communication
gating, originate/answer and pulse-dial modes, carrier/ring lines, and automatic
110/210/300/500-baud selection from POKEY's transmitted bit period.

Twenty-seven portable groups exercise all 16 control words, partial words,
the 1.5-to-4-frame timing limits, all four baud rates and their acceptance bounds,
factory/settings behavior, host-service validation, reset/reinitialization and
direct destruction. Eighteen groups use real localhost TCP peers with actual
PIA/SIO/POKEY traffic, covering binary TX/RX, receive gating, ringing, software
answering, repeated host binding, pulse deadlines, hang-up cancellation and queued
shutdown. Dedicated lifetime tests keep the fast clock alive after destroying a
separate slow clock, exercising both dial and ring events. The original code's
wrong-clock removal produces an ASan heap-use-after-free in this contract.

Dial and ring events are now removed from their owning slow scheduler. Shutdown
retains the modem/configuration for reinitialization, reset clears control state,
and hanging up cancels an outstanding dial. Pocket Modem selects a host-clocked
serial profile so its bytes at all four rates are preserved. Other 1030-family
users keep rate matching enabled by default. Initial ringing lasts the configured
two model seconds; the first RING response follows that interval. A shared-modem
regression checks this duration. The 1400XL fixture services both answer-time
DCD/DSR interrupts before checking a later hang-up through ACIA's frozen status.

All 1736 native groups pass. All 231 selected Pocket Modem, 835/1030/XM301,
1400XL serial-bridge, serial-modem, modem-sound, TCP-driver and native-socket/worker
groups pass ASan/UBSan and a separate ThreadSanitizer build without reported data
races. All 787 translation units are instrumented in both sanitizer builds.
Full simulator assembly, Atari/BASIC boot, additional devices and the complete
native application UI remain unfinished.

The complete MPP-1000E adapter (`mpp1000e.cpp`) is now shared. Its original
300-baud bit shifters connect the production serial modem to joystick port 2,
including inverted transmit/receive data, hook control, carrier and ringing.

Twenty-four portable groups use actual CPU memory, PIA, GTIA, controller ports,
machine clocks, the modem, audio player and async dispatcher. Sixteen groups
use real localhost TCP peers. They check consecutive binary bytes and stop bits,
bad framing and recovery, false starts and the half-bit acceptance boundary,
exact PAL receive timing, NTSC-to-PAL reset, initially asserted hook control,
reset during transmit/receive, reinitialization, idempotent initialization,
ring/trigger isolation, hang-up, queued shutdown and physical pulse dialing.
Other contracts cover settings, missing host services, uninitialized shutdown,
shared-port ownership and direct destruction with a pending transmit event.

The factory applies its settings, initialization validates services and shutdown
retains configuration for a later restart. Restart restores the read-ready
callback. Reset restores the idle receive pin, recomputes timing from the current
machine clock and reapplies the actual hook level even without a GPIO edge.
Shutdown detaches the port callback and cancels both bit timers before releasing
the controller port. Pocket Modem incoming-call diagnostics now identify TCP,
ring-indication and carrier failures, including elapsed model cycles.

All 1760 native groups pass. All 260 selected MPP-1000E, controller-port,
Pocket Modem, 835/1030/XM301, 1400XL serial-bridge, serial-modem, modem-sound,
TCP-driver and native-socket/worker groups pass ASan/UBSan and a separate
ThreadSanitizer build without reported data races. All 790 translation units
are instrumented in both sanitizer builds. The Pocket Modem initialization
network test also passes thirty consecutive native executions after an earlier
incoming-call failure in the first full run; the full native rerun then passes.
Full simulator assembly, Atari/BASIC boot, additional devices and the complete
native application UI remain unfinished.

The complete SX212 implementation (`sx212.cpp`) is now shared. Both original
modes remain available: the HLE CIO R: handler and the hardware SIO interface at
300/1200 baud. They use the production Hayes modem, TCP transport, audio services
and async dispatcher, including incoming and outgoing calls.

Forty-two portable groups use actual CIO hooks, CPU memory, SIO, POKEY, PIA,
machine clocks and modem services. Eighteen groups use real localhost TCP peers.
They cover binary data in both directions and at both speeds, light/heavy/binary
translation, all output parity modes, CR/LF retries under backpressure, bounded
input with wraparound and later draining, unthrottled output, carrier/sticky/speed
status, exact hang-up arguments, reset, restart, queued shutdown, dialing through
the configured proxy, and switching between CIO/SIO during an active connection.
Other contracts check real R: registration/opening, XIO permissions and errors,
output-buffer draining, BREAK, baud-tolerance boundaries, motor/command lines,
initial motor state, host-service validation/rebinding and direct destruction.

The factory applies settings. Initialization is idempotent and shutdown retains
configuration for restart, detaches host registrations and cancels polling.
Reset clears both FIFOs; close/open clear an incomplete CR/LF retry. The input
FIFO reserves one slot so the handler's eight-bit count cannot wrap to zero.
Carrier and speed status update independently of CIO mode, and enabling or
rebinding hardware SIO reconciles its current carrier/speed/motor levels.
Hardware lines remain released in HLE mode. XIO 40 validates the concurrent-mode
permission and reports an already active transfer. The SIO interface now has
owned lifetime instead of leaking its registration when changing modes.

All 1802 native groups pass. All 302 selected SX212, MPP-1000E, controller-port,
Pocket Modem, 835/1030/XM301, 1400XL serial-bridge, serial-modem, modem-sound,
TCP-driver and native-socket/worker groups pass ASan/UBSan and a separate
ThreadSanitizer build without reported data races. All 794 translation units
are instrumented in both sanitizer builds. The full hardware 850 implementation
is already shared separately from its high-level `rs232.cpp` implementation.
Full simulator assembly, Atari/BASIC boot, additional devices and the complete
native application UI remain unfinished.

The complete high-level 850 implementation (`rs232.cpp`) is now shared. It
retains all four CIO R: channel states, the original serial-child and parallel-
child buses, and all three SIO emulation levels: disabled serial hardware,
the optional stub loader, and the full serial/bootstrap protocol. Built-in
relocator and handler bytes travel through the actual firmware and SIO services.
The printer remains available in every serial emulation level.

Sixty-six portable groups use actual CIO hooks, CPU memory, SIO, POKEY, PIA,
clocks, firmware and the default printer output manager. Serial/parallel endpoint
probes check byte, rate, control-line and timing contracts. Nine groups additionally
attach the production serial modem and real localhost TCP peers. They cover binary
traffic in both directions through CIO and raw SIO at 300 and 9600 baud, incoming
and outgoing calls, DTR hang-up, reset without disconnecting the external modem,
queued shutdown and changing emulation levels during an active connection.

Other contracts cover four-channel isolation, internal FIFO bounds/wraparound,
all baud-table entries and extended speeds, parity, translation, CR/LF retries,
monitored and sticky control lines, framing status, BASIC AUX restoration, BREAK,
initialization, restart and service rebinding. Bootstrap tests check type-3 polling,
all three disk-boot sectors, sector limits, complete firmware transfers over
accelerated and actual SIO, and stream configuration/cancellation. Printer tests
check both device IDs, orientation/status, EOL and blank-line handling, checksums,
truncated accelerated frames, missing output services and lazy default output.

Settings now reach newly initialized channels, and extended speeds update both
polling periods. Reset clears UART FIFOs and pending SIO completion; repeated
initialization preserves the existing channels, while destruction detaches child
callbacks. SIO reads retain framing errors, stub polling advertises the seven-byte
stub, and a later D1: status request disables boot emulation as documented.
Normal and accelerated SIO commands both terminate an active serial stream.

Serial W commands accept and retain up to 64 bytes instead of dropping the second
half into a 32-byte CIO FIFO. The regular bus path acknowledges the frame before
waiting for serial output to drain and reporting completion. The accelerated path
drains in order and records the equivalent delay. Dedicated tests cover repeated
accelerated blocks, completion timing and reset during output. Invalid printer
frames produce no output; absent printer services report a device error.
The padded 64-byte frame and completion-after-transmission contract is described
in Avery Lee's [Altirra Hardware Reference Manual, section 9.3](https://manuals.plus/m/a60ee981abc39853adecc738676967923b13f03b9f2991bd9d1a6d2c28ee9cab).

MPP-1000E incoming-call diagnostics now identify TCP connection, ring indication
and carrier failures, including PIA input, ring state and elapsed model cycles.
An earlier ThreadSanitizer regression run failed during incoming-call setup in
the existing bad-stop-bit test. Thirty isolated consecutive ThreadSanitizer
executions then pass without reproducing it. Its cause is not confirmed;
the three-second deadlines and bit assertions are retained.

All 1868 native groups pass. All 400 selected high-level/full 850, SX212,
MPP-1000E, controller-port, Pocket Modem, 835/1030/XM301, 1400XL serial-bridge,
serial-modem, modem-sound, TCP-driver and native-socket/worker groups pass
ASan/UBSan and a separate ThreadSanitizer build without reported data races.
All 798 translation units are instrumented in both sanitizer builds. The final
native and sanitizer runs include the MPP-1000E diagnostics above. The next
device is SoundBoard, whose memory, audio and clock dependencies are shared.
Full simulator assembly, Atari/BASIC boot, additional devices and the complete
native application UI remain unfinished.

The complete SoundBoard implementation (`soundboard.cpp`/`soundboard.h`) is
shared, retaining the 1.1, 1.2 and 2.0 Preview cores, their original sample DMA,
RAM sizes, channel controls, multiplier and audio-edge output. Windows and macOS
compile the same production source.

Fifty-seven portable groups use the production CPU, mapped memory, scheduler,
IRQ controller, audio edge renderer and device manager. They cover all three
versions, every supported base address, U1MB overrides, SRAM wrapping/mirroring,
debug reads, reset/restart and host-service rebinding. Audio contracts check
literal edge times/deltas and rendered deltas, signed samples, offset and repeat
lengths, panning/scaling, channel summing, muted phase, one-shot completion,
all channel-rate thresholds, segmented rendering and the 32-bit clock wrap.
IRQ contracts cover acknowledgement, sticky flags, parameter changes between
sample boundaries, inactive channels, 64-bit deadlines beyond 2^32 cycles,
shared-line ownership and an actual 6502 interrupt handler.

The factory applies settings. Initialization validates services and is idempotent;
shutdown detaches registrations and timers while preserving configuration for
restart. Moving a clock rebases pending edges and IRQ deadlines. The $D700 base
is mapped and U1MB overrides use their effective base in register decoding.
Version changes clamp channel selection and cancel obsolete IRQs. V1 sampling
accepts a six-cycle interval, muted V1 channels retain the phase's fixed-point
format, and one-shot DMA emits its final fetched sample. V2 IRQ deadlines follow
enabled gates, sample boundaries, doubled lengths and channel-rate multipliers.
Pending deadlines can move in either direction without clearing a fired IRQ.
The multiplier uses defined unsigned accumulator wrapping and signed fixed-point
division without left-shifting negative integers; the original overflow triggers
UBSan in the dedicated accumulator contract.

All 1925 native groups pass. All 142 selected SoundBoard, IRQ, audio-edge, Covox,
SlightSID, audio-monitor and U1MB groups pass ASan/UBSan and a separate
ThreadSanitizer build without reported data races. All 802 translation units
are instrumented in each sanitizer build. Full simulator assembly, Atari/BASIC
boot, additional devices and the complete native application UI remain unfinished.

The complete MyIDE implementation (`myide.cpp`/`myide.h`) is shared: internal
MyIDE at $D100, cartridge MyIDE at $D500, and MyIDE-II with either CPLD revision.
It retains both IDE devices on legacy MyIDE, the MyIDE-II CF power/reset/alternate
register state machine, 512KB flash and SRAM, both 8KB cartridge windows and the
128-byte keyhole. The Windows application and native macOS build use the same
production source.

Forty-nine portable groups exercise the real CPU/memory bus, cartridge-port
arbitration, firmware manager, IDE engine, VHD files and snapshot serializer.
They cover 8-bit and low-byte-only 16-bit PIO, master/slave and slave-only
configurations, multisector reads/writes, write protection, debug peeking,
the newer CPLD's data-register window, CF power sequencing and hot removal.
Memory tests check all 64 ROM/SRAM banks and all 4096 keyhole pages, read-only
and disabled windows, flash identification/program/erase, debug polling,
firmware saving/reloading and operation without indicator services.
Snapshot tests serialize complete ZIP packages including RAM and partial IDE
transfers, then restore their exact continuation. They also cover CF latches,
alternate registers, disabled cartridge windows, default states, invalid page
values and persistent flash writes.

Factories apply CPLD settings. Initialization validates host services and is
idempotent; destruction releases cartridge registrations, mapped memory, flash
events and disk children. CF latches retain writes made without a card. Cold
reset resets both IDE cores and the flash command state. All three flash access
paths update the cartridge read layers while preserving the host's window
enables; keyhole writes also report dirty/firmware status, and debug reads leave
flash toggle bits unchanged. MyIDE-II snapshots restore the keyhole bytes in
the correct order, accept a correctly typed default state and reject page
values outside the device's address space before changing its mappings.

The SoundBoard test machine and its rebound memory host now allocate large CPU
and memory-map objects on the heap. This fixes the Windows test thread's stack
overflow without increasing its stack limit or changing the production device.
The separate SoundBoard correction passes both Windows and macOS CI.

All 1974 native groups pass. All 217 selected MyIDE, SoundBoard, IDE/image,
XEL-CF, cartridge, flash, firmware and memory-manager groups pass ASan/UBSan and
a separate ThreadSanitizer build without reported data races. All 806 translation
units are instrumented in each sanitizer build. The next devices are SIDE and
SIDE2, whose IDE, flash, DS1305 and NVRAM-service dependencies are shared.
Full simulator assembly, Atari/BASIC boot, additional devices and the complete
native application UI remain unfinished.

The complete SIDE/SIDE2 implementation (`side.cpp`/`side.h`) is shared. It keeps
the original CompactFlash/IDE interface, SDX/top-cartridge priority, all 64 flash
banks, SIDE2's paired 16KB mapping, flash commands, DS1305 serial clock, virtual
NVRAM storage, buttons and snapshots. It no longer needs Windows UI or simulator
headers; the Windows application and macOS compile the same production source.

Fifty-five portable groups use actual CPU/memory access, cartridge arbitration,
firmware files, VHD-backed IDE, the DS1305 and the snapshot/profile serializers.
They cover 8-bit and low-byte-only 16-bit PIO, multisector transfers, read-only
media, reset aliases, IDE gating, hot removal and its latched status, absent
cards and debug reads. Memory contracts check all SDX/top banks and 16KB pairs,
priority combinations, physical-switch sensing, cartridge/control enables,
flash ID/program/erase and debug polling. RTC contracts exercise both serial
polarities, all user-RAM addresses and wrapping, partial writes, initial NVRAM,
profile saving/loading, reset/restart and diagnostic output. Serialized snapshots
resume partial disk reads/writes, preserve physical switch and persistent
flash/clock RAM, and honor current cartridge enables and card presence.

Initialization validates its host services and is idempotent. Destruction
detaches mapped memory, cartridge ownership, flash events, disk children and
virtual-storage callbacks. Cartridge rebinding updates its mapping sense, and
the physical SDX switch also reports a changed sense. Bank-reset button release
does not reset a newly selected bank. Empty IDE debug reads match normal reads;
restoring a default snapshot retains the removed indication for an absent card.
Flash activity and firmware usability update independently of indicator services,
and invalid writable-firmware indices leave the output and dirty flag untouched.
RTC callbacks use their supplied storage manager, including when its service
registration changes after initialization.

All 2029 native groups pass. All 251 selected SIDE, MyIDE, IDE/image, XEL-CF,
cartridge, flash, DS1305, NVRAM-service, firmware and memory-manager groups pass
ASan/UBSan and a separate ThreadSanitizer build without reported data races.
All 810 translation units are instrumented in each sanitizer build. The next
dependency to verify is the shared V3021 clock before the KMK/JZ IDE boards.
Full simulator assembly, Atari/BASIC boot, additional devices and the complete
native application UI remain unfinished.

The shared V3021 clock (`ATEmulation/source/rtcv3021.cpp`) now has 22 portable
groups and is linked into the native test runner before the KMK/JZ IDE adapter.
Its source and public header compile without the Windows precompiled header.
Construction initializes RAM, shadow RAM and serial state, including the byte
shift register. A replaceable time provider supplies a complete local `std::tm`
for deterministic calendar contracts; the default uses a checked, thread-safe
local calendar conversion on each platform.

Contracts cover every value at every RAM address, literal LSB-first transfers,
reserved addresses, partial command/data transfers, eight-read synchronization,
debug peeking, saving during a read, ten-byte NVRAM round trips and shadow
restoration after clock reads and later user writes. Calendar contracts check
latched data, changed flags, lock handling, the host default and seventeen fixed
dates spanning leap years and century/year boundaries.

Weekdays now use Monday=1 through Sunday=7, and the final calendar register holds
a week number instead of a duplicate day of month. Host ISO week 53 is represented
by V3021 week 0. The weekday numbering and 00-52 week register range follow
EM Microelectronic's [V3021 datasheet, table 6 and Clock and Calendar](https://www.rxelectronics.sg/datasheet/6a/v3021so8a.pdf#page=9).
Clock setting retains Altirra's original host-clock policy: command E enforces its
lock and clears RAM status; subsequent clock reads use the configured time provider.

All 2051 native groups pass. All 58 selected V3021, DS1305, U1MB RTC and core
device-service groups pass ASan/UBSan and a separate ThreadSanitizer build without
reported data races. All 811 translation units are instrumented in each sanitizer
build. The preceding SIDE/SIDE2 commit also passes Windows and macOS CI.
The next file is the KMK/JZ IDE board implementation; full simulator assembly,
Atari/BASIC boot, additional devices and the complete native UI remain unfinished.

The complete KMK/JZ IDE and IDE+2 board (`Altirra/source/kmkjzide.cpp` and
`Altirra/h/kmkjzide.h`) is now shared, including revisions C, D, S and E.
It uses the production IDE, V3021, main/SDX flash, PBI manager, cartridge port,
IRQ controller, NVRAM storage and revision S Covox. Windows keeps its native
configuration dialogs and compiles the same implementation without its PCH.

There are 66 portable groups. They cover all board revisions and PBI IDs,
16-bit and 8-bit PIO against real VHDs, master/slave and slave-only operation,
multi-sector writes, read-only media, data-latch aliases and debugger reads.
A real 6502 program drains a complete sector through the two byte latches.
Memory tests cover both v1 ROM/RAM banks, all 64 main-flash/RAM/SDX banks,
CPU and ANTIC gating, real external-cartridge pass-through, flash IDs,
programming, sector erase/polling, reset, dirty-image saving and firmware reload.
RTC tests check serial NVRAM, profile load/save and guarded clock shadows.
IRQ tests check ID masks, sticky assertions, acknowledgement, reset and other
IRQ owners; audio tests render revision S mono edges through the production
edge player and exercise revision changes, mixer rebinding and shutdown.

Initialization now validates required services and tolerates repeated binding
to the same services. Changing the live scheduler, memory manager or IRQ
controller requires shutdown; cartridge and audio hosts can be rebound.
Shutdown releases both IDE images and their timers, all mappings and host
registrations. Storage callbacks use the manager supplied to them.
Main flash control reads follow PBI selection, including debugger and ANTIC
access, while SDX banking and revision S audio remain independent of PBI selection.
Main and SDX firmware usability are tracked separately; SDX is required when
its physical boot switch is enabled. Flash activity updates usability even
without an indicator host. Toggle clicks retain Windows menu semantics and
ignore release events; the SDX boot switch takes effect at cold reset.

All 2117 native groups pass. All 145 selected KMK/JZ, IDE, PBI, cartridge-port,
Covox, V3021 and device-service groups pass ASan/UBSan and a separate
ThreadSanitizer build without reported errors or data races. All 815 translation
units are instrumented in each build. Stock IDE+ firmware boot, full simulator
assembly, complete Atari/BASIC boot, additional devices and the complete native
UI remain unfinished.

The full application preference store (`Altirra/source/options.cpp` and
`Altirra/h/options.h`) is shared. It retains all existing preference keys for
display, simulator errors, media write modes, flash chips, themes, compatibility
databases, directory polling, accessibility and process efficiency. The shared
registry API uses the native persistent preferences implementation on macOS.
`Altirra/source/cartridgeoptions.cpp` now connects these preferences to the
cartridge emulator on both platforms, replacing the macOS default-only bridge.
Per-cartridge flash overrides remain supported.

Seventeen portable groups check literal defaults in poisoned storage, legacy
key loading, the saved schema and Unicode paths, signed/unsigned values,
round trips, unknown enum values, dirty-state gating and nested save suspension.
The default process efficiency mode is now explicitly initialized. Unbalanced
resume calls cannot underflow the save-suspension counter.
Preference callbacks can be removed when their owners close. Broadcasts tolerate
registration, removal, owner destruction and reentry during notification;
removed registrations cannot be revived by adding the same function and data
again. New registrations join the next broadcast unless runNow is requested.
Tests force callback-container reallocation and exercise all these lifetimes.
The flash-default test reads literal AMD, ST and SST manufacturer IDs through
the real Maxflash cartridge bus after selecting each chip in global preferences.

All 2134 native groups pass. All 35 selected preference, cartridge and OS-helper
groups pass ASan/UBSan and a separate ThreadSanitizer build without reported
errors or data races, with all 817 translation units instrumented in each build.
Full simulator assembly, Atari/BASIC boot, additional devices and the complete
native application UI remain unfinished.

The complete main-CPU debugger adapter (`Altirra/source/debugtarget.cpp` and
`Altirra/h/debugtarget.h`) is shared. Its constructor binds an actual CPU,
memory manager, scheduler and the machine's global debug-memory accessors.
Windows now supplies these from the owning simulator instance. The adapter
retains all CPU modes, register access, ordinary versus debugger reads,
global address spaces, memory spans, history control/extraction and clock APIs.

Twenty-four portable groups use the real 6502/65C02/65C816 core and memory bus.
They check executed register values, all native register halves, width gating,
emulation/native transitions, unchanged-PC edits halfway through an instruction,
PC redirection, banked reads/writes, actual I/O side effects and debugger peeks,
all host namespace tags, 24-bit span wrapping with retained namespace tags,
two independent machines and the production disassembler. History tests check
literal instruction PCs/opcodes/registers, chronological extraction, ring wrap,
range clipping, invalid requests, independent tracing ownership and NTSC/PAL
clock rates. Leaving emulation now precedes native-register writes so those
registers and widths are accepted. History extraction stops at the current
counter and rejects requests outside the advertised retained capacity.

The banked-access contract exposed two bugs in the memory manager's fast path.
A mapping that crossed bank zero could write high-bank entries into a shared
dummy table; all high banks then pointed at the final bank. A partial update
after removing an overlay could also lose the underlying layer's bank offset.
The fast path now activates every affected high-bank table and includes the
update's initial bank in the backing-memory pointer. Four additional portable
groups check ordinary/debug reads and writes across all 256 banks, partial
updates, untouched unmapped banks and read-only mappings.

All 2162 native groups pass. All 115 selected adapter, CPU, memory, disassembly,
breakpoint, MMU, Rapidus and VBXE groups pass ASan/UBSan and a separate
ThreadSanitizer build without reported errors or data races; all 821 translation
units are instrumented in each build. The preceding preference-store commit
passes both Windows and macOS CI. Complete simulator assembly, Atari/BASIC boot,
additional devices and the complete native application UI remain unfinished.

The full debugger logging bridge (`Altirra/source/debuggerlog.cpp` and
`Altirra/h/debuggerlog.h`) is shared. Its context provider binds the real ANTIC,
cassette and scheduler, plus the machine's elapsed-time accessor. Windows uses
the same provider with its simulator. Queries are limited to requested tags;
only available observations are formatted.
All original beam, cassette, elapsed-seconds and raw-tick formats and tag order
are retained, including the empty-tape marker and elapsed time modulo 100 seconds.
Both literal and printf-style messages go through the shared console and the
optional secondary logger, including the existing Windows startup-log hook.

Each message owns its buffer and retains its callback bindings during delivery.
Nested console, context-provider and secondary-logger calls cannot overwrite
an outer message. Rebinding or shutdown cancels the previous binding's pending
delivery. Shutdown releases the machine connections and installs inert core
callbacks; Windows detaches logging before shutting down its simulator.
Configuration and delivery use the application thread, as required by the
console and machine services. Bound machine services must outlive the provider.

Twenty-one portable groups check all sixteen tag combinations, literal format
goldens, 32-bit wrap, minute/modulo boundaries, missing observations, disabled
channels, long formatted messages, UTF-8 and actual log-file CRLF bytes.
Reentry, rebinding, captured-callback lifetimes and shutdown/restart are checked
through the real core logging API. Machine tests use actual ANTIC scanlines,
loaded/seeking/unloaded tape images and scheduler ticks. A further native AppKit
group checks the full logging path into NSTextView, Unicode text, output without
opening a window, closure during text-storage notification and reopening.

All 2184 native groups pass. All 37 selected logging, console, cassette and ANTIC
groups pass ASan/UBSan and a separate ThreadSanitizer build without reported
errors or data races; all 824 translation units are instrumented in each build.
Complete simulator assembly, Atari/BASIC boot, additional devices and the
complete native application UI remain unfinished.

The full rewind manager (`Altirra/source/autosavemanager.cpp` and
`Altirra/h/autosavemanager.h`) is shared. The Windows adapter binds it to the
actual simulator's CPU, ANTIC, event manager, snapshots, timing and disk-transfer
status. Native hosts provide the same machine services; the optional wall-clock
override defaults to the existing native date service. No simulator substitute
or no-op snapshot implementation is introduced.

Forty portable groups exercise the original NTSC/PAL cadence, wall-clock and
frame gates, VBI/NMI capture boundary, disk-transfer exclusion, near/far retention
goldens, rapid rewind, branch truncation, metadata and thumbnails. They capture
and restore production CPU, ANTIC/GTIA and memory state in a component fixture;
this does not establish a full Atari/BASIC boot. Reset now cancels pending NMI
captures. A failed capture or restore preserves rewind history, and disabling,
resetting or reentering through host callbacks cannot append stale captures or
resurrect cleared history. Views retain their snapshot/thumbnail data after the
manager shuts down; applying such a view has no effect. Operations and services
remain confined to the machine thread. The event dispatcher now restores its
iterator chain when callbacks throw, including nested notifications.

All 2224 native groups pass. One earlier full run failed to establish a local
SX212 TCP connection; ten isolated executions and the subsequent full run pass.
That intermittent connection failure is not claimed to be fixed here. All 56
selected rewind, CPU, ANTIC/GTIA, event and serialization groups pass ASan/UBSan
and a separate ThreadSanitizer build, with all 827 translation units instrumented
in each build. Complete simulator assembly, Atari/BASIC boot, additional devices
and the complete native application UI remain unfinished.

Profile storage, inheritance and exchange routing are now shared in
`Altirra/source/settingsprofiles.cpp`, with the public `settings.h` interface.
The legacy category tags, registry layout, saved-category fallback, cycle
fallback to the global profile, stock profiles, input-map-before-input order,
temporary/bootstrap suppression and profile-switch reset sequence are retained.
Windows binds its existing machine/UI category exchangers and post-load updates;
those platform-specific exchangers remain in Windows `settings.cpp`. Native
machine/presentation bindings for those categories are still needed. Missing
bindings are rejected when required; NVRAM-only notifications work independently.

The new shared `settingsnvram.cpp` binds the real device manager to per-profile
NVRAM and the original global `Nonvolatile RAM` location. The Windows simulator
uses the same function. Thirty-three portable groups check the profile engine,
callback additions/removals/owner destruction/reentry/exceptions, host detachment,
and real device-manager/V3021 NVRAM round trips and isolation between profiles.
Deleting a default profile now persists the replacement default mapping. Saved
category metadata is committed after successful exchanges; failed payload writes
are not claimed to be a transaction. Detaching/rebinding the host cancels further
callbacks and machine/UI calls in the active operation. Services stay confined
to the machine thread. `devicemanager.h` now includes its own refcount dependency.

Windows logging now attaches the cassette and timing provider after simulator
initialization, avoiding a reference to an unconstructed cassette during startup.
One further portable group verifies logging before machine creation, attachment,
detachment and machine destruction while preserving the startup log sink.

All 2258 native groups pass. All 108 selected profile, NVRAM, device-manager, RTC,
registry, preference and debugger-log groups pass ASan/UBSan and a separate
ThreadSanitizer build; all 831 translation units are instrumented in each build.
Complete simulator assembly, Atari/BASIC boot, additional devices and the complete
native application UI remain unfinished.

The device-indicator portion of Windows `uirender.cpp` now uses the shared
`Altirra/source/uistatus.cpp` model. The same model implements the full device
indicator interface for native AppKit views. It retains all fifteen drive
counters and LED readouts, motor/error colors and blinking, frame-based activity
holds, H:/PCLink/IDE activity, flash/cartridge indicators, cassette position and
tail display, recording position, priority messages and bounded timed errors.
Wall-clock polling expires notifications without advancing machine-frame holds.
Recording pause retains raw byte counts, cassette mode/length changes refresh
text at an unchanged position, and invalid indices/non-finite times are bounded.
Error source IDs now start from initialized state.

`ATUIStatusWindowMac` provides an actual AppKit window or embedded child with
selectable native text controls, scrolling/resizing, original seven-segment LED
patterns, Unicode messages and a wall-clock refresh timer. It survives native
view notifications that close the window and clock callbacks that release its
last external owner; closing invalidates timers and parent closure tears down
children. Thirty new groups comprise 24 portable model/real-disk-interface
contracts and six native lifecycle, text, timing, embedding and rendered-segment
checks. A native bitmap capture was also inspected. The renderer interface is
shared; audio displays/scopes, watches, input/pad and overlay customization still
need their native presentation, and the complete native renderer/application
factory has not been assembled. Their existing Windows implementations remain.

All 2288 native groups pass. All 55 selected indicator, AppKit, disk-interface,
console and callback groups pass ASan/UBSan and a separate ThreadSanitizer build,
with all 835 translation units instrumented in each build. Complete simulator
assembly, Atari/BASIC boot, remaining devices and the complete native application
UI remain unfinished.

Audio presentation is now shared in `Altirra/source/uiaudio.cpp`. Windows
`uirender.cpp` delegates POKEY divisors, clock/link/high-pass and distortion
labels, bounded per-channel waveform snapshots, SlightSID pitch/duty/envelope
and filter metadata, output-device status text, and oscilloscope capture to
these models. The scope retains the original eleven timebases and power-of-two
averaging, and waits for both complete stereo buffers before consuming either.
Rate changes discard captures from the previous timebase; rebinding and closure
release old requests. Aliasing one monitor into both channels is supported.

`ATUIAudioWindowMac` provides an AppKit window or embedded child with selectable
text, native level indicators, POKEY waveform views, SlightSID details, output
status and a stereo scope over a shared grid with native timebase buttons.
Bind the real monitor publication callback to `SetAudioMonitor`; monitor/SID
objects must outlive attachment. `Update` captures at machine-frame boundaries.
`Refresh`, native drawing and resize only use owned snapshots, so UI events do
not consume partial audio buffers. Closing releases scope buffers, reopening
retains view preferences, and parent closure tears down child views safely.

Twenty-seven portable groups cover these calculations, readiness/bounds and
buffer lifecycle, including actual production POKEY and SlightSID integration.
Seven native groups check controls, copied status values, cached redraws, rendered
waveform pixels, stereo capture, timebase button actions, closure/reopening,
monitor shutdown, child embedding and closure during native text notifications.
Watches, input/pad and overlay customization still need native presentation;
the complete renderer/application factory and actual Atari/BASIC boot remain
unfinished.

All 2322 native groups pass. All 58 selected presentation, native AppKit,
audio-monitor, SlightSID and POKEY hardware groups pass ASan/UBSan and a separate
ThreadSanitizer build, with all 839 translation units instrumented in each build.

The complete original machine implementation, `Altirra/source/simulator.cpp`,
is now shared, with SDK-neutral simulator/debugger/joystick/media interfaces.
`Init(ATSimulatorHostServices)` accepts the actual presentation factory and
optional debugger/native-host-trace services. Windows' existing zero-argument
entry point binds its real application services in `simulatoradapter.cpp`.
Native host tracing requires a supplied backend; an absent backend reports an
error before replacing an active emulated-machine trace. The native application
presentation factory and host tracing backend remain to be implemented.

The original SIO, CIO, program-loader, CPU-verifier, disk-interface and rewind
adapters now bind the real shared machine on both platforms. Sector breakpoints
target their owning simulator instead of the Windows global instance. Newly
allocated machines initialize their scalar/array members, including all three
kernel/cartridge symbol IDs. The port manager now disconnects while its PIA and
light-pen owners are still alive, fixing a shutdown use-after-free found by ASan.

Seventeen portable integration groups use the real bundled Altirra OS/ATBasic,
CPU and buses to check NTSC/PAL startup to the BASIC banner and `Ready`, a typed
`PRINT 2+2` calculation through POKEY keyboard IRQs, pause/resume, power-on delay,
RAM/ROM writes, complete snapshot restoration, isolated disk breakpoints,
XEX loading/execution and BASIC-overlap detection, CPU tracing/verifier binding,
dual POKEY monitor rebinding and actual rewind capture/restoration. The
presentation observer is a test-only boundary, never the application's renderer.
Tests initialize the real native audio backend with muted output.

`Altirra_SimulatorMacBootFrame` boots the complete machine into an AppKit video
view, checks the real framebuffer and captured firmware text/background pixels,
and continues live CPU-driven frames. A captured native BASIC screen was also
visually inspected. These are full machine integration tests; assembling the
complete native application and the rest of its UI/features remains unfinished.

All 2340 native groups pass. All 58 selected full-machine, native boot-frame and
rewind lifecycle groups pass ASan/UBSan and a separate ThreadSanitizer build,
with all 848 translation units instrumented in each build.

The standalone AppKit application now uses a production presentation factory and
controller, without linking any test objects. Native menus operate the real
machine, media loader and snapshot service; native text input feeds POKEY.
Closing during a frame defers machine shutdown until the operation completes.
Reopening creates a fresh machine, respecting the original core's initialization
lifecycle. Snapshot loading installs the real shared deserializer and preserves
the restored state instead of performing another cold reset.

The keyboard character/scancode table and key names are shared with Windows,
as are watch, held-input, FPS and trace-size formatting. Native watch labels,
held console keys, pause/trace/FPS displays, device status, audio monitor and
layout controls implement the real presentation interface. The monochrome
palette setting is production code on both platforms, with immediate updates
to every live GTIA instance; the former test-only definition has been removed.

All 2356 native groups pass, including eight new shared keyboard/presentation/
palette checks and eight native renderer/application checks. The build compiles
857 translation units. The relocated packaged app independently passes a real
BASIC calculation through AppKit input and verifies all 129 packaged resources;
its captured native frame shows the command, answer and following prompt.
This establishes a usable native application foundation. The broader frontend,
debugger, input/configuration UI and other platform features remain in progress.

The saved-state thumbnail path also exposed two older PNG deflate issues under
UBSan: unaligned integer loads and pointers formed before the sliding history
buffer. Reads now use the shared unaligned accessors and buffer-relative indices.
The encoder test checks every decoded pixel, PNG checksums and Adler-32 for both
compression modes, including an image exceeding the 64KiB history buffer. All
37 selected application, full-machine, native input, palette and PNG groups pass
ASan/UBSan and a separate ThreadSanitizer build; all 857 units are instrumented
in each build. Both instrumented standalone apps also passed their real AppKit
BASIC calculation checks.

The complete original debugger expression engine, `Altirra/source/debuggerexp.cpp`,
and its evaluation/parse interfaces are now shared. This includes constants,
symbols, banked/address-space syntax, CPU registers, debug memory reads, ANTIC
and MMU state, breakpoint access variables, clock/tape callbacks, immediate
expressions, conditional nodes, cloning, inversion and breakpoint-condition
extraction. No replacement parser or reduced debugger language is used.

Twenty portable groups cover these contracts, including the real 6502 memory
bus and a booted full-machine context. They also check parsed/textual round trips,
independent cloned trees, invalid input, unavailable host state, and constant
folding versus runtime 32-bit arithmetic. Repairs include explicit two's-complement
wrap, the minimum-integer modulo edge, safe address increments, Windows-width
bare-address parsing on LP64, returned Z80 stack addresses, address metadata,
operator associativity, ternary inversion ownership and boolean normalization
when optimizing double negations. Empty evaluation contexts initialize safely.

All 2376 native groups pass. All 20 new expression groups pass ASan/UBSan and a
separate ThreadSanitizer build, with all 859 units instrumented in each. This is
the expression-engine dependency of the debugger; the complete debugger host,
command interface and its native AppKit panels remain to be ported.

The complete original interactive assembler, `Altirra/source/assembler.cpp`,
is now shared. Explicit symbol-definition, symbol-resolution and memory-write
services connect native hosts to the same implementation; the existing Windows
debugger entry point binds its original services. All 6502, 65C02 and 65C816
instruction tables, width directives, expression parsing and pseudo-instructions
are retained. Invalid lines leave the assembly address, widths and labels intact;
command callbacks are protected against reentry and release during output.

Twenty-four portable groups check golden encodings, branch ranges, expression
arithmetic, labels, invalid input and command lifecycle. Generated instructions
also run on the real CPU and a booted full-machine context. These tests exposed
and repair SUB emitting ADC, overflow-condition pseudo-branches, one-character
symbol scanning, arithmetic associativity, wide decrement borrow propagation
and inconsistent indexed postincrements. All six wide increment/decrement
pseudo-instructions are executed over carry, borrow and wrap boundaries.

All 2400 native groups pass. All 24 assembler groups pass ASan/UBSan and a
separate ThreadSanitizer build, with all 861 units instrumented in each. The
complete debugger host, command interface and native AppKit panels remain
unfinished; CS8900A and DragonCart are the next lower-level dependencies.

The complete original `cs8900a.cpp` and its interface are now shared. Twenty
portable groups cover register defaults and writable masks, packet-page aliases,
non-destructive debug reads, 8-bit auto-increment, destination filtering,
broadcast/unicast reception, padding, odd lengths, ring-buffer wrap, event/skip
semantics, transmit framing, reset and endpoint lifecycle. An integration test
sends through two real CS8900A instances and the production `ATEthernetBus`,
including its queued clock event. The macOS link now includes the existing
shared Ethernet bus and Ethernet/IP/TCP frame decoders.

Regression tests repair wrong reset register IDs, the missing RxEvent ID,
the auto-increment flag in debug reads and incorrect per-byte pointer advances.
Register expectations were checked against the
[Cirrus Logic DS271F5 datasheet](https://www.mouser.com/datasheet/2/76/cs8900a_f5-1160167.pdf).
Receive bounds account for both the packet-page window and synthesized padding
before reserving ring-buffer space. Oversized transmit requests report a bid
error before data can wrap through the transmit page. Reinitialization and
destruction unregister endpoints; a detached endpoint cannot transmit to a
previous host. The original source/destination receive-page layout and minimum
frame padding are retained. The original model's incomplete RxCTL error/hash
filtering and detailed MAC timing remain limitations of the hardware emulation.

All 2420 native groups pass. All 20 CS8900A groups pass ASan/UBSan and a separate
ThreadSanitizer build, with all 863 units instrumented in each. DragonCart is
the next lower-level dependency of the complete debugger host.

The complete original `dragoncart.cpp` and interface are now shared, including
the device factory, memory mapping, settings, HostOnly/NAT gateway, native socket
bridge, VXLAN tunnel, diagnostics and PCAP capture. Its original slow-scheduler
clock is extracted into shared `ethernetclock.cpp` for direct portable tests.
Windows and macOS compile the same device, clock and Ethernet/IP/UDP/TCP stack.

Ten clock groups exercise units, ordering, root/interior cancellation, reused
event IDs, immediate/past deadlines, counter wrap, long deadlines, callback
rearming and shutdown/reinitialization. Repairs restore heap order in both
directions when removing an interior event, keep future deadlines from firing
early, respect the underlying scheduler's maximum request size and clear queued
callbacks during shutdown. Expired and immediate deadlines run on the next tick.

Twenty-one DragonCart groups use the real memory manager, scheduler, device
manager and native socket backends. They check settings and port validation,
mapped versus pass-through accesses, debug reads, reset/removal/reconfiguration,
diagnostics with and without a gateway, PCAP headers/frames/timestamps, trace
replacement, failed opens and cancellation on reset. Network integration checks
HostOnly/NAT ARP replies, bidirectional VXLAN over localhost UDP, and UDP data
from the emulated CS8900A through the complete NAT stack to a real localhost
socket and back, including decoded IP/UDP headers and payload. The booted
full-machine test runs real CPU instructions that read the mapped CS8900A ID.
Diagnostics now handle disabled gateways, and out-of-range tunnel ports retain
their default values instead of wrapping to unintended ports.

All 2451 native groups pass. All 31 new groups pass ASan/UBSan and a separate
ThreadSanitizer build, with all 867 units instrumented in each. The complete
debugger host and native AppKit command/disassembly/source panels are next;
the broader native device/configuration frontend remains unfinished.

The complete original `debugger.cpp` and CPU/breakpoint adapter are now shared.
The full command registry, parser, aliases, expression evaluation, interactive
assembler, symbols, source mapping, watches, targets, breakpoint conditions and
execution/stepping logic remain in the original engine. Explicit host services
bind the machine, native console and source/disassembly activation. Windows
retains its singleton API through a thin adapter using the existing real UI.
Owned sessions isolate machines and restore nested command contexts and output;
command/tick calls pin their session and defer detach until they return. Shutdown
unregisters simulator callbacks before releasing breakpoint/device connections.

Thirty-four portable debugger groups boot the real OS/BASIC and check command
effects, queueing, assembly, PC/access/conditional/one-shot breakpoints, the
current-PC skip rule, step into/over/out, cycle runs, source navigation and its
rejected-file rule, cancellation, client updates, independent machines, nested
commands, returned evaluation contexts, output routing and callback lifetimes.
A separate poisoned-storage CPU regression fixes uninitialized extension/bank
registers in dynamically created 6502 machines; those values had affected
debugger expressions and bank-qualified breakpoint matching.

All 2486 native groups pass. All 38 debugger/CPU-state groups pass ASan/UBSan
and a separate ThreadSanitizer build, with all 870 units instrumented in each.
The native AppKit debugger panels and application integration are the next step;
the broader native device/configuration frontend remains unfinished.

A native AppKit debugger is now connected to the application. Choose
**Debug > Open Debugger / Break** (Command-D) to stop the actual machine and
open its console. The complete original command interpreter is available;
`.help` lists commands, including the interactive assembler. Native controls
continue, break, step into/over/out and toggle a breakpoint at the frame PC.
The source tab selects source-line stepping; other tabs use instruction stepping.
Command history uses the Up/Down keys, Escape breaks, and Command-period cancels
long console output. Closing the debugger hides it while preserving its session.

Native panels display target-specific registers, the complete shared
disassembler, non-destructive memory reads, breakpoint groups and conditions,
watches and the shared call-stack walker. Target selection uses the real debug
target list. The memory view preserves address-space tags when offsets wrap.
Source navigation resolves canonicalized Windows separators to native absolute
or module-relative paths, supports UTF-8 filenames and highlights the resolved
zero-based line. A locate panel can associate a missing source file with its
native path. Canceling uses the original engine's ignored-file rule; reload
the symbol module to retry. Watch values are evaluated for the selected target;
other target rows retain their expressions and identify the target to select.

Application operations keep the machine alive across synchronous debugger/UI
callbacks, including release or closure during console edits and state refresh.
The debugger unregisters and detaches before simulator shutdown. Hidden windows
buffer bounded console output without updating AppKit text storage or panels.
The existing diagnostic console remains a separate output window.

Sixteen native debugger groups use real AppKit fields/buttons and a booted
OS/BASIC machine. They check command effects, assembly/prompts/history,
breakpoint activation, instruction/source stepping, memory/watches, UTF-8
absolute/relative sources, hide/reopen behavior, independent machines, hidden
output and reentrant application destruction/release. A portable target-removal
regression and native selector test add/remove two real Indus GT Z80 drives,
preserve sparse target indices and restore the main CPU frame after removal.
All 2503 native groups pass; all 56 complete-debugger/application groups also
pass ASan/UBSan and a separate ThreadSanitizer build with all 872 units
instrumented. The relocated standalone
application smoke test now checks BASIC `PRINT 2+2`, a real breakpoint and a
subsequent instruction step; normal and both sanitizer bundles pass it.
The device catalog/configuration frontend, profile binding and native profiling
trace host remain unfinished.

The complete original SDrive and SIO2SD sources/interfaces are now shared and
linked on macOS. Twenty-three portable groups exercise their actual SIO manager,
POKEY transport and production raw disk image backend. They cover addressing,
sector selection/read/write, storage bounds, missing/read-only media, short
accelerated requests, checksum rejection, aborted transfers, reset, media
replacement, interface removal/reinitialization, high-speed phase/rate changes,
SIO2SD mapping/directory/status replies and unsupported commands. Two booted
full-machine tests run 6502 code that calls the real Atari OS SIOV procedure
with the SIO patch disabled: SDrive writes/reads a complete sector, while SIO2SD
returns its firmware byte through the real wire protocol.

Repairs copy received SDrive write data into its sector buffer, send exactly
one payload on successful reads and send none on errors. Invalid accelerated
mode/length combinations are bypassed; malformed receive completion cannot
change the LBA or storage. SIO2SD cold reset now initializes its high-speed
recognition window consistently with its configured 26-cycle response rate.
The original SDrive silent speed-change command and the original SIO2SD canned
filesystem/mapping responses are retained; this port does not add the missing
SIO2SD directory/file storage implementation.

All 2526 native groups pass. All 23 SD groups pass ASan/UBSan and a separate
ThreadSanitizer build with all 875 units instrumented. The complete device
catalog and native configuration/profile frontend remain unfinished.

The full Warp+ OS device is now shared and linked. Fourteen portable groups
cover all 32 ROM banks, firmware validation/reload/missing files, persistent
selection, Select-button menu override, serial read/write/keep-current commands,
bad framing, short pulses, reset and removal/reinitialization. A full-machine
test has a 6502 program transmit through real PORTB using real ANTIC WSYNC
timing, verifies the resulting ROM switch and CPU reset, then restores the
original OS on device removal. Missing firmware now clears stale ROM data;
out-of-range persisted integers are rejected before byte conversion. Input
edges during start-bit validation no longer shift using a stale timestamp.

The original 65802 core and 65816 decoder are linked as prerequisites for
Veronica. Eight CPU groups check cycle counts, native register widths,
direct-page access, stack boundaries, BRK vectors, PC wrap, lazy instruction
history and breakpoint cycle budgets. Execution-state changes now preserve
the requested native stack high byte and refresh decoding when E changes,
including an E-only change with unchanged M/X flags.

The complete native suite passed all 2548 groups. All 22 Warp+ OS/65802 groups
pass natively, under ASan/UBSan and under ThreadSanitizer, with all 878 units
instrumented in each sanitizer build.

The complete original Veronica implementation and its debugger interfaces are
shared and linked on macOS. Eighteen portable groups cover all four main-CPU
RAM banks, both coprocessor window positions, cartridge gating, mirrored
registers and semaphores, reset, memory bounds, history/timestamps, breakpoints,
instruction/subroutine stepping, cancellation and reinitialization. A booted
full-machine test has the real 6502 and 65802 exchange a value through the
semaphore and shared RAM. A complete-debugger session stops the Veronica CPU,
edits its register, steps the store, checks that memory edits affect only that
target and restores the main target when Veronica is removed. Cold reset now
initializes all control-register mirrors consistently with the reset state.

The full temporary block-write filter is linked too, with its public header
in the shared include tree. Eight portable groups check read-through and
overlay writes, multiple 64-sector groups, clear/reuse, snapshot replacement,
skip-storage behavior, and preservation of a real read-only raw disk file.
Snapshot tests use the actual ZIP package and sector payload, including an
empty overlay and rejection of a truncated sector. Restore now replaces the
overlay instead of retaining later writes; clear resets its slot cursor, and
block groups are allocated once per 64 new sectors.

All 2574 native groups pass. All 26 Veronica/write-filter groups pass ASan/UBSan
and ThreadSanitizer with all 881 units instrumented. The device catalog,
native device configuration/profile frontend and remaining device backends
still need work.

The original SIO real-time clock and joystick-port dongle are now linked.
Ten clock groups exercise APETime, AspeQt and SIO2USB binary/BCD date formats,
strict command matching, checksum rejection, removal/reinitialization and
real POKEY wire transfers. A booted-machine 6502 test calls the actual OS SIOV
for all three protocols with SIO acceleration disabled. Date comparisons
bracket the native local wall clock, allowing second/day/year rollovers.
The shared guest-SIO helper now takes AUX bytes and also serves the SDrive
and SIO2SD full-machine regressions.

Seven dongle groups cover response-table parsing, all selector indices, four
controller ports, removal, live settings/rebinding and a booted 6502 reading
PORTA before/after device removal. Missing mapping settings now immediately
release the previously driven input lines. Tests account for the hardware
difference between PORTA pin reads and PORTB output-latch reads.

The full native suite passes 2591 groups. All 58 clock/dongle/SD/Veronica
contracts pass natively, under ASan/UBSan and under ThreadSanitizer with all
883 units instrumented. Large Veronica test fixtures reside on the heap to
fit Windows thread stacks. The fixture change is also confirmed by Windows
and macOS CI.

The original serial loopback and serial splitter are now linked. Seven
portable groups use the real async dispatcher and device-manager buses to
check deferred/coalesced notification, latest-byte buffering, baud/framing
thresholds, reset/flush, callback cancellation, reinitialization, input routing,
output bytes before automatic draining, and detach cleanup. A booted full
simulator exercises its own dispatcher and verifies child devices continue
working after the splitter is removed.

The original parallel-to-serial adapter and native file writer are linked too,
with the writer's public header in the shared include tree. Six groups use
real temporary files for binary output, append/reset, chunked ATASCII/CRLF
translation, serial output, failed-path diagnostics and recovery, adapter
attachment/detachment, and text-session boundaries. Switching file, toggling
text/binary mode or closing a session now clears pending LF suppression;
ordinary writes and cold reset retain CR/LF coalescing within the same stream.

All 2604 native groups pass. All 13 serial/parallel/file groups pass natively,
under ASan/UBSan and under ThreadSanitizer, with all 885 units instrumented.
The complete device catalog and its native configuration/profile UI remain
unfinished.

The original SIO type 3/type 4 poll and high-speed diagnostic devices are
linked. Nine portable groups use the real SIO manager, POKEY and schedulers
for discovery counts, poll reset, handler data and zero padding, NAK bounds,
name-specific polls, shutdown/reinitialization and external-clock transfers.
High-speed cases compare the checksum of actual received bytes for wrapped
sector addresses and GET lengths of 259, 1024 and 65535 bytes, then issue
another command on the same connection. Abort tests verify cancellation of
the raw sender and clock. A booted OS test executes CIO OPEN/GET/CLOSE on the
original T: handler loaded over SIO, exercising type 3 startup loading and
type 4 provisional OPEN followed by real HNDLOD/DVSTAT relocation.

Poll shutdown now releases its SIO interface. High-speed checksums accumulate
the byte values actually emitted, and asynchronous raw completion re-enters
the SIO queue so the interface accepts the next command. All 2613 native
groups pass; all nine diagnostic-SIO groups pass ASan/UBSan and ThreadSanitizer
with all 886 units instrumented.

The original Corvus disk interface is now linked with its public header in the
shared include tree. Eight portable groups use actual raw disk images, the
device manager, child bus and PIA to cover geometry/status, 128/256/512-byte
sector reads/writes and aliases, adjacent-sector preservation, capacity bounds,
read-only failures, missing media, command timeouts, firmware preparation and
read/write/verify, reset, and live port selection. A booted-machine 6502 program
transfers all 129 parameter bytes through the real PORTA clock/nibble protocol.

Read activity now reports the physical sector actually accessed. Initial and
rebound PIA output samples use the selected port's normalized bit positions,
preventing a false clock edge when the alternative port starts with clock low.
Ambiguous-command logging compares the previous output sample. All 2621 native
groups pass; all eight Corvus groups pass ASan/UBSan and ThreadSanitizer with all
887 units instrumented. Windows CI for the preceding SIO checkpoint passed;
its macOS job never acquired a hosted runner and reported capacity constraints.

The original SIO EXE Loader is now linked with its five assembled firmware
variants. Seven portable groups exercise status and boot sectors, checksums,
segment descriptors and retry sequencing, complete 4096-byte transfers and
chunk tails, BASIC-disable preload code/INITAD, explicit RUNAD/INITAD, EOF,
truncated/invalid/empty files and shutdown. Two full-machine boots execute
generated XEX programs through the actual boot firmware with the SIO patch
disabled. One program omits RUNAD; the other executes its INITAD routine and
runs from RAM at $A000 after the firmware disables BASIC ROM.

Synthesized RUNAD now uses the newly parsed segment/data vectors rather than
the already cleared member vectors, restoring startup for executables without
an explicit entry point. All 2628 native groups pass; all seven EXE Loader
groups pass ASan/UBSan and ThreadSanitizer with all 888 units instrumented.

The original networked serial device is now linked. Five portable groups use
real native sockets, async dispatchers, timers and device managers with owned
localhost peers. They cover listen/connect modes, binary transfers in both
directions, baud filtering/framing and clamps, invalid ports, flush/reset,
shutdown/reinit with a new connection, and removal with pending socket work.
TCP tests retry real reads across fragmented deliveries and wait for the
asynchronous listener to start rather than assuming binding is immediate.

All three NetSerial sockets now cancel their event callbacks before close and
release. This prevents queued events from calling a removed device or using a
destroyed dispatcher. Native application controllers share ownership of the
process-wide socket/lookup workers: services start before simulator init and
stop after the final simulator shuts down. A real AppKit test closes one of
two controllers, connects NetSerial on the surviving machine, transfers bytes
both ways, closes the last controller, and restarts the services on reopen.

All 2634 native groups pass. The 27 NetSerial/application/debugger groups pass
ASan/UBSan and ThreadSanitizer with all 889 units instrumented; the five socket
groups were also rechecked after improving the asynchronous-listen wait.
The standalone app smoke test passes outside the source tree with 129 packaged
resources, BASIC text input/PRINT, and native debugger breakpoint/single-step.

The original video generator and ComputerEyes acquisition device are now linked.
Seven portable groups exercise their real factories, image samples and bounds,
brightness settings, the video-input child bus and dynamic PIA inputs, live
threshold changes, attach/detach/recreate, and a 6502 program reading PA6 before
and after source/device removal. An independent production scheduler/PIA fixture
checks stretched vertical/horizontal sync pulses, black and white image samples,
the 50-to-370-frame acquisition window, and reset after a scan starts at a
nonzero frame.

ComputerEyes reset now reads the existing PIA outputs and rebases scan start
along with its video clock. This fixes differing behavior when added before or
after configuring identical pins, and prevents scan-time underflow after reset.
All seven video groups pass natively, with ASan/UBSan, and with ThreadSanitizer;
all 890 units are instrumented in sanitizer builds. Full macOS CI then passed
all 2641 groups plus standalone app smoke, with 883 objects reused and seven
compiled. Windows x64 CI passed its automatic tests and Release build too.

The original SuperSALT test assembly is linked with ten portable groups. They
exercise real controller/PIA wiring, all ADC channels on 800 and XL hardware
traits, motor/trigger and pot inputs, SIO interrupt/proceed release on removal,
all sixteen serial-generator selections, asynchronous and synchronous loopback,
and a full-machine 6502 GPIO read before/after removal. Audio tests run the real
output mixer with a tap, checking baud-clock, POKEY-clock and combined input,
motor gating with filter decay, and clock changes after shutdown/reinit.

Shutdown now disables the audio input while its scheduler and SIO services are
attached, releasing the clock-notification state before removal. Reinitializing
the device consequently restores clock notifications and follows later POKEY
rate changes. All ten groups pass natively, with ASan/UBSan and ThreadSanitizer,
with all 891 translation units instrumented. Full regression is delegated to CI.

The original library disk-drive factory is now linked. Thirteen portable groups
use generated ATR images, the actual SIO manager/POKEY and booted machines running
OS SIOV. They cover readonly settings, 128/256-byte sectors and 128-byte boot
sectors, put/write/read and flush persistence, bounds, empty/default/writable
drives, empty-path unmount, PERCOM round trips/status, short accelerated writes,
short PERCOM packets, bad checksums and a media change during a pending write.
Rejected transfers are checked against the live sector or PERCOM data afterward.

Empty images now behave as unmounted media. Write completion validates the
checksum, current media, address and exact sector length before modifying data.
PERCOM writes receive the block before reporting completion and dispatch the
queued receive ID to its handler. All thirteen groups pass natively and under
ASan/UBSan and ThreadSanitizer, with all 892 units instrumented. Full regression
and application packaging are delegated to CI.

Full Windows x64 CI subsequently passed all 2612 portable groups and its Release
build. macOS CI passed all 2664 groups and the standalone app smoke test, reusing
886 objects and compiling six. The NetSerial notification contract ran eight
times; its earlier intermittent Windows timeout did not recur in this run.

The original virtual FAT16/FAT32 disk implementation is now shared and linked.
Twelve portable groups use actual host directories and the public block-device
interfaces to validate MBR/BPB identifiers, FAT mirrors, backup boot records,
free-cluster accounting, file chains and content, UTF-16 long names, readonly
and sector bounds, empty files, dynamic rescans, lifecycle, oversized-file
rejection and fixed-root capacity with short and long names.

Repairs handle empty FAT16 directories and final extent bounds, skip repeated
cluster boundaries from zero-byte files, use the FAT16 volume-ID offset, count
free data clusters correctly, prevent LBA wrap, preserve 64-bit host sizes until
the FAT size check, and stop allocating files when the FAT16 root fills.
All twelve groups pass natively, with ASan/UBSan and with ThreadSanitizer; all
894 translation units are instrumented in sanitizer builds. The native binary
contains 104 of the original 113 device factories. The complete device catalog,
configuration/profile UI and remaining native host backends still need work.

The original CSS Multiplexer device is now shared and linked. Five portable
groups cover factory settings, the mapped VIA and cartridge passthrough,
guest 6502 register accesses, connection framing, and removal while an event
is pending. Shutdown now clears callbacks before closing its sockets; the
pending-event test previously exposed a use-after-free through the real
device manager. The five groups pass natively, with ASan/UBSan and with
ThreadSanitizer. Full guest SIO transfers through the Multiplexer still need
separate validation.

The original XEP80 video device is now shared and linked, including its
original font data. Four portable groups cover factory settings, the 80-column
text and 560×250 pixel display, characters and reset commands sent over the
real PIA timing path, rendered pixel changes, and routing through joystick
port 4. The factory now applies its initial settings, and missing or invalid
port values retain the current port. All four groups pass in the native build.

The Atari800 execution trace importer is now shared with Windows. Three
portable groups check instruction and register decoding in the Atari800WinPlus
and Atari800 5.x text formats, plus skipping invalid lines. All three groups
pass in the native build.

The editable compatibility database and its shared marker definitions are now
available on macOS. Four portable groups cover marker equality, title-table
editing, JSON save/load of short and full-width identifiers, and lookup in the
compiled database. A save/load test exposed and fixed byte-order conversion
for short identifiers. All four groups pass in the native build.

SIDE3 and SIDE3.1 now use the original shared cartridge implementation on
macOS. Eighteen portable groups exercise settings, register banks, 2/8 MB RAM,
write protection, the CCTL aperture, flash banking, memory and SD DMA, single
and multiple SD sector transfers, RTC profile storage, snapshots during DMA,
6502 accesses, and registration in the complete machine. These tests exposed
and fixed a missing SD CRC byte and an early stop before the final SD sector.

Its MCP7951X RTC is also linked. Six portable groups cover SPI SRAM, EEPROM,
ID memory, status, persistent state, and clock fields. The original SPI state
machine needed fixes for EEPROM writes, status reporting, and ID memory
reads/writes; the protocol tests refer to the Microchip DS20002300 data sheet.
All 24 new groups pass in the native build. Native device configuration UI
for SIDE3 remains to be connected.

The Windows listening-socket worker now schedules an update after replenishing
an accept, including when another connection was accepted immediately. A
portable regression queues two connected local peers before installing the
application callback and requires both accept notifications. The original
Windows code failed this regression while macOS passed. NetSerial connection
and transfer coverage now runs 32 cycles, with an opt-in `NETSERIAL` log whose
captured events are printed when that test fails. All seven related groups
pass locally on macOS.

MidiMate now uses shared SIO hardware and MIDI message decoding, with native
Windows MIDI mapper and macOS AVFAudio output adapters. Thirteen new groups
cover message lengths, running status, interleaved realtime messages, baud
limits, reset, serial bus attachment, transmission and reception through the
real POKEY, and removal during a pending read. Two of these groups render the
system MIDI synthesizer to memory and verify sound generation and reset silence
without an audio device. All thirteen groups pass locally. The port also fixes
realtime status forwarding, quarter-frame message length, SysEx termination,
and the child notification left attached at shutdown. SysEx payloads are
currently ignored. Connecting MidiMate in the native device configuration UI
is still pending.

The physical IDE block device and hard-disk factory are now shared. Native
capacity adapters use Windows disk-length queries and macOS disk block count
and block size queries; I/O uses the existing native file implementation and
always opens physical devices read-only. Nine new portable groups cover path
classification, byte/sector capacity, multi-chunk reads, immutable contents,
range errors, short reads, offsets beyond 4 GB, reopen/failure cleanup, and
RAW/VHD/physical factory selection. All nine pass locally using temporary
files, including a sparse large-offset fixture. Real physical media and the
native device configuration UI still require separate validation. The shared
reader now rejects out-of-range and short reads instead of returning stale
buffer contents, and capacity is based on byte length rather than CHS geometry.

The B: browser device now shares its CIO parsing and request cooldown between
Windows and macOS. Windows retains its existing allow/deny dialog; macOS uses
a native AppKit alert showing the requested host and full address before the
default browser is opened. Eight portable groups cover CIO registration and
status, fragmented and multiple lines, supported schemes, invalid characters,
long-line recovery, open/close state, cooldown escalation, and timer wraparound.
Four native groups inspect the alert, exercise modal denial without opening
a browser, and check device toggling and requests in the application. All twelve
groups pass locally. The port fixes recovery after a full
URL buffer and reports zero bytes consumed while a request is delayed. The
native `Devices > Browser (B:)` menu toggles the device, with its setting retained between
application launches. The standalone smoke test exercises the menu and opens
and closes B: from guest BASIC before checking the BASIC result and debugger.

The Custom device's communication helper is now shared as
`customdevicenetwork.cpp`, using the native socket implementations on each OS.
Eleven portable groups cover connection setup/failure, restore handshakes, partial
transfers, one-shot notifications, reconnect, callback detachment, and shutdown
while connection/read/write operations wait, including shutdown from the
receiver's own notification. Two groups exercise real localhost
connections, including a 32 KB round trip and reconnect after a graceful close.
The first seven tests exposed three issues in the original implementation:
an old connection retained its callback, a missing socket never completed the
first-connection wait, and a failed connection was reported as successful.
All eleven groups pass normally and with ThreadSanitizer instrumentation of the
helper and its tests. Shutdown also wakes all waiting operations, and a graceful
remote close now permits reconnect.

The Custom device implementation and VM bindings are now shared as
`customdevice.cpp` and `customdevicevmtypes.cpp`, together with the PNG decoder.
The ATVM compiler/runtime and audio format selector are also included in the
native build. Console access, VBLANK callbacks, and queued UI commands use the
device's own simulator, so separate emulator instances remain independent.
Detaching or reloading a device cancels its suspended calls and queued commands
before the script objects are released. Windows retains its existing UI command
queue and command manager through simulator host callbacks.

The native `Devices > Add Custom Device…` file panel attaches an `.atdevice`
description and offers automatic reload and emulator UI commands, both off by
default. `Remove Custom Devices` detaches the attached descriptions. The macOS
command adapter supports pause, reset, BASIC, video standards, debugger and audio
monitor toggles, image open/boot, and state save/load. Opening an image preserves
the running/paused state and RAM; booting performs a cold reset. State loading
recognizes the ZIP container used by `.atstate2`. Quick state slots and the rest
of the Windows UI command catalog still need native implementations, as do
persistent device profiles and the complete device configuration UI.

Thirty-nine new functional groups cover compiler arithmetic/control flow and
host calls, segment/image/sound parameter operations, PNG RGB decoding, silent
PCM WAV detection, description settings and recovery, mapped RAM and scripted
registers, initialization/reset/VBLANK events, instance isolation, deferred and
cancelled UI commands, native device attachment, image open/boot, and state file
round trips. Each queued UI command owns its payload and cancellation state;
commands from separate VM threads, duplicate commands, selective cancellation,
and restarting a thread no longer overwrite or consume another request.
The work also corrects WAV/FLAC signature matching, readonly
rectangle copies, and the element count used for four-byte initialization
patterns. All 2801 native groups and the standalone app smoke test pass locally.
This brought the native test binary to 112 of the original 113 device factories,
before the PipeSerial port below. Complete Custom SIO, video, audio, and external server
integration still need end-to-end validation.

PipeSerial now shares its serial-device implementation in `pipeserial.cpp`.
Windows retains its byte-mode named pipe at `\\.\pipe\<name>`, while macOS uses
a local Unix stream socket at `$TMPDIR/<name>.sock` (or a user-specific name under
`/tmp` when TMPDIR is unset). Both hosts accept one connected client, use
256-byte RX/TX buffers, retain the original name and baud settings, and apply
the original five-percent baud tolerance. Disconnecting flushes the old client's
queues. The native backend stops its worker, cancels dispatcher notifications,
and removes only the socket it created. Failed startup reports its cause without
removing an existing endpoint. Windows now drains cancelled overlapped operations
before reusing them and resets completed events even when a ring buffer is full.

`Devices > Local Serial Port…` uses an AppKit form with name, baud rate and a
selectable socket path. It creates an emulated R-Verter on the Atari SIO bus and
attaches the local port to its serial bus, so the endpoint reaches the emulated
machine. Atari software must load an R-Verter R: handler. The form defaults to
`AltirraSerial` and 9600 baud; the shared device's existing default remains
31250 when no baud setting is supplied. Removing local ports or closing the app
cleans up its own port/adapter pairs and preserves other devices. A startup
failure rolls back the newly created pair and is shown as a native error.

Thirteen new functional groups cover settings and name checks, binary RX/TX,
baud/framing behavior, ring wrap and full RX capacity, read-ready notifications,
flush/reset, disconnect/reconnect, renaming, pending callbacks and removal from a
callback. A portable integration group sends bytes both ways through the real
R-Verter and its scheduler into a captured raw-SIO interface; it does not boot a
guest driver. Native application tests verify parent/child attachment, unrelated
device preservation, configuration validation and occupied-endpoint rollback.
All 2814 native groups and the standalone app smoke test pass locally. The
native binary now links all 113 original device factories. The complete device
catalog, persistent configuration/profile UI and remaining Windows UI still
need native implementations; factory coverage does not complete the full port.

`Devices > Configure Devices…` now opens an AppKit device tree with the shared
catalog of 113 factories and the original device descriptions. Windows uses
the same catalog while retaining its native widgets. The macOS window shows
child buses, settings summaries and device errors; its Add command filters the
catalog for the selected bus. Settings is enabled only for devices with a
native configuration form, and protected devices cannot be removed.

The shared device-configuration model supports adding, reconfiguring and
removing device subtrees, plus JSON import/export in the original manager
format. Import validates the complete document before replacing the current
tree and rolls back a failed construction. Appending a failed import preserves
the existing device instances. Internal and hidden devices remain protected.
The native window exports configuration files through a temporary sibling and
atomic rename; importing and exporting files is explicit. Automatically restoring
device profiles on application launch remains to be implemented.

The original generic forms for Black Box floppy drives, the 1020 plotter,
Multiplexer, printers, PipeSerial and still-image video sources now share their
field builders between Windows and macOS. AppKit renders their checkboxes,
numbers, text, file paths, choices and colors. Headless portable tests exercise
each builder's defaults, property bindings, conditional activation and field
metadata. Native dialog tests exercise commit, cancellation, Unicode, removal
of default-valued properties, numeric validation and controller-supplied initial
values. A callback-copy regression found while attaching the window also fixes
copying a const-rvalue `vdfunction` and moving lambdas that capture const callbacks.

Other device forms, automatic device profiles and remaining Windows UI commands
still need native implementations. The full macOS port remains in progress.

All 2837 native functional groups pass after this step, including the NetSerial
connection/transfer test's 32 cycles. A one-file rebuild reused 955 of 956 objects.
The standalone app smoke test also passes with all 129 packaged resources.

Windows builds without RTTI, so the headless form tests identify field types
explicitly and also compile with `-fno-rtti`. The Windows ProfileTest workflow
now saves successful compilation before running functional tests, preserving
those objects when a test fails. Both MSBuild steps stream their output while
retaining file logs for failure annotations. Changes to a widely included
header such as `function.h` still require broad recompilation: the first Windows
runner build after this header fix took 8 minutes 27 seconds, compared with
33 seconds for the preceding incremental build; cache restore took 9 seconds.

NetSerial, the 850 interface in basic and full emulation, and SoundBoard now
have shared configuration builders and native AppKit forms accessible from the
device tree. The 850 retains all three SIO modes and the original fifteen baud
codes for each of its four fully emulated ports. SoundBoard retains the original
version codes and base addresses, defaulting to version 1.2 and `$D2C0` even when
an imported setting has an unknown value. Dropdowns now support explicit defaults
on both platforms rather than relying on the first choice.

Windows and macOS numeric fields use the same decimal parser and enforce the
declared ranges. NetSerial accepts ports 1–65535 and rates 1–1000000 baud.
Windows generic configuration now validates the current edit text before commit,
keeps the form open after an error, and commits a draft property set only when
all fields succeed. Both renderers retain unrelated properties and remove only
bound properties that return to their defaults. Portable tests exercise the
actual form builders and shared numeric parser without RTTI.

Native tests exercise repeated correction of invalid values, commit/cancel,
850 port choices and SoundBoard defaults. A NetSerial integration test takes
settings from the native dialog, adds the device to an R-Verter through the
device window, and checks both directions against an owned localhost peer.
Incoming bytes travel through the production R-Verter, SIO manager and POKEY;
a short 6502 polling routine stores the received bytes in RAM. Outgoing bytes
enter R-Verter through its raw SIO receive callback. This does not load an Atari
R: handler. The test enters plain decimal strings because AppKit's programmatic
integer setter may insert locale-specific grouping separators.

All 2849 native functional groups pass after this step. The initial incremental
build reused 946 objects and compiled 18; a subsequent one-file change reused
963 of 964 objects. Additional device forms and automatic device profiles remain
unfinished, along with the remaining native Windows UI replacements.

ComputerEyes and the parallel file writer now use shared configuration builders
and native AppKit forms. ComputerEyes has an integer brightness slider with a
live -50 to +50 readout while retaining the stored 0 to 100 scale and default
50. Imported brightness settings follow the device's unsigned read and range
clamping. The file writer requires a nonempty output path, retains text
translation, and uses a native save panel with its own caption and remembered
directory. Both forms preserve unrelated settings and apply changes only on OK.

The generic form API now includes sliders and required text fields. Portable
contracts cover both builders and the shared required-text validator. Native
tests exercise the slider and its labels, commit/cancel, correction of an empty
path, and a real file writer added through the device tree. The latter writes
translated Atari text to a Unicode path and compares the resulting file bytes.
Windows uses its existing trackbar resource; its generic file picker now copies
the selected path into the form and uses the supplied picker caption.

All 2854 native functional groups pass after this step, including five new
configuration and validation groups. The initial incremental build reused 947
objects and compiled 21; correcting a Unicode expectation in one test reused
967 objects and compiled one. The test compares typed Unicode text rather than
the filesystem's decomposed representation. Further device forms, automatic
profiles, and remaining native Windows UI replacements are still unfinished.

Corvus, XEP80, the 815 drive, SIDE 3 and VBXE now have shared configuration
builders and native AppKit forms. Controller port, drive pair, hardware/core
version, activity LED, recovery, data inversion, register page and shared-memory
settings retain their original property names and defaults. Boolean choices use
native popup buttons while keeping boolean property values. Other settings in
the property set are retained and Cancel leaves the input unchanged.

Integer dropdowns can decode imported properties before selecting a displayed
choice. XEP80 preserves the original unsigned port clamping, SIDE 3 and VBXE
preserve their version thresholds, and 815 drive-pair IDs use the device's
existing `id & 6` mapping. The same decoding runs in Windows, AppKit and the
portable form contracts. The caption-and-text help setter also now forwards
to the help field correctly.

All 2864 native functional groups pass after this step, including five shared
form contracts and five native form/device integration groups. Native tests
verify an edited Corvus form canceled without committing, non-default XEP80
and 815 settings reaching their devices, SIDE 3 recovery and hardware options,
and the VBXE version threshold together with register-page/shared-memory
choices. The standalone app smoke test also passes. The initial incremental
build reused 950 objects and compiled 25; the final test correction reused 973
and compiled two. Further device forms and automatic profiles remain unfinished.

Quick save/load is now available in the native File menu and through the
`File.QuickSaveState` / `File.QuickLoadState` UI commands. The shortcuts are
Command-Shift-S and Command-Shift-L. A shared `ATQuickState` holds the simulator's
complete in-memory snapshot; Windows uses the same class. Restoring leaves the
current run/pause mode intact, permits repeated loads, and resynchronizes the
native application's scheduler target. Each application owns its slot and clears
it on close; the load menu item is disabled until a snapshot exists.

A failed capture retains the previous successful snapshot. As in Windows, an
in-flight disk operation with partial snapshot accuracy asks for confirmation;
canceling retains the old slot, and headless operation declines that capture.
Nested quick-state commands during the confirmation leave the machine unchanged.
Portable tests verify real RAM/register restoration, BASIC execution after load,
replacement/repeat loads, independent slots, failed capture and run/pause mode.
Native tests cover the application commands, lifecycle and the confirmation.

All 2874 native functional groups pass after this step. The incremental build
reused 959 objects and compiled 19. The standalone app smoke test now also checks
the quick-state menu's initial availability, capture and actual RAM restoration
before exercising BASIC and the debugger. Mouse/controller input and further
native frontend features remain unfinished.

Mouse input is now connected to the native application. The Input > Mouse menu
offers the core's mouse presets, including ST Mouse on ports 1/2, paddle, light
pen and light gun, and keeps the selected preset and automatic-capture setting
in application preferences. A left click captures mapped input by default;
Command-Shift-M captures explicitly, while Escape, Right Option or an unmapped
middle button releases it. Relative capture hides and disconnects the host
cursor, then restores it on release, focus loss, app deactivation or close.

The shared `ATMouseInput` router handles five buttons, fractional relative
motion, precise scrolling and normalized pad/virtual-stick positions. Native
light-pen coordinates use the actual presented image, crop, destination layout
and logical view dimensions. The passive video view and HUD labels let mouse
events reach the native host; watched values remain selectable and HUD
customization controls remain interactive.
Portable tests use the real input manager and controllers. Native tests cover
event metadata, capture and focus lifecycle, preset selection and beam mapping.
Physical joystick acquisition and the input-map editor remain unfinished.

All 2882 native functional groups pass after this step, including five shared
mouse-router contracts and three native mouse/application groups. The standalone
smoke test also selects and disables a mouse preset through the real menu.
The initial local incremental build reused 939 of 982 objects and compiled 43
in 14.2 seconds; the final HUD correction reused 978 and compiled four.

Physical controllers now use native IOHID and GameController discovery. The
shared joystick manager delivers six axes, 32 buttons and a POV hat per device
to the existing input manager, with up to 32 host input units. It handles
hot-plugging, stable connected-device slots, transient read failures and release
on disconnect. Windows and macOS share the original dead-zone, response-curve
and digital-direction calculations; Windows keeps its XInput and DirectInput
acquisition paths and their rounding behavior.

The Input > Controller menu enables presets independently, allowing two host
controllers to drive Atari ports 1 and 2 at the same time. Its Controller Setup
window provides live raw/processed axes and button/POV states, four dead-zone
controls, two response curves and defaults. Preview temporarily captures input;
Cancel restores the previous transforms and OK saves them in preferences.
Controller selection is retained while devices remain connected. Rescan and
Controller Status commands expose discovery without automatically opening alerts.
Preset selections and accepted transforms persist between application launches.

The Xbox preset also reaches START/SELECT/OPTION, Space and held Turbo in the
native application. Console switches combine keyboard and controller state, so
releasing F2 does not release START while it is still held on the controller.
Turbo uses bounded native execution slices and restores the preceding speed
mode when released. Removing a controller releases its own input without
releasing mouse/keyboard input or losing another controller's analog position.

The native source excludes GameController's synthetic HID devices and pairs
physical HID and GameController reports to avoid duplicate controllers. See
Apple's [game controller compatibility documentation](https://developer.apple.com/documentation/gamecontroller/understanding-game-controller-backward-compatibility).
Controllers exposed only by GameController retain an identifier during their
current connection; identical devices cannot be reliably distinguished across
reconnection or application relaunch. No physical controller was connected to
the development machine during verification. Native discovery/lifecycle tests
use the actual backend; routing tests inject host samples into the production
manager, application and emulated input hardware.

Native gamepad navigation of host dialogs, gamepad rewind bindings, the input-map
editor, additional device forms and automatic profiles remain unfinished.

All 2905 native functional groups pass after this step, including 11 new shared
joystick contracts and 12 native source, setup and application groups. The
standalone smoke test also opens and cancels Controller Setup through its menu
and verifies all 129 packaged resources outside the source tree. The final
test-only rebuild reused 990 objects and compiled one; the preceding application
change reused 988 and compiled three of the 991 translation units.

KMK/JZ IDE v1 and Covox now have shared configuration builders and native
AppKit forms available through Configure Devices. KMK/JZ IDE v1 exposes its PBI
device ID, from 0 to 7, with invalid imported IDs displayed as 0. SDX controls
belong to v2 and are not presented for v1. The v2 configuration form remains to
be ported.

Covox retains all six original address ranges, including the two different
sizes at `$D600`, and its mono/four-channel stereo choices. Imported settings
select the largest supported range at the requested base that fits the supplied
size, falling back to `$D600-D6FF` when none matches. A single address choice
writes both `base` and `size` into the normal transactional settings draft.
Windows and macOS use the same read/write mappings. Both forms preserve unrelated
settings, including properties not used by a particular hardware revision;
Cancel leaves the original settings intact.

All 2910 native functional groups pass after this step, including three shared
configuration contracts and two native form/device integration groups. The
standalone application smoke test also passes with all 129 packaged resources.
The incremental build reused 967 objects and compiled 28 of 995 translation
units after the shared dropdown interface changed.

IDE Plus 2.0 (KMK/JZ IDE v2), ATR8000 and all three Percom variants now have
shared configuration builders and native AppKit forms. IDE Plus retains the
C/D/Ds-S/E revisions, PBI device ID, SpartaDOS X boot switch, disk write
protection and NVRAM protection. Checkbox captions use the full native control
width, with Windows mnemonic markers removed from their displayed text.

ATR8000 exposes four drive-type selectors and the original serial signal
choices: RTS/DTR and CTS/DSR/CD/SRTS. Drive types remain unsigned integer
properties and signal selections remain strings, preserving the existing
configuration format. Invalid imported choices display the applicable defaults.

Percom RFD exposes the starting drive ID; imported IDs use the same three-bit
mask as the device. AT-88 retains its three FDC combinations, including the
single-density option, with each choice updating `use1795` and `ddcapable`
together. AT88-SPD offers its two FDC choices and preserves `ddcapable` as an
unrelated property. All variants retain four drive-type selectors, and Cancel
leaves the supplied settings intact.

Portable contracts cover the actual builders, defaults, normalization and typed
property writes. Native tests drive the AppKit controls and apply their results
to production devices, then read the settings back. These form tests do not boot
peripheral firmware. Remaining device dialogs, automatic profiles, the input-map
editor and further native frontend features still need implementation.

All 2922 native functional groups pass after this step, including seven new
portable form contracts and five native form/device groups. The standalone app
smoke test also passes with all 129 packaged resources. The initial incremental
build reused 968 objects and compiled 35 of 1003 translation units; correcting
and extending the caption tests reused 1001 and compiled two.

AMDC, virtual FAT16/FAT32/SDFS disks and Happy 810 now have shared configuration
builders and native AppKit forms. AMDC preserves the nine packed switch/jumper
bits, the four starting drive IDs, the second internal drive option and both
external drive types. Each switch updates its own bit without losing other
choices, and invalid imported bits/drive types are normalized.

Virtual disk configuration requires a directory path and opens a native
folder-only panel. Unicode paths and unrelated settings survive a read/write
round trip, and cancelling the form preserves the original settings. Tests
check the real system panel's configuration and cancellation, then exercise
our URL-selection callback and the parent form's OK/Cancel transactions
separately. They do not simulate system-panel acceptance: Apple documents that
[`ok:` cannot be invoked programmatically on macOS 10.15 and later](https://developer.apple.com/documentation/appkit/nssavepanel/ok(_:)).

Happy 810 retains its four drive IDs, autospeed switch and 200–400 RPM slider.
The selected rate remains a Float property even when autospeed is disabled;
only its RPM display is disabled, while the slider remains editable. Shared
slider mappings now support this Float binding, display suffixes and independent
value-label enable expressions on Windows and macOS. Existing unmapped sliders
retain their unsigned-integer bindings.

All 2936 native functional groups pass after this step, including nine new
portable configuration contracts and five native form/device groups. The
standalone app smoke test passes with all 129 packaged resources. On the
development machine, a full build with all 1013 objects cached took 10 seconds:
seven seconds checking objects, one linking the runner and two for the app and
packaging. A runner-only rebuild reused 974 of its 976 objects, compiled two
changed files and completed in eight seconds.

Joystick-port dongles and Veronica now have shared configuration builders and
native AppKit forms. The dongle form retains all four controller ports and the
16-digit response map. On commit it trims surrounding whitespace, converts
ASCII hexadecimal letters to uppercase and rejects invalid maps with the
original validation message. Invalid input and Cancel preserve the previous
port, mapping and unrelated settings.

Shared string fields now support `SetValidation`: the callback can normalize a
copy of the entered text and reject it before any settings are committed. The
field's raw text remains editable after an error. Required-field validation
runs after normalization, and complete form writes commit transactionally in
the Windows, macOS and headless implementations. Existing fields without a
callback retain their normal default/unset behavior.

Veronica retains the original V1/V2 order and defaults to V2. V1 writes the
Boolean `version1` flag, while V2 removes it. Native tests drive both forms,
apply the accepted settings to actual devices and read them back; they also
exercise validation recovery and Cancel after edits.

All 2946 native functional groups pass after this step, including seven new
portable configuration contracts and three native form/device groups. The
standalone app smoke test also passes with all 129 packaged resources. The
runner-only build reused 935 objects and compiled 48 after the shared interface
changed, completing in 12 seconds; the full build then reused all 1020 objects.

The generic frontend now has editable string dropdowns. Known values have labels,
while imported and newly entered custom strings round-trip unchanged. Selecting
an empty value removes its property; typing text after a selection uses the
current text. Integer editors also support property mappings, including
unsigned ports and settings controlled by another checkbox. Disabled mapped
integer editors pass their last numeric value to the writer without validating
inactive edit text, so a form can remove a disabled setting.

Shared builders cover the generic modem, 1030/XM301 and 835 variants, the
1400/1450XL modem, Pocket Modem/MPP1000E and SX-212. They retain editable terminal
types, Telnet and CR/LF options, inbound/outbound settings, proxy address/service,
network simulation modes and each model's rate or SIO emulation options. The
form validates a listener port only while listening is enabled. Both a rejected
edit and Cancel preserve the supplied settings, including unrelated properties.

MyIDE-II exposes its original and updated CPLD variants, retaining the unsigned
`cpldver` encoding. The common full-drive form exposes D1–D4 for all 18 models
registered by the original Windows frontend. Imported drive IDs follow the
backend's two-bit mask; accepted edits preserve slow/write-protection and other
settings owned by individual drive variants.

All 2966 native functional groups pass after this step, including 12 new portable
contracts and eight native widget/form/device groups. The standalone app smoke
test passes with all 129 packaged resources. The isolated worktree reused the
existing object cache: the first runner build reused 928 objects and compiled
69 in 14 seconds; the correction reused 994 and compiled three in seven seconds.
The full build reused all 1034 translation units.

That modem/storage checkpoint also passed Windows x64 CI (2835 portable groups
and the Release build) and macOS CI (2966 groups and the standalone app smoke
test). The hosted macOS build reused 963 objects and compiled 71; compilation,
application linking and packaging took 71 seconds, including one second to link
the test runner. Tests took 143 seconds. The job had first spent 311 seconds
waiting for a hosted runner, independently of object-cache reuse.

Black Box now uses a shared configuration builder and native AppKit controls for
all eight DIP switches, 256/512-byte SCSI blocks and 8/32/64K RAM. Factory defaults
remain DIP 0x0F, 512-byte blocks and 8K RAM. The form retains the original exact
RAM-size choices and numeric-string import behavior, writes unsigned properties,
discards DIP bits above bit seven and preserves unrelated settings. Two portable
groups check all 256 switch combinations, edits, defaults and size normalization.
The native group drives the actual controls, applies the result to a real Black
Box device, reads its settings back and checks Cancel after edits.

All 2969 native functional groups pass after this step, and the standalone app
smoke test passes with all 129 packaged resources. The first full run had a TCP
connection timeout in the existing Pocket Modem modes group; that group passed
alone, followed by a successful complete rerun. The runner build reused 940
objects and compiled 60 after the builder declaration changed, completing in
13 seconds. Rebuilding the two corrected test files took seven seconds; the
subsequent full build reused 1036 of 1037 objects and took ten seconds.

The Black Box checkpoint also passed Windows x64 CI (2837 portable groups and
the Release build) and macOS CI (2969 groups and the standalone app smoke test).
The hosted macOS build reused 977 objects and compiled 60; linking its test
runner took one second.

Kernel and BASIC firmware-list construction now lives in shared
`firmwareselection.cpp`. The Windows menu and system dialog forward to these
helpers, which take a firmware manager explicitly, retain Autoselect as the first
entry, filter visible compatible types and sort names without regard to case.
Each call replaces both output vectors, keeping the sorted pointers in the
supplied owning vector; invalid hardware modes produce only Autoselect. Four
portable groups exercise the real catalog with an in-memory registry, covering
hardware compatibility, hidden entries, sorting, ownership and catalog refresh.
Native firmware menus and the ROM manager remain subsequent UI work.

All 2973 native functional groups pass after this extraction, and the standalone
app smoke test passes with all 129 packaged resources. The runner build reused
999 objects and compiled three in seven seconds. The following full build reused
all 1039 objects and took ten seconds.

That firmware-list extraction passed Windows x64 CI with 2841 portable groups
and a successful Release build. Its hosted macOS job never acquired a runner
and was cancelled with zero steps; GitHub reported ARM64 runner capacity
constraints. The local complete suite and packaged app passed as described
above.

Kernel hardware and memory compatibility now lives in shared
`firmwarecompatibility.cpp`. The Windows switch adapter keeps its existing
profile changes, discard prompts and reset behavior, querying memory only after
the hardware/profile transition. XL and 1200XL kernels promote 8/24/32/40/48/52K
configurations to 64K while preserving 16K and extended memory. XEGS has no such
override. Entering 5200 mode still leaves the adapter responsible for its
default cartridge, 16K and NTSC changes. Two portable groups cover every hardware
and memory mode with literal expected compatibility tables.

All 2975 native functional groups pass after this extraction, and the standalone
app smoke test passes with all 129 packaged resources. The runner build reused
1001 objects and compiled three in seven seconds. The following full build reused
all 1041 objects and took nine seconds.

The compatibility checkpoint passed Windows x64 CI with 2843 portable groups
and a successful Release build. Its hosted macOS job also exhausted runner
acquisition attempts without executing any steps; GitHub again reported ARM64
capacity constraints.

The native Emulation menu now contains Operating System Firmware and BASIC
Firmware submenus. Both use the shared catalog filtering and sorting, retain
Autoselect as ID zero and update their checkmarks from the selected IDs. Opening
the menu refreshes the catalog; entries copy their labels and IDs instead of
retaining pointers into temporary firmware lists. Refresh and detach invalidate
stale item actions, and the controller tolerates application teardown.

Application selection validates the firmware kind before changing the machine.
Choosing the current ID is a no-op; accepted changes reset through the native
application controller. Hardware transitions ask for confirmation, preserve
settings on Cancel, and apply the shared compatibility policy. Entering 5200
loads its default cartridge, selects 16K and forces NTSC; returning to a computer
also removes the console placeholder restored by the generic unload operation.
Canonical firmware references are saved in preferences and restored before boot;
an empty reference preserves explicit Autoselect. Unknown or mistyped preferences
fall back to the built-in defaults, and restored 5200 cannot inherit saved PAL.

Five native groups drive the actual production menus and application APIs,
including catalog refresh, reset sequencing, no-op selection, memory changes,
preferences, confirmation acceptance/cancellation and controller lifetime. The
standalone smoke path now exercises both real menus and Autoselect before the
normal guest BASIC, debugger, storage and input checks. The firmware catalog
editor and saved machine profiles remain separate frontend work.

All 2980 native functional groups pass after this step. The standalone app smoke
test passes with all 129 packaged resources and the new menu actions. The runner
build reused 975 objects and compiled 31 after the application interface changed,
taking 13 seconds. The following full build reused 1042 objects, compiled the
application entry point and took ten seconds.

Two earlier full attempts each had one timeout connecting to a legacy modem
test (1030 and SX-212). The 1030 group passed alone; a diagnostic full run and
the final normal full run both passed all 2980 groups. Diagnostics showed only
the deliberately occupied port in the listener-conflict test, so the cause of
the earlier timeouts remains unconfirmed. Temporary instrumentation was removed;
this frontend change includes no modem transport or peer-fixture changes.

The firmware catalog category table and specific-ROM labels now live in shared
`firmwarecatalogtypes.cpp`; the Windows type menus, labels and list placeholders
use the same 62 entries that the native catalog will use. Three portable groups
check category order, aliases, intentional omissions and specific labels.

Directory discovery and applying recognized ROMs now live in shared
`firmwarescan.cpp`. Discovery leaves the manager untouched, and cancellation
prevents all catalog writes. Applying a completed result preserves existing
metadata/defaults and fills only empty specific-ROM slots. Five portable groups
exercise real files, recognized and type-only images, filtering, duplicate paths,
specific assignments, persistence and cancellation. The Windows scanner now
forwards through this service.

This work also fixes the native directory iterator: a universal `*.*` search now
includes files and directories without an extension, matching its Windows
contract. The existing filesystem group checks `*`, `*.*`, case-insensitive
extension filtering and directory flags; scanner discovery also checks an
extensionless ROM. All nine selected groups pass. The runner contains 1010
objects; rebuilding the final single changed test reused 1009 objects.

The complete native suite passes 2988 groups with no failures. The full
application build reused all 1047 objects and took 13 seconds.

The native System menu now opens a modeless ROM Images window implemented in
`firmwarecatalog_macos.mm`. It uses the shared firmware manager and type catalog
for filtering, built-in/read-only entries, missing-type placeholders, default
selections and specific software compatibility assignments. Custom entries can
be imported, renamed, edited or removed; the settings editor shows a read-only
path and CRC32, requires a type, and enables the OPTION flag for XL/XEGS ROMs.
File selection and dropping the first ROM file share the same import action.

Directory scans and known-firmware audits run on workers that own their input
paths and results. The main thread applies completed scans and updates the actual
AppKit controls. Canceling, hiding or detaching abandons pending catalog writes;
the audit is read-only and includes known-ROM index zero. Catalog mutations take
effect immediately in this modeless macOS interface.

The application validates its explicit kernel and BASIC selections after catalog
changes. Removing or reclassifying an active selection restores Autoselect before
ROM reload; the kernel reference is repaired first. Repaired references or changed
ROM data trigger a cold reset, while metadata-only renaming preserves machine
state. Default references now resolve only firmware of the requested type, so
retagging a file cannot keep it as the old type's default.

Nine native groups exercise the real catalog table, hierarchical type menus,
ROM import/settings dialogs, validation and cancellation, inline renaming,
default/specific selections, clearing, directory scans and known-firmware audits.
Four application groups check window lifecycle, active-ROM removal and reset,
retagging with typed defaults, and renaming without resetting machine state.
Modal automation uses active-window lookup and bounded timers; each native
catalog group owns an autorelease pool. The standalone app smoke opens the real
System menu command and closes the catalog before continuing the guest checks.

The complete native suite passes 3001 groups with no failures. The initial
runner build reused 977 objects and compiled 36 in 14 seconds; subsequent
single-test rebuilds reused 1012 objects and took eight seconds. The full
application build reused 1049 objects, compiled the entry point and took ten
seconds.

The standalone app smoke passes with the native ROM catalog command, guest
BASIC/debugger/input checks and all 129 packaged resources outside the source
tree.

Machine profile categories now have shared implementations in
`settingsmachine.cpp` and `settingscolor.cpp`. The Windows settings host forwards
Hardware, Firmware, Startup Config and Color through these explicit simulator or
GTIA exchanges. The registry names, video-standard encoding, hardware-dependent
memory defaults and setter ordering remain compatible with the original code.
Firmware paths resolve to the requested ROM kind; an unavailable explicit kernel
uses a same-type replacement or the built-in NoKernel image, while empty paths
retain Autoselect.

GTIA profile storage retains separate NTSC/PAL color settings, preset tags and
legacy preset inference, integer-encoded floats, finite-value defaults, negated
artifact hue and the legacy PAL hue conversion. Thirteen machine groups use the
production simulator, including real ROM loading and a child hardware/startup
profile inheriting firmware from its parent. Seven color groups exercise the
production GTIA and registry format.

The profile menu choices now come from shared `settingsprofilechoices.cpp`.
Choices own their names and IDs, retain the original visibility rule for profile
zero, and sort names case-insensitively with a stable ID tie-break. The Windows
menu keeps its existing live current-profile checkmarks and command routing.
Four portable groups cover visibility, ordering, name ownership, refresh and
building choices without loading profiles or resetting the machine.

The remaining profile category exchangers and the macOS settings-host binding
are the next dependencies for native profile selection and editing.

All 3025 native functional groups pass. The standalone app smoke passes
with all 129 packaged resources outside the source tree. The full build reused
1049 objects and compiled seven in eleven seconds; the final single-test rebuild
reused 1018 objects and took eight seconds.

The Input Maps, Devices and Mounted Images profile categories now use shared
`settingsinputmaps.cpp`, `settingsdevices.cpp` and `settingsmedia.cpp`. Windows
forwards to these helpers with its live input manager and simulator. The same
helpers build on macOS and preserve the original profile registry format.

Six portable groups cover sorted input-map definitions, stale entries,
round trips, malformed/gapped data, 5200 defaults, release of active inputs and
loading definitions before selections. Four groups use a real device manager
to replace an R-Verter tree and exercise all fifteen disk slots, including
missing and invalid settings. Twelve mounted-media groups use generated local
ATR, cartridge and CAS files. They cover disk write modes, external drive
clients, virtual-folder mounts, both cartridge slots, special cartridges,
5200 fallback, persistent versus temporary cassette images, obsolete IDE values
and media-load failures without an implicit reset.

These exchanges are further dependencies for the native profile frontend.
The remaining category exchanges and macOS settings-host binding still need
implementation before profile selection and editing can be exposed in AppKit.

All 3047 native functional groups pass. The standalone app smoke passes with all
129 packaged resources outside the source tree. The first full build reused
1055 objects, compiled seven and completed in eleven seconds. The one-file
runner rebuild reused 1024 objects and completed in eight seconds.

Acceleration, Debugging and Sound profile storage now also has shared
implementations in `settingsacceleration.cpp`, `settingsdebugging.cpp` and
`settingssound.cpp`. Windows forwards its existing profile categories to these
helpers with an explicit simulator and debugger. Acceleration requires typed
host callbacks for enhanced-text mode; debugging retains the original load-only
CPU-history synchronization callback before applying debugger-specific options.
These callbacks must be bound to the corresponding frontend behavior when the
macOS profile host is completed.

Seven acceleration groups cover cassette enum encodings and parser defaults,
SIO/CIO/PBI patches, virtual-screen dimensions, the UI callback order, missing
host rejection and unchanged machine clocks. Six debugging groups use the real
debugger session, including history enable/disable, symbol-load defaults,
nullable-debugger exchanges and synchronization ordering. Six sound groups use
production audio, POKEY, cassette and disk interfaces to cover registry format,
round trips, missing defaults, volume validation, numeric settings and drive
sound broadcast to all fifteen slots.

The nineteen new groups pass individually. A complete native recheck passes all
3066 groups; the initial run had two mouse-window activation/capture failures,
while their three selected mouse groups and the complete rerun pass unchanged.
The standalone app smoke passes with all 129 packaged resources outside the
source tree. The full build reused 1061 objects, compiled seven and took twelve
seconds. The build banner now describes cache checks separately from actual
compilation, whose reused/compiled counts remain in the object-cache summary.

The native View menu now offers Enhanced Text > Off, Hardware Text and Software
Terminal. An app-owned AppKit surface renders hardware ANTIC text or the real
virtual terminal with native fonts, inverse colors, modes 6/7 width/height
scales, four playfield colors and bitmap fallback for software custom glyphs.
The ordinary GTIA view returns for pass-through graphics. The text surface stays
below the existing HUD and follows the main video area when the window resizes.

Software terminal input uses the production virtual-screen CIO path. The shared
handler now exposes an explicit line-input option; its default retains the
existing raw-keyboard behavior. The native terminal enables line input, edits
and recalls command lines, and paces pasted commands through real input-ready
callbacks. CRLF and LFCR pairs each count as one newline. Switching back to video
restores a saved physical editor cursor only while the same screen, memory and
reset generation remain valid. View callbacks are detached before the simulator
or native surface is destroyed.

Seven portable frame groups cover owned snapshots, software cursor/inverse and
custom glyphs, and real ANTIC text display lists. A further portable editor group
checks line input and the original POKEY path. Six AppKit groups exercise native
pixels and BASIC output, actual text/Return events, editing/history, multiline
paste, pass-through, mode commands, resizing and recreation. Their owned-view
render evidence is saved as `out/macOS_arm64/enhanced-text-hardware.png` and
`out/macOS_arm64/enhanced-text-software.png`. The standalone app smoke also invokes
the actual Hardware Text and Off menu items and checks the BASIC presentation.

These native mode accessors can now serve the acceleration profile category.
The remaining profile categories and settings-host lifecycle binding are still
needed for native profile selection and editing.

All 24 selected enhanced-text/editor groups and all 3080 native functional groups
pass. The standalone app smoke passes the enhanced-text menu checks and verifies
all 129 packaged resources outside the source tree. The first full build reused
1035 objects and compiled 37 in seventeen seconds; the final one-file build
reused 1071 objects and completed in eleven seconds. Changing the shared editor
interface correctly rebuilt 106 dependent units while reusing the other 929.


View, Input, Speed, Environment, Boot and Full Screen profile exchanges now
also use shared implementations in `settingsview.cpp`, `settingsinput.cpp` and
`settingssession.cpp`. Together with the earlier machine, media, runtime and
NVRAM exchanges, all category serialization can now build on macOS. Windows
binds the shared code to its existing UI accessors. Display enums, keyboard
options and reset flags have moved to shared headers without changing their
values or layout.

Twenty-three portable functional groups check the original storage formats,
actual GTIA/artifact/screen-mask state, POKEY and light-pen controls, production
joystick transforms, active input maps, rewind, boot-loader settings, Unicode
captions, mask merging and callback order. Numeric enums preserve live values
when invalid; string enums retain their declared fallback. Missing callbacks
are rejected before settings are changed. Pan updates still occur on save and
load, while display resize occurs on load after the disk-sector-counter update.
The exchanges do not reset or advance the emulated machine.

The first full build reused 1071 objects and compiled seven, including the test
registry, in twelve seconds. Rebuilding the final two changed test files reused
1039 of 1041 runner objects and completed in eight seconds. Native settings-host
lifecycle binding, applying the remaining presentation/input/session options,
and the native profile selection/editor frontend remain to be implemented.

All 23 selected groups and the complete 3103-group macOS suite pass. The
standalone AppKit smoke passes the native menus, booted BASIC, debugger,
snapshot, input and enhanced-text checks and verifies all 129 bundled resources
outside the source tree. The Windows platform-boundary check also passes.

The first Windows validation compiled both Release and ProfileTest but found one
new test incorrectly expecting UTF-8 from the registry's narrow-string API,
which uses the Windows ANSI code page. The Unicode effect-path check now reads
the stored wide string directly; the application exchange remains unchanged.


Frame-rate and speed calculations from Windows `main.cpp` are now shared in
`speedtiming.cpp`. The Windows host uses the same helper while retaining its
native refresh adaptation and wait loop. The original hardware, broadcast and
integral timing tables, NTSC/PAL/SECAM and mixed standards, modifier/slow-motion
order, turbo override and effective 1%-10000% range are retained.

The native Emulation > Speed menu now offers 25%, 50%, 100% and 200%, Turbo,
Slow Motion, and Hardware/Broadcast/Integral frame rates. These choices drive
the actual simulator scheduler budget and audio timing. The original speed
command names are supported as well. Turbo from the menu, a held controller
button and a command pulse are independent; releasing one preserves the
others. Changes rebase the pacing target without advancing or resetting the
Atari. Preferences persist the normal modifier/mode and menu toggles; a
momentary turbo pulse is not persisted. Non-persistent app lifetimes start at
default settings, and invalid stored modifiers/modes fall back to defaults.

Seven portable timing groups and six native application groups cover timing
combinations, boundary behavior, real booted CPU tick budgets, audio rates,
pause, command routing, independent turbo sources, settings validation and
preferences. The real controller regression now also checks that release
preserves manual and command turbo. All 25 initially selected speed, controller
and application groups pass. The first full build reused 1044 objects and
compiled 37 in seventeen seconds; the final controller-test-only change reused
1043 of 1044 runner objects and completed in eight seconds.

Adaptive VSync speed requires native display timing feedback and remains
unfinished. The remaining presentation/input/session options, native settings
host lifecycle binding and profile selection/editor frontend also remain.

The complete 3116-group native suite passes with no failures. The standalone
AppKit smoke also passes the new speed-menu actions/checkmarks and verifies
all 129 packaged resources outside the checkout. The platform-boundary and
MSBuild project/filter checks pass.

Windows CI exposed two timing tests affected by the inherited `/fp:fast` model:
the compiler can change intermediate rounding and comparisons involving NaN.
The shared timing implementation and its portable test translation unit now use
`/fp:precise` in MSBuild. This preserves the helper's numeric contract across
macOS and Windows while keeping the other translation units' existing model.
The previous macOS CI attempt never acquired a hosted runner and ran no steps;
its cancellation did not provide a build or test result.


The window-caption parser and evaluator from Windows `uicaptionupdater.cpp`
are now shared. Windows still supplies its original debugger state and title
annotation through typed host callbacks; macOS supplies its own debugger and
mouse-release text. Quoted UTF-8 strings, interpolation, conditionals, optional
fragments, state-change detection and fullscreen/periodic suppression retain
the original format. Interpolated expressions now consistently use UTF-8 rather
than an ANSI conversion, including non-ASCII literals inside a conditional.
Invalid expressions inside an interpolated string now propagate their parse
error, so the native editor rejects them while retaining the current title.

The native NSWindow title follows the real Atari hardware, firmware, video,
RAM and BASIC state. Frame values come from ANTIC; FPS and CPU values are measured
from actual frame progress, wall time and process CPU time. The View menu now
contains Window Title and Show FPS in Title. The AppKit multiline editor validates
before applying, reports a line/column for invalid input, and keeps edits local
until Apply. Restore Default followed by Cancel preserves the previous template.
The editor keeps literal quotation marks unchanged, and paused captions report
zero FPS. Custom templates and the FPS preference persist only for normal app lifetimes;
invalid saved templates fall back to the default. Mouse release retains the
selected template. Caption callbacks are released before simulator teardown,
including destruction requested synchronously by a title observer.

Ten portable groups cover grammar, limits, optional/interpolated fragments,
Unicode, real simulator/profile metadata and periodic updates without advancing
or resetting the machine. Six native application groups exercise actual title
changes, preferences and callback teardown; three AppKit editor groups drive
validation, Unicode, restore and cancellation. All nineteen selected groups
pass. The first full build reused 1046 objects and compiled forty in fifteen
seconds. The final three-file rebuild reused 1083 objects, compiled three and
packaged the application in ten seconds.

Remaining environment/boot/display/input options, adaptive VSync speed feedback,
native settings-host lifecycle binding and profile selection/editing are still
unfinished.

The final complete suite passes all 3135 native groups with no failures. The
standalone AppKit smoke passes the actual title/FPS menu checks, the existing
boot/input/debugger/state checks and all 129 bundled resources outside the
source tree. The Windows platform-boundary and project/filter checks pass.


The Windows run-loop activity predicate is now shared in `uiactivity.h` and
used by both the Windows loop and the native application. Emulation advances
only while the simulator is running and the app is active, unless Pause When
Inactive is disabled. Like Windows, deactivation does not call simulator Pause
or Resume; a manual pause or debugger stop survives later activation.

macOS now observes application-level become/resign-active notifications. The
Emulation > Pause When Inactive menu and original
`System.TogglePauseWhenInactive` command control the setting, which defaults to
true and is saved in normal app preferences. Moving focus to an owned Devices
or debugger window keeps the app active. Deactivation releases held inputs;
activity changes rebase the pacing clock so a suspended interval is not added
to the next slice. Captions use the effective running state. Observer lifetime
is detached before teardown, including destruction requested during delivery.

Embedding hosts can explicitly own activity instead of subscribing to NSApp
through `ATMacApplicationOptions::observeApplicationActivity=false`. Existing
deterministic application fixtures and the hidden standalone smoke declare
this boundary; their other inputs and assertions remain unchanged. The new
activity integration groups enable observation and run the real NSTimer.

Four portable groups exercise the real simulator's clock, PC, presented frames,
reset generation and debugger state through the common gate. Six native groups
exercise timer-backed freeze/resume, disabled background execution, child-window
focus, manual/debug stops, commands, preferences, embedding behavior and teardown
inside an activity callback. All ten selected groups pass. The first full build
reused 1048 objects, compiled forty and packaged the app in eighteen seconds;
the final one-file runner update reused 1050 objects and completed in seven.

The remaining environment/reset and boot policies, display/input configuration,
adaptive VSync timing feedback, native settings-host lifecycle binding and
profile selection/editing are still unfinished.

The complete 3145-group native suite passes with no failures. The standalone
AppKit smoke verifies the inactive-pause command and checkmark while preserving
the machine state, alongside all existing boot/input/debugger/state checks and
all 129 packaged resources outside the checkout. The Windows platform-boundary
and MSBuild project/filter checks pass.


The native Emulation menu now exposes the existing Power-On Delay choices from
Windows: Auto, None, and one, two or three seconds. The original five
`System.PowerOnDelay*` commands are also supported and reject arguments before
changing state. Selecting a delay preserves the current CPU, RAM, scheduler,
manual pause and debugger stop; it takes effect on the next cold reset. Auto
uses the simulator's existing attached-device delay policy. A computer-only
cold reset retains the original immediate-power behavior.

Normal application lifetimes save the chosen integer delay in
`Altirra.Mac.PowerOnDelay` and restore it before the initial cold reset. The
native default remains None. Embedding hosts with persistence disabled neither
read nor overwrite that preference. Invalid saved types, non-finite/fractional
numbers and values outside the core integer range fall back to None.

Six portable groups cover non-destructive selection, debugger stops, exact
NTSC/PAL frame thresholds, Auto/None/computer-only behavior and the next-reset
boundary. Six native groups exercise the real app scheduler, original commands,
startup preference order, persistence, embedding and invalid saved values. All
twelve selected groups pass. The build reused 1049 objects, compiled forty-one
and packaged the app in seventeen seconds.

The preceding pause-when-inactive change passed both remote workflows: Windows
2968 groups and macOS 3145 groups, with zero failures. The remote macOS build
reused 1046 objects and compiled forty-two, completing in fifty seconds; its
standalone smoke verified all 129 packaged resources.

The remaining environment/reset and boot policies, display/input configuration,
adaptive VSync timing feedback, native settings-host lifecycle binding and
profile selection/editing are still unfinished.

The full native regression passes all 3157 groups with no failures. The
standalone AppKit smoke passes every new power-delay radio action and checkmark,
the existing boot/input/debugger/state checks and all 129 packaged resources
outside the source checkout. Windows platform-boundary, MSBuild project/filter
and shell syntax checks pass.


The main AppKit menu now consumes the original Windows menu definition instead
of a separate hand-written File/Input/Emulation/View/System/Devices layout.
Both platform adapters use the shared `menudefinition.cpp` parser; Windows keeps
its native command IDs, accelerator labels, dynamic insertion points and menu
update services. macOS preserves the canonical File, View, System, Input, Cheat,
Debug, Record, Tools, Window and Help order, submenus, separators and labels.
Unavailable commands are disabled; the native application menu, Edit commands,
window roles and Command-key shortcuts retain macOS behavior.

Machine controls now occupy System, including Warm Reset, Cold Reset, computer-
only reset, Pause, Warp Speed, Pause When Inactive, Power-On Delay and Internal
BASIC. File separately exposes Boot Image, Open Image and Load State with their
actual existing command semantics. Debug Break and Step Into route to the real
native debugger. The full-screen menu uses the emulator's NSWindow. Show FPS in
the caption is kept separate from the still-unfinished Windows Show FPS overlay.

System > Configure System opens a modeless AppKit host for the configuration
functions already ported: video standard, speed/frame-rate controls, enhanced
text, caption settings, firmware catalog/selection and devices. This host uses
its existing action menus and preserves firmware submenu ownership. It is not
yet the complete Windows configuration editor. The old independent Emulation
and Devices top-level menus are gone. Controller preset conveniences remain
under Input; native audio/diagnostic windows remain under Debug > Window.

The shared parser has explicit source-line diagnostics for malformed syntax and
indentation, checks the depth limit before indexing, and rejects children under
commands/separators even after returning from a previously deeper branch. AppKit
menu command identities retain the original names. Configuration window controls
are detached on parent closure; rebuilding disables stale controls, and dispatch
pins controls and source items across synchronous teardown.

Six portable groups cover the actual canonical resource, structure, command and
dynamic identities, line endings, mnemonics, escaping and parse errors. Six
AppKit groups compare the entire native hierarchy and test target dispatch,
disabled commands, dynamic anchors and ownership. Five native configuration
window groups cover show/hide/close, original submenu identity, late additions,
parent closure and teardown during dispatch.

All seventeen selected menu/configuration groups pass. The full build reused
1088 objects and compiled eight, including the new translation units, in twelve
seconds. The standalone AppKit smoke passes the canonical main-menu order,
separate File command bindings, disabled actions, native Configure System window,
real debugger menu Break/Step Into and all existing machine/resource checks.
The preceding power-on delay change also passed both remote workflows: Windows
2974 groups and macOS 3157 groups, with zero failures.

The full native regression passes all 3174 groups with zero failures. The
standalone AppKit smoke also verifies all 129 packaged resources outside the
checkout. Windows platform-boundary, MSBuild source/filter/PCH consistency, shell
syntax and whitespace checks pass. The original Windows menu adapter still
requires its remote Windows build/test verification for this commit.


The Boot section in the native System > Configure System window now exposes the
original three `Options.ToggleBootUnloadCartridges`, `Disks` and `Tapes` commands.
The setting takes effect on the next Boot Image action, preserving the current
machine when changed. Its configured default is all three types, matching the
shared Windows settings exchange with an empty registry key (the Windows global's
zero bootstrap value is not the configured user default). Normal app lifetimes
persist `Altirra.Mac.BootUnloadStorageMask`; embedding without preferences neither
reads nor overwrites it.

Windows and macOS now share the dirty-storage confirmation formatter and actual
boot-unload operation in `bootstorage.cpp`. The Windows asynchronous confirmation
now forwards the supplied mask instead of accidentally using all storage types.
The simulator's dirty-storage filter now maps one-based storage IDs to the proper
zero-based mask bits, correcting cartridge/tape selection. The original formatter
text, ordering, optional debugger/firmware and memory descriptions are retained.

The native application decodes an incoming image before changing current media,
checks mode and BASIC compatibility, and uses an AppKit Unsaved Items dialog for
modified images that would be discarded. The list includes both the selected boot
categories and the exact slot replaced by a new disk, cartridge or tape. A dirty
D2 is therefore retained without a warning when only D1 is replaced. Cancel leaves
the mounted image, its unsaved bytes, CPU, RAM and run state intact; a host with
file dialogs disabled receives `ATMacMediaResult::Cancelled`. Open Image does not
perform the boot-wide unload, while Boot Image also removes any previous program
loader even when its storage mask is zero. Save-state images keep their existing
separate restore path and are not pre-unloaded by this boot policy.

A media-operation guard rejects nested loads and quick-state actions during the
modal confirmation. Destruction requested by a dialog callback is deferred until
the operation exits, and loading stops before applying the pending image.

Six portable groups use the real simulator and settings exchange to check the
default, dirty disk/cartridge/tape selection, exact prompt text, replacement slots,
read-only prompt construction, selected unloads and program teardown. Nine native
groups use generated ATR/CAR/CAS/XEX files and real AppKit alerts for mixed media,
commands, decode/configuration rejection, cancellation/acceptance, replacement,
state handling, preferences, embedding and callback teardown. The first full build
reused 1055 objects, compiled forty-four and packaged the app in sixteen seconds.
The final one-file runner rebuild reused 1061 objects and completed in eight.

Environment/reset and remaining boot controls, full display/input configuration,
adaptive VSync timing feedback, native settings-host lifecycle binding and
profile selection/editing are still unfinished.

All fifteen selected groups pass, including the final checks that cancellation
preserves the original mounted disk object and its unsaved sector bytes.

The full native regression passes all 3189 groups with zero failures. Windows
platform-boundary, MSBuild project/filter/PCH consistency, shell syntax and
whitespace checks pass. The original Windows boot wrappers and the shared mask
correction will also be verified by the remote Windows workflow after this commit.

The standalone AppKit smoke passes the three boot-unload commands/checkmarks,
the unchanged canonical Windows menu layout and all existing machine checks,
including all 129 packaged resources outside the checkout.


The preceding boot-media change passed both remote workflows: Windows 2986
portable groups and macOS 3189 groups, zero failures, including the packaged
AppKit smoke. Its macOS CI restored 1049 object-cache entries and rebuilt fifty
objects in seventy-four seconds.

Windows and macOS now share the flag operations and reset/confirmation decisions
in `uiresetpolicy.h`. A configured default enables automatic reset for dedicated
cartridge changes only; BASIC and video-standard changes default to no reset.
The default is checked against the real Windows environment settings exchange.
An enabled category still resets at cold-reset tick zero without showing a
redundant confirmation; after emulation has advanced, confirmation comes before
the change. Forced system changes retain their separate behavior.

System > Configure System > Environment exposes the original three
`Options.ToggleAutoResetCartridge`, `Basic` and `VideoStandard` commands with live
checkmarks. Flag changes preserve unrelated bits and leave the running machine
intact. Normal app lifetimes persist `Altirra.Mac.ResetFlags`; malformed values
fall back to the configured default, and embedding without preferences neither
reads nor overwrites the setting.

Native user controls and commands call `RequestBASIC`/`RequestVideoStandard`,
which honor the selected policy, support same-value no-ops, preserve paused state
and stop before mutation when an AppKit confirmation is cancelled. Unsupported
BASIC controls and PAL on a 5200 are disabled as in Windows; video changes on a
5200 also keep the original Windows command's no-op behavior. The explicit
programmatic `SetBASIC`/`SetVideoStandard` conveniences retain their documented
unconditional reset behavior.

The original File menu cartridge and secondary-cartridge attach/detach commands
are now connected to native panels and the simulator's matching slots. Only
these dedicated cartridge actions use the automatic cartridge-reset category;
ordinary Open Image preserves its existing behavior. Dirty-image confirmation
covers the exact slot before reset confirmation. A successful machine-mode
switch still forces a reset even when the category is disabled. A configuration
operation guard rejects nested media changes and quick-state actions during
confirmation, and defers destruction safely until the active operation exits.

Six portable groups cover settings defaults, flag preservation, zero/advanced
machine ticks, forced changes and real simulator setters. Eleven native groups
cover flags and command arguments, BASIC/video changes with and without resets,
same-value and 5200 behavior, both cartridge slots, manual pause, incompatible
media, writable Telelink II cancellation/acceptance, generic Open Image,
preference validation and callback teardown. Unsaved-image tests exercise real
cartridge NV writes and preserve both image identity and changed bytes on
cancellation, for attach and detach.

All seventeen selected groups and the full native regression of 3206 groups
pass with zero failures. The standalone AppKit smoke passes the canonical Windows
menu hierarchy, cartridge command bindings, reset-policy commands/checkmarks and
all 129 packaged resources outside the checkout. The first build reused 1058
objects and compiled forty-three in sixteen seconds; the final one-file rebuild
reused 1100 and compiled one in ten seconds.

Full native settings/profile lifecycle binding, profile selection/editing,
remaining boot/environment options, full display/input configuration and adaptive
VSync timing feedback are still unfinished.


The preceding reset-policy/cartridge change passed both remote workflows:
Windows 2992 groups and macOS 3206 groups, zero failures, including the packaged
AppKit smoke. macOS CI restored 1058 object-cache entries and compiled forty-three
objects for that change.

The remaining Configure System Boot page controls now have a native AppKit
dialog, reached through System > Configure System > Boot > Boot Settings. It
contains the original Default, Disk boot, Type 3 poll and Deferred load modes,
three unload-type checkboxes, randomized program-load timing, current/next seed
labels and the specific-seed editor. Changes apply immediately to future loads
or cold resets without restarting the current machine. The canonical Windows
main-menu hierarchy is unchanged.

Native load mode and randomized-delay preferences use the configured Windows
Boot defaults, verified by loading an empty key through the shared session
exchange: Default and randomized timing enabled. Normal app lifetimes persist
`Altirra.Mac.ProgramLoadMode` and
`Altirra.Mac.ProgramLaunchDelayRandomization`. Malformed settings fall back to
those defaults; embedding without preferences neither reads nor overwrites them.
The selected seed lock remains session-only.

The Windows Boot page and AppKit dialog share `bootsettings.cpp` for seed edits
and labels. Blank input clears the lock, a positive unsigned 32-bit decimal
locks it, and entering the locked value again restores Auto. The bounded parser
rejects zero, negatives, overflow and trailing characters without changing the
old lock. This also makes malformed or overflowing Windows input predictable
instead of depending on scanf conversion behavior. Labels retain the original
Current seed and Next seed wording. The current seed changes at the next cold
reset, never while editing the lock.

The native dialog shows invalid-input feedback inline. Its modal lifetime ends
when the parent closes or the app is destroyed; callbacks keep app ownership
pinned and check that its window remains live before using the simulator.
AppKit text conversion handles the macOS wide-character representation explicitly.

Five portable groups cover seed-edit boundaries and rejection, exact captions,
the real simulator's next-reset seed behavior, and configured Boot defaults/
settings round trips. Two native application groups cover all four original
mode commands, delay toggles, unchanged running state, seed application and
preference/recreate/embedding behavior. Two AppKit groups exercise actual control
identities, immediate edits, inline validation, label refresh, seed unlock/clear,
disabled dialogs, parent closure and app destruction. All nine selected groups
pass. Packaged smoke also exercises mode choices and timing checkmarks while
preserving CPU, scheduler and run state.

The first full build reused 1059 objects and compiled forty-seven in seventeen
seconds. The final two-file rebuild reused 1104 and compiled two in ten seconds.
Full native settings/profile lifecycle binding, profile selection/editing,
remaining environment/display/input options and adaptive VSync timing feedback
remain unfinished.


The full native regression passes all 3215 groups with zero failures. The
standalone AppKit smoke passes the load-mode and timing commands/checkmarks,
the canonical Windows menu layout and all 129 packaged resources outside the
checkout. Windows platform-boundary checks, MSBuild source/filter/PCH consistency,
shell syntax, source line endings and whitespace checks pass. The Windows Boot
page adapter still requires remote Windows build verification for these changes.


The native View menu now connects the original Windows filter modes, next-mode
cycle, five sharpness choices, five frame/stretch modes and the three pan/zoom
reset commands. The canonical resource still controls their hierarchy, order and
labels; AppKit validation updates the active choices and enables sharpness only
for Sharp Bilinear. The interactive Pan/Zoom Tool is described below.

`displaysettings.cpp` now shares the Windows frame/filter computations with the
native application. Aspect-preserving modes use raw frame dimensions and the
Atari pixel aspect; square-pixel modes use the processed frame dimensions. The
original integer-scale tolerance, zoom/pan convention, centering and pixel snap
are retained. Invalid or empty geometry produces an empty rectangle. Filter
cycling and the five sharpness factors, including high-artifacting horizontal
behavior, also come from the shared implementation. Windows keeps its existing
viewport/HUD/OSK sizing and display invalidation around those calls. Both new
MSBuild translation units use precise floating point so NaN validation and
source rounding remain effective.

Native defaults now match the Windows display defaults: Sharp Bilinear,
sharpness +1, Preserve Aspect Ratio, zoom 1 and zero pan. The app applies the
result to the actual video display, refreshes it when GTIA frame geometry or
pixel multiples change, and preserves CPU, scheduler and run/pause state.
Numeric display preferences are validated and saved only for normal app
lifetimes. Embedding without preferences keeps its own defaults. Zoom and pan
have the original finite bounds; an out-of-range stored sharpness value is
preserved while its effective factor is clamped as on Windows.

The native display backend now performs bicubic and sharp-linear resampling
with the existing shared Kasumi resampler. Explicit bicubic no longer uses the
bilinear substitute, and SetPixelSharpness affects real output pixels. Initialized
kernels are reused while dimensions, crop, destination and filter parameters
match. Point and ordinary bilinear preserve the existing CoreGraphics path.
Changes re-present the owned cached image while paused. Source cropping,
fractional/offscreen destinations, Retina backing scale, background fill and
compositor-after-scaling/capture ordering remain in the normal presentation path.
Empty or inverted rectangles draw only the configured background.

Five portable groups cover all frame modes, small-scale fitting, pixel snapping,
zoom/pan, invalid geometry, the exact filter cycle and sharpness/artifacting rules.
One headless backend group compares cubic and sharp-linear pixels against the
shared resampler, verifies that cubic differs from bilinear, restores ordinary
bilinear after sharpness reset, checks crop/clipping/empty frames and overlay
capture, and proves cached re-presentation ignores changed producer memory.
Three native app groups exercise the original commands, pause/state preservation,
validation, persistence/recreate/embedding and actual destination-point mapping.
The last group also checks captured backing-pixel dimensions and real black
letterbox pixels using the native window's display scale.

All thirteen selected groups pass, including the existing adapter, composition,
native-view and GTIA integration groups. The first full build reused 1050 objects
and compiled sixty in nineteen seconds. The final three-file rebuild reused
1107 objects and compiled three in ten seconds. Full profile/settings-host
lifecycle binding, remaining display/input/environment
controls and native GPU/vsync work are still unfinished.


The full native regression passes all 3224 groups with zero failures. The
standalone AppKit smoke passes the canonical Windows menu layout and the actual
View filter/sharpness/stretch/reset actions, boots BASIC and verifies all 129
packaged resources outside the checkout. Windows source-boundary, MSBuild
source/filter/PCH/precise-FP consistency, shell syntax and whitespace checks
pass. The Windows call-site changes still require remote Windows build/test
verification.


The original View > Pan/Zoom Tool command now activates the native display tool
at the canonical Windows menu position. Repeated activation restarts the tool;
Escape leaves it. Left drag pans; Control-left drag zooms around its initial
anchor; wheel and native trackpad magnification zoom around the pointer. The
background tool supports middle drag and Alt-wheel after the mapped Atari
mouse has declined an event. Native precise/inverted scrolling is normalized
without changing the guest mouse wheel rules. Host pan capture is separate from
emulated mouse capture. Focus loss, app deactivation, another native capture,
mode changes and destruction release the drag without leaving Atari buttons
pressed. Cocoa uses logical points regardless of Retina backing scale.

`displaypanzoom.cpp` contains the platform-free Windows drag and zoom math and
is used by both frontends. It retains the original exponential curve and pan
compensation, bounds actual zoom/pan, and ignores invalid input. Four portable
groups cover direction/scale, anchor compensation, repeated/clamped zoom and
empty/nonfinite input. One native event group exercises actual AppKit magnify
payloads, coordinates/modifiers and receiver destruction. Three application
groups cover command semantics, gestures, guest-input priority, capture/focus/
deactivation loss and destroy/recreate. Actual window tests dispatch AppKit
activation events before the synchronous emulated boot and transfer focus to a
second real window. Existing mouse and capture groups also pass: eleven selected
groups, zero failures.

The full native regression passes 3232 groups with zero failures. Standalone
AppKit smoke verifies the tool's menu action, repeated activation, argument
rejection and Escape without changing CPU/scheduler/run state, together with the
canonical menu and all 129 packaged resources outside the checkout. The final
one-file rebuild reused 1113 of 1114 objects in twelve seconds. Windows source
boundaries, MSBuild source/filter/PCH/precise-FP consistency, shell syntax and
added-line whitespace pass. These local Windows adapter changes still await a
remote Windows build/test. Full settings/profile binding, other remaining UI
options and native GPU/vsync work remain unfinished.


Input > Recalibrate Light Pen/Gun now runs the native calibration tool at its
existing canonical menu position. It keeps both original Windows prompts and
phase-matched reference/target behavior: the first trigger records coordinates
and phase, the opposite phase is ignored, and the next matching trigger applies
reference-minus-target correction to the active pen/gun port and finishes.
Repeated activation starts over. Escape cancels without applying a correction.
Calibration and Pan/Zoom Tool replace each other, while normal Atari mouse input
and mouse capture remain available during calibration. Background middle-drag,
Alt-wheel and trackpad zoom are suppressed until the calibration tool finishes.
The native cursor is a crosshair over video and is restored on exit/focus loss.
Persistence for these offsets is described in the following light-pen settings
stage. Complete profile selection and settings-host binding remain unfinished.

`lightpencalibration.cpp` now shares the state machine and exact prompt strings
with the Windows display-tool adapter. The pure transition has no system/UI
dependencies, ignores completed/invalid stages and rejects an unrepresentable
integer correction without changing the waiting state. Windows still owns its
tool event registration, correction application and destruction.

Five portable groups cover prompts/reference recording, both trigger phases,
signed independent-axis corrections, integer boundaries and terminal state.
Three native application groups exercise the real simulator port's correction
callbacks, opposite-phase rejection, restart/argument behavior, tool exclusivity,
blocked background gestures, Escape, instance isolation and destroy/recreate.
A separate native input group drives actual AppKit mouse moves/down/up through
the mapped light pen, observes the real correction coordinates, verifies the
pen adjustment and unchanged gun adjustment, and sends Escape through NSWindow.
All tool gestures leave CPU/PC, scheduler, cold-start and run/pause state intact.

A native lifecycle group closes the app from a HUD height notification during
a direct correction callback. Teardown is deferred until the port notification
returns, preventing its simulator-owned notification list from being destroyed
while dispatching. Tool subscriptions and cursor state are removed on exit and
before simulator shutdown.

All seventeen selected calibration/mouse/pan/zoom groups pass. The full native
regression passes 3242 groups with zero failures. Standalone AppKit smoke passes
the actual calibration menu binding, repeat/argument/Escape behavior, tool
exclusivity, Capture Mouse validation and machine-state preservation, together
with BASIC boot, the canonical Windows menu and all 129 packaged resources
outside the checkout. The build reused 1067 objects and compiled 52 in eighteen
seconds (1119 total objects). Windows boundaries, MSBuild source/filter/PCH/FP
consistency, shell syntax, line endings and added-line whitespace pass. These
changes remain local to the development worktree and still require remote
Windows build/test verification. Full settings/profile binding, other remaining
native controls and GPU/vsync work remain unfinished.


The Windows `uilightpen.cpp` frontend now has a native AppKit implementation,
`lightpensettings_macos.mm`. The existing Input > Light Pen/Gun... menu command
opens Light Pen/Gun Configuration at its original canonical menu position.
The original explanation, gun/pen rows, Horizontal/Vertical columns and three
noise-mode labels are retained. The panel stages edits until OK; Cancel, window
close, parent close and application destruction discard pending changes.
Invalid input keeps the dialog open, identifies the offending field inline and
changes neither live settings nor the stored profile.

`lightpensettings.cpp` supplies platform-free settings snapshots, validation,
atomic application, labels and the original profile value exchange. Both native
and Windows dialogs use the same bounded signed-decimal parser: whitespace,
optional sign and the complete 32-bit signed range are accepted; empty text,
trailing characters and overflow are rejected. The original -64..64 spin limits
apply to the arrow controls, not to manual entry. A failed Windows edit also
leaves noise unchanged instead of applying that part of the dialog prematurely.

Native vertical arrows keep the original reversed direction, including repeated
steps away from either endpoint. Four fields have native accessibility labels.
OK commits the active field editor before parsing. The window fits the content
and expands for validation feedback so that the buttons stay visible. A pinned
application, parent-close observer and bounded lifetime timer keep modal cleanup
safe when the emulator closes. Panels-disabled embedding rejects the modal API
and disables its menu action while programmatic settings remain available.

The former light-pen section in `settingsinput.cpp` now delegates to the shared
exchange, preserving the original four Adjust X/Y 2 integer keys and string
Light Pen: Noise Mode encoding. Normal native lifetimes read and write these
values in the shared default profile, `Profiles\00000000`; the native registry
provider persists that tree through CFPreferences. Valid manual edits and
completed interactive calibration save the actual port state. Missing integer
entries preserve the current value and unknown noise names select None as on
Windows. Nonpersistent embedding neither restores nor saves these values.
No alternate NSUserDefaults encoding is introduced. Named-profile selection and
the full settings-host/category lifecycle are still separate unfinished work.

Six portable groups cover signed limits, atomic invalid input, snapshot/apply,
exact labels and shared profile round trips/fallbacks. Four native application
groups cover defaults, invalid modes, command/panel policy, active-tool
preservation, unchanged machine state, persist/recreate/embedding and calibrated
offset persistence. Three AppKit groups exercise actual control identities and
visible bounds, staging, reversed endpoint stepping, invalid-input feedback,
active field-editor commit, full-range OK, Cancel and parent/app lifetime exits.
All thirty-one selected groups pass, including the existing shared input settings,
calibration, mouse and pan/zoom regression groups.


The full native regression passes 3255 groups with zero failures. Standalone
AppKit smoke passes the actual Light Pen/Gun menu binding and availability,
argument rejection, typed settings apply/restore and machine-state preservation,
together with BASIC boot, pan/zoom, calibration, the canonical Windows menu and
all 129 packaged resources outside the checkout. The final package build reused
1123 objects and compiled one in twelve seconds (1124 total). Windows source
boundaries, MSBuild source/filter/PCH/FP consistency, shell syntax, line endings
and added-line whitespace pass. These changes remain local to the development
worktree; remote Windows build/test verification is still pending publication.

The complete native settings host remains unfinished. Its remaining work includes
host state/services for Input, View, adaptive VSync speed feedback and Debugging,
initialization order before profile application, and category/
profile lifecycle binding. The light-pen bridge currently uses profile 0 only;
when named profiles are connected, writes must go through the active Input
category rather than continuing to target that fixed profile. The native profile
selector and other unfinished frontend/GPU/vsync features remain part of the
full port objective.


Native fullscreen now has one application service shared by the existing View
menu/shortcut, the View.ToggleFullScreen command, debugger host and profile
exchange. It distinguishes the last requested mode from the actual native mode
and an in-flight transition. A request under a hidden or inactive window remains
deferred without showing the window. Once eligible, the controller uses actual
AppKit fullscreen/Spaces transitions. Repeated requests coalesce, and a reversal
waits until AppKit completes the current animation. The native green-button
notifications also update the requested state. Menu/caption state follows the
request; native mode remains separately observable.

`fullscreenstate.cpp` is a dependency-free state machine with portable tests.
It tracks requested/actual/transition target, delays ineligible requests,
accepts native user transitions and reconciles failures to the observed mode
without an automatic retry loop. `fullscreen_macos.mm` binds it to NSWindow
notifications while preserving the original native window delegate. The two
failure delegate methods in ATNativeUI forward a native notification. A bounded
watchdog covers a silent AppKit no-op. Appropriate existing fullscreen collection
behavior is preserved; changed capability bits are restored on detach.

Notification callbacks keep their state and callable alive through detach or
last-reference release. Generation/action tokens stop stale notifications and
queued toggles from affecting a replacement window. Follow-up toggles are queued
after the notification returns, including requests made from callbacks. A
fullscreen mode change clears mouse capture/drag while retaining the selected
display tool. Guest capture is unavailable during the native animation. No
machine reset, resume/pause or scheduler advance is part of this view operation.

The native bridge now uses ATSettingsExchangeFullscreenSession and the original
Display: Full screen Boolean in Profiles\00000000. Normal app lifetimes save
user requests/native changes, and failures reconcile that preference to native
state. Restoration does not write or display a hidden parent. Nonpersistent
embedding does not read or write this preference. Complete settings-host/profile
routing is still pending; named profiles must eventually use the active category
rather than this temporary default-profile binding.

Six portable groups cover deferral, duplicates, in-flight coalescing/reversal,
native changes, explicit retry after failure and independent instances. Three
native controller groups exercise controlled window notifications, both real
ATNativeUI failure delegate hooks, collection behavior, callback-owner release,
detach, stale events and reattachment during notification. Four application
groups cover defaults/tools/lifetime, profile encodings/malformed values/recreate/
embedding, commands and actual AppKit Spaces integration. The actual integration
requires Will/Did completion notifications from AppKit, reverses an entry while
it is running, repeats/coalesces requests, exits, and checks restored frame/client
sizes. Its two cycles cover both running and paused Atari state with unchanged
CPU PC, scheduler ticks, cold-start and run/pause flags.

All twenty-eight selected fullscreen/session/mouse/pan groups pass, followed by
a final four-group application check with the expanded running/paused case.
The full native regression passes 3268 groups with zero failures. Standalone
AppKit smoke verifies the actual fullscreen menu binding/checkmarks, command
arguments and deferred hidden requests without machine-state mutation, together
with BASIC boot, the canonical Windows menu and all 129 packaged resources
outside the checkout. The full app build reused 1052 objects and compiled 77 in
21 seconds (1129 total). The final runner-only rebuild reused 1091 objects and
compiled one in eight seconds (1092 runner objects). Windows boundaries, MSBuild
source/filter/PCH/FP consistency, shell syntax, line endings and added-line
whitespace pass. Changes are local; remote Windows verification awaits publication.

The remaining settings-host dependencies include the actual keyboard default/
custom mapping engine from Windows uikeyboard.cpp and its macOS physical-key
boundary, real raw-mouse behavior, View services, adaptive VSync and debugger
integration. Native text/IME delivery must remain intact when adding physical
mapping. Fullscreen resolution/refresh selection, the complete category/profile
lifecycle and other unfinished native UI/GPU work remain part of the full port.


The keyboard mapping engine from Windows `uikeyboard.cpp` is now shared in
`keyboardlayout.cpp`. Its natural/direct tables, modifier bit encoding, arrow
modes, console/Break mappings, optional 1200XL function keys and custom-map
sorting are retained. The Windows facade delegates to that same engine; its
accelerator/shortcut handling remains platform-specific. All five transferred
mapping arrays have been compared to the original Windows entries after
substituting equivalent numeric virtual-key constants.

`keyboardsettings.cpp` extracts the existing keyboard portion of the Input
profile exchange without changing its binary layout, eight option keys,
missing/invalid-value fallbacks or read limit below 64KiB. Both the shared Input
exchange and native application call it. Normal macOS application lifetimes use
Profiles\00000000; nonpersistent embedding skips both restore and save. This
remains a temporary default-profile adapter until the complete profile/category
host is connected.

The native keyboard driver translates Apple physical key codes to the shared
mapping engine and the existing input-map manager. Natural typing continues
through AppKit `interpretKeyEvents`/`NSTextInputClient`; direct/custom physical
mappings act before text interpretation. Raw and full-scan modes hold actual
POKEY matrix keys until their matching release. Cooked mode queues key presses.
Console button state is merged with joystick input by the application. Changes
of layout/options, loss of focus and teardown release held keys. Explicit cold
reset and computer-only cold reset honor the original Allow SHIFT option.

Text payloads carry physical origin only for a simple single-character commit
from the host view's current key-down interpretation. IME composition and
programmatic/multicharacter commits retain queued paste behavior, including
CRLF collapsing. They do not create a held key that would lack a physical
release event. Programmatic TypeText remains queued independently of raw mode.

Configure System now includes the original keyboard option labels for layout,
key press mode, arrow mode, reset Shift behavior, function keys, input-map
sharing and copying the default layout to Custom. These are native controls
rendered by the existing Configure System window; no new top-level menu is
introduced. The main menu continues to use the canonical Windows resource.
The custom layout editor remains visible but disabled while its native UI is
unfinished; importing/storing/using its original binary mappings is supported.


Twelve portable groups cover defaults/validation, exact natural/direct maps,
arrow modifiers, console/Break/F-key/keypad entries, the packed custom format,
lookup limits, independent instances and the original profile binary/options
exchange, malformed data, empty maps and callback preconditions. Fourteen native
groups cover actual AppKit input and POKEY behavior, cooked/raw/full-scan/custom
mappings, modifier/input-map sharing, console release, IME/programmatic paste,
options/commands without a reset, profile recreation/embedding, cold-reset Shift
policy and generated Configure System controls. The real application tests type
PRINT 2+2 through physical AppKit key events and require the answer 4 followed
by Ready. Duplicate commits from one held physical key do not leave a second
modifier-bearing entry; a consumer may detach from its console notification.

All forty-seven selected keyboard/settings/application/text/window groups pass.
The final release/lifetime/application check passes eight groups. The final
full native regression passes 3294 groups with zero failures. An intermittent
pan/zoom test activation failure was traced to queued deactivation from a prior
test; its bounded AppKit wait now reconciles actual application/key-window state
and retries the real activation request. All three pan/zoom groups and the final
full-process regression pass with this test synchronization change.

Standalone smoke passes the actual production keyboard menu bindings,
radio/check/enabled state, layout copying, malformed command arguments,
apply/restore and unchanged machine state. It also checks the canonical Windows
main menu, BASIC boot/input and all 129 packaged resources outside the checkout.
The initial app build reused 1051 objects and compiled 87 in 24 seconds (1138
total); the final application build reused 1136 and compiled two in ten seconds.
The final runner-only rebuild reused 1100 and compiled one in eight seconds
(1101 runner objects). ZIP CRC and executable permissions pass. Shared/Windows
boundaries, MSBuild source/filter/PCH/FP consistency, shell syntax, line endings
and added whitespace pass. Changes are local; remote Windows compilation/tests
of this version remain pending publication.

Remaining keyboard work includes the native custom-layout editor, shortcut/
accelerator integration, Caps Lock handling and less common host keys. The full
settings host still needs raw-mouse behavior, View/adaptive VSync and debugging
services, named-profile routing and the category/profile lifecycle. Fullscreen
resolution/refresh selection and the rest of the unfinished frontend/GPU work
remain part of the complete macOS port objective.


The custom keyboard mapping editor now has a shared model and .atkmap codec in
`keyboardcustomize.cpp`, extracted from Windows `uikeyboardcustomize.cpp`.
The complete 236-entry emulated-key catalog and its order match the Windows
source. The model handles case-insensitive name filtering, display sorting,
source-key replacement, multiple host keys for one target and full-width console
scan codes. The Windows dialog delegates to the same model/codec while retaining
its native controls, accelerator conversion, conflict prompts and file pickers.

The original .type=keymap JSON format, .comment, scancode/char/vk/modifiers
members, UTF encodings, printable-versus-numeric export, numeric sorting and
exact-duplicate removal are retained. Import stages a complete temporary map
before replacing the editor contents. The original 16MiB input limit, range
skipping and legacy value-conversion quirks remain compatible. Applying the
native map retains the existing default-profile limit below 64KiB; oversized
layouts show feedback instead of silently truncating entries.

Configure System > Keyboard > Customize layout opens the native AppKit editor
when Custom layout is selected and panels are allowed. Its original Emulated
Key/Search and Host Key Bindings controls, Character/Virtual Key capture,
Add/Remove, Clear, Import/Export, OK and Cancel are preserved. Edits remain staged
until OK; importing replaces the staged map, and exporting writes that staged
map. The main menu continues to use the unchanged canonical Windows resource.
The Windows blocked-key scanning tool remains disabled on macOS.

Native key capture uses the shared Apple-to-legacy-key translator, keeping
per-side input-map codes separate from generic virtual keys and extended-key
flags. Character/virtual conversion uses the current native input source.
Command stays reserved for application shortcuts. Caps Lock latch transitions
produce queued emulated key presses. Custom console/Break mappings use bounded
emulated-time pulses which merge with ordinarily held special keys and are
cancelled on option/map changes, focus release and detach. Real IME commits use
the selected cooked map without introducing a raw key that lacks key-up;
programmatic paste and TypeText retain their queued behavior.


The shared editor/codec adds nine portable groups. Five native editor groups
exercise availability/Cancel, actual virtual and character capture, IME BMP and
invalid commit handling, visible control bounds, Add/selection/remove/filter,
staged file export/import, malformed-file atomicity and parent close with a live
file sheet. Three native keyboard groups cover the expanded translator and
Caps Lock pulse/priority/lifetime; two application groups cover actual command
presentation/cancellation and real Caps/IME delivery into BASIC. Capture views
use direct local controller callbacks while modal, and the virtual binding view
is its own responder instead of relying on a read-only field editor.

The final fourteen native editor/input groups pass with zero failures, including
the final fixes to all previously failing cases in the forty-group development
series. The final full regression passes 3313 groups with zero failures.
The real application tests require two Caps Lock transitions mapped to B and a
custom IME commit mapped to C to produce BBC in BASIC without stuck raw keys.
Full-scan Break IRQ and console pulse overlap are observed through actual
emulated advancement. The standalone app smoke passes the actual production
command/menu availability checks, canonical Windows main menu, BASIC, and all
129 packaged resources outside the checkout.

The initial app build reused 1056 objects and compiled 86 in 24 seconds (1142
total). The final app build reused 1139 and compiled three in ten seconds.
ZIP CRC/executable permissions, shared Windows boundaries, MSBuild source/filter/
PCH consistency, shell syntax, CRLF and added-whitespace checks pass. These
changes remain local to the development worktree; remote Windows validation is
pending publication. The remaining keyboard work includes shortcut/accelerator
editing and the Windows blocked-key scanning frontend. Complete settings-host,
category/named-profile routing, raw-mouse/View/adaptive-VSync/debugging services,
fullscreen resolution/refresh selection and the other unfinished native UI/GPU
features remain part of the full macOS port objective.


Keyboard accelerator tables are now shared in `keyboardaccelerators.cpp`,
extracted from the remaining Windows `uikeyboard.cpp` implementation. The exact
46 default bindings, three contexts, conflict lookup, local/global fallback and
key-up consumption use the same code on Windows and macOS. Generic Dita
`accel.cpp` now lives in `src/Dita/source`, with a self-contained public header
and Windows project entries that disable the PCH for the shared source.

Accelerator deltas retain the original global `AccelTables3\\0..2` registry
layout, packed virtual-key/modifier names, command strings and empty deletion
markers. Loading stages a complete table and suppresses overridden base entries,
so repeated save/load cycles preserve a customized binding and deleted defaults.
Saving removes stale values under the actual enumerated registry names while
preserving unrelated values. New defaults remain available after an upgrade.

The native shortcut controller routes physical keys through the shared model
after input-map priority and before guest keyboard/IME mapping. Key-up first
releases input-map and guest state, then releases the recorded physical shortcut
using its original paired command even if modifiers or context changed. Focus
loss, keyboard/text-mode changes, table replacement and detach release held
shortcut pairs. Text/IME commits do not execute shortcuts. Command remains owned
by Cocoa menu equivalents. Existing native menu actions handle commands that
need application-owned panels; the application command router handles the core
emulator actions. Commands with unfinished native frontends still need their
individual ports; adding the tables does not implement those frontends.

Embedding hosts can copy/replace the accelerator model through the application
API and supply an optional guarded UI-command callback. Normal launches restore
and save the legacy accelerator delta keys; persistence-disabled embedding uses
independent in-memory defaults. The application no longer has a separate F5
reset path outside the shortcut table. The native shortcut editor and debugger
window key routing remain subsequent frontend work.


The latest local regression passes 3344 groups with zero failures, including all
31 new accelerator/table/native-application groups. Standalone smoke validates
BASIC, the canonical menu and 129 packaged resources outside the checkout.
The last application build reused 1147 of 1149 objects and compiled two in
12 seconds; the final runner-only test update reused 1111 objects and compiled
one in nine seconds. Source/filter/PCH consistency, portable platform boundaries,
original default-table equivalence, CRLF and added-whitespace checks pass.

This integration consolidates the preceding local boot, display, light-pen,
fullscreen and keyboard checkpoints into the repository. The canonical local
sources and build outputs are under the main checkout: `src/`,
`obj/macOS_arm64`, and `out/macOS_arm64`. Remote verification is provided by the
[Windows x64 workflow](https://github.com/michal-plechawski/maltirra/actions/workflows/windows-x64.yml)
and [macOS ARM64 workflow](https://github.com/michal-plechawski/maltirra/actions/workflows/macos-arm64.yml).


Remote Windows x64 validation of the consolidated checkpoint passes the release
build and all 3063 portable groups. Remote macOS validation exposed a modal
keyboard-editor sequencing issue: the test could select an older hidden editor
retained by a finishing sheet, repeat invalid imports while an alert was active,
and leave delayed callbacks for later tests. The driver now selects the current
visible modal editor and stages selection, import, normal sheet dismissal and
export across run-loop turns, with explicit diagnostics for each result.

Production sheet completions now check the identity of the sheet they own and
stop mutating controls when the editor is finishing or its window has gone.
Closing retains the sheet across completion callbacks and releases its state
ownership exactly once. A new regression closes only the editor with a pending
alert, leaves the emulator alive, drains completion and reopens the editor while
requiring the original map to remain unchanged. Test temporary URLs are removed
before their retained objects are released.

The follow-up full local regression passes 3345 groups with zero failures;
22 related native groups pass, followed by a final six-editor-group check after
the closing-sheet reference adjustment. Standalone smoke again passes the
production menu/BASIC checks and all 129 resources. The final incremental app
build reuses 1148 objects and compiles one in ten seconds. These follow-up changes
use the main checkout and its shared cache; the temporary development worktree
has been removed. GitHub Actions verifies the published revision on both
platforms through the workflow links above.


The keyboard-shortcut editor now has a native AppKit implementation at the
original Tools > Keyboard Shortcuts... menu command. This checkpoint starts
with the lower layers from Windows `Dita/source/w32accel.cpp`: accelerator
formatting is shared and the macOS key-name/character conversion adapter uses
the current TIS keyboard layout. Physical virtual-key mapping and the existing
custom keyboard-map editor use that same adapter.

The state from Windows `ATNativeUI/source/acceleditdialog.cpp` is now an owned,
platform-free model used by both native dialogs. Filtering, three-column sort
priority, table staging, exact-key conflict replacement across contexts and
Cancel/OK semantics have portable tests. Binding snapshots aliased input before
removing conflicts, and Windows list items own their displayed command names.
The SDK-free dialog declaration now lives under the shared include directory.

The native dialog keeps the original available/bound command lists, quick
search, Global/Display/Debugger contexts, key-up option, Next key capture,
Add/Remove, Reset to Defaults and confirmation prompts. Return and Escape are
captured when the shortcut field has focus; Tab and Shift-Tab navigate normally,
with one-shot Tab capture after Next key. Existing cooked bindings accept IME
commits and reject multi-character, non-BMP and unsupported physical keys.
Rejected capture clears the pending shortcut. Selecting an existing binding
also selects its command; an unbound preselected command remains editable.
Tables and action buttons have checked geometry at three window sizes.

The editor lists a static catalog of all 502 Windows command registrations,
including names absent from the default menu. A boundary-check script compares
that catalog with the eight Windows registration tables and their initializer
wiring. Catalog membership does not imply that all of those command handlers
have native implementations. Win32 accelerator-table handles and the separate
blocked-key scanner remain outside this checkpoint.

Application integration copies the active tables and commits only after OK,
using the existing `AccelTables3` persistence format. Cancel, hidden/embedded
applications, disabled panels, and parent closure leave the tables unchanged;
editing does not reset or advance the guest. The selected regression includes
56 portable/native groups covering these new layers and existing keyboard input
and custom-map behavior, all passing. The final incremental application build
reuses 1158 objects and compiles three in 11 seconds; the final runner-only test
update reuses 1123 objects and compiles one in nine seconds.

The final full local regression passes 3386 groups with zero failures. The
standalone application smoke test boots the bundled BASIC, validates the
canonical menu and verifies all 129 packaged resources outside the checkout.
The ZIP passes CRC validation and preserves its application executable bit.
Project/filter/NoPCH consistency, CRLF, added whitespace and Windows platform
boundaries also pass for this checkpoint.

Remote macOS 15 validation exposed a geometry-check difference: older AppKit
button frames include decorative shadows/focus margins that can overlap even
with an eight-point Auto Layout gap. The follow-up checks compare AppKit
alignment rectangles in content coordinates and require a positive gap, while
retaining frame-size and containment checks. Both legacy and overlay scroller
styles are exercised at the initial, minimum and enlarged content sizes.
The window now uses a content minimum of 850x470 so legacy scrollers have room;
the bound-command table supports horizontal scrolling and its last column is
verified reachable, including after widening a column. All 12 focused native
editor/application groups and standalone smoke with 129 resources pass locally.


Progress reporting now follows the next dependency chain from Windows: the
small `ATNativeUI/source/progress.cpp` parent stack and its SDK-free declaration
are shared, with a noncopyable scope that restores nested parents on unwind.
The existing core progress bridge adds a getter so embedding hosts can retain
their handler. Portable tests characterize forwarding, formatted descriptions,
RAII End, fallback execution and handled cancellation without a second run.

State from Windows `Altirra/source/uiprogress.cpp` is shared in
`uiprogressmodel.cpp`: owned descriptions/status, clamping, 16-bit control-range
scaling, the 100ms update gate including uint32 clock wrap, literal status
replacement, cancellation, and the worker/UI mailbox. Worker updates coalesce
outside their mutex, snapshots own their strings, and status requests are
consumed once. Fractional progress maps to the original 0..4096 range, with
negative/NaN indeterminate and positive infinity clamped. The model and tests
use precise floating-point behavior under MSVC. The Windows control now passes
4096 directly as the maximum for
[PBM_SETRANGE32](https://learn.microsoft.com/en-us/windows/win32/controls/pbm-setrange32).

Review of worker delivery also exposed a Windows dialog queue race: producers
locked the posted-call list while the UI drained it without that lock. The new
shared `postedcalls.cpp` dequeues under the same mutex and releases replaced
captures and invokes callbacks outside it. Both Windows enqueue overloads now
use RAII locking. Portable tests exercise FIFO/ownership, reentrant destruction,
exceptions, and simultaneous producers/draining with bounded handshakes.

`uiprogress_macos.mm` implements the complete core progress-handler contract
with an AppKit panel named Altirra Status, native progress indicator, status and
Cancel. It prefers a parent sheet and supports an existing modal session;
explicit parents remain retained across Reset/reuse. Nested synchronous Begin
suppresses inner updates, while cooperative cancellation unwinds the caller.
Background callbacks run once on a worker, with main-thread UI and a joined
lifetime on success, cancellation and visible errors. A handled cancellation
returns true to the core bridge so it cannot rerun the callback as fallback.

The native message pump distinguishes sheets from modal sessions and drains a
bounded batch of run-loop sources. A second turn is required when AppKit stops
the first while presenting/ending a sheet; a regression requires a due timer
to run during a synchronous Update. Throttling still avoids pumping for every
cassette chunk. Worker status requests remain throttled to 100ms and all clocks
used for progress throttling are monotonic.

The application installs its lazily owned handler only for outer operations of
a visible, panel-enabled app with no host handler. It restores the prior handler
and parent before deferred destruction. Hidden/embedded apps and explicit host
handlers retain their behavior. Tests import real small CAS files, cancel before
media replacement, reopen after cancellation, close the parent during decoding,
and verify unchanged guest tick/PC/reset state plus nested-operation guards.
All 31 new portable/native groups pass locally. The final incremental build
reuses 1168 of 1171 objects and compiles three in 11 seconds.
