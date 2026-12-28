# Intel ICH AC'97 audio

This driver binds Intel ICH-compatible PCI AC'97 bus masters through newbus.
It uses the same `pc_miniport_t` operation table as Intel HDA, the common
port-class ring implementation, sysaudio endpoints, and LibAudio. It has no
private playback syscall or alternate DMA allocator.

## Controller and codec support

The PCI match table contains Intel vendor `8086`, device IDs `2415`, `2425`,
`2445`, `2485`, `24c5`, `24d5`, `25a6`, `266e`, and `27de`. This includes
the `8086:2415` controller emulated by QEMU and VirtualBox. The table describes
register compatibility, not a list of hardware on which this implementation
has been tested. VIA, SiS, and other incompatible AC'97 transports do not match.

The driver uses NAM/NABM I/O BAR0/BAR1, or MMIO BAR2/BAR3 when the I/O pair is
unavailable. It requires PCI D0 and discovers the primary codec through AC-link
reset, codec-ready status, the codec semaphore, and vendor/capability registers.
Missing codecs, read timeouts, and failed resets abort attachment.

Supported streams are signed little-endian 16-bit stereo PCM. Codecs without
VRA use 48000 Hz. VRA codecs accept 8000 through 48000 Hz subject to actual
sample-rate register readback; an unsupported rate is rejected. No resampling
is hidden in the driver. Multichannel output, S/PDIF, secondary codecs, the
dedicated mono microphone DMA engine, and D3 suspend/resume are not implemented.
The microphone endpoint records through the stereo PCM ADC instead.

## Endpoints

For controller `ac970`, sysaudio publishes:

| Endpoint | Direction | Hardware path |
| --- | --- | --- |
| `ac970-playback-pin0` | Output | Front stereo DAC / PCM OUT |
| `ac970-linein-pin0` | Input | Line input / PCM IN |
| `ac970-mic-pin0` | Input | Microphone input / PCM IN |

Each endpoint lives below `/Entity/Interface/Audio/`. One playback stream and
one capture stream can run simultaneously. Line input and microphone share the
PCM IN engine: opening the second hardware stream returns busy. An open stream
handle acquires hardware lazily on its first start, read, write, or buffer query.
Closing an unrelated endpoint cannot relocate another stream's port slot.

Use `audioEnumerate()` and `audioOpen()` as with HDA. Set the format before
starting. Applications may fill playback data before starting, pause/resume
without resetting the ring, and stop to drain queued playback. Closing a running
stream aborts it; closing after a draining stop leaves the port to finish it.
`audioRead()` requires the capture stream to be started. Transfers should contain
whole PCM frames. `audioGetBufferInfo()`, `audioBytesFree()`, and
`audioBytesAvailable()` report the common ring's actual byte counts.

For example, play an existing stereo PCM16 WAV using:

```
wavplay /path/to/your.wav ac970-playback-pin0
```

## Mixer

`audioGetMixer()` and `audioSetMixer()` use `audio_mixer_control_t`:
`id`, `left`, `right`, and `flags`. Normal gains are linear Q15, with
`AUDIO_VOLUME_UNITY` meaning 0 dB, rounded to the nearest hardware step.
`AUDIO_MIXER_MUTE` mutes a control without discarding its selected gain.
These controls belong to the shared codec; setting them requires privilege.

Supported IDs are `AUDIO_MIXER_MASTER`, `AUDIO_MIXER_PCM`, `AUDIO_MIXER_LINE`,
`AUDIO_MIXER_MIC`, `AUDIO_MIXER_RECORD`, `AUDIO_MIXER_MIC_BOOST`, and optional
`AUDIO_MIXER_HEADPHONE`. Microphone gain is mono, so L/R must match. MIC_BOOST
uses matching boolean L/R values and zero flags. The returned gain reflects
hardware quantization and limits; record gain cannot attenuate below 0 dB.
Mute is global to the register, not independent for each channel.

Analog input monitoring is muted at startup to avoid feedback. Selecting an
input endpoint chooses the ADC source without enabling analog monitoring.
Per-stream `audioSetVolume()` remains software gain, including on captured
samples, and does not change another application's hardware mixer settings.

## DMA, interrupts, and lifetime

Each engine owns a 32-entry, 16-byte-aligned BDL and a 64 KiB coherent ring,
allocated through `mm/dma` with a 32-bit physical address ceiling. Descriptors
contain 2048 bytes each; ICH lengths count 16-bit samples. An exhausted output
list uses silence (`BUP` clear).

The shared IRQ handler only acknowledges status and queues deferred work.
The timer also queues work, allowing operation if IRQ setup is unavailable.
The worker samples CIV/PICB consistently, updates a monotonic byte position,
processes the common rings, and then extends LVI. The finite valid-descriptor
window bounds progress even if servicing is delayed, so a complete wrap is
not silently mistaken for no progress. A one-period margin keeps software
recovery away from the active DMA cursor. Consumed output is silenced; capture
overrun discards the oldest data while preserving hardware byte order.

Initial channel setup runs after `pci_dma_quiesce()` with PCI bus mastering
disabled: clear RPBM, assert RR, and wait for RR to clear. It does not require
a DCH stop acknowledgment before establishing the channel's reset state.
For owned streams, STOP waits for DCH, and subsequent resets retain that stop
check. A failed stop/reset fences PCI bus mastering before any DMA backing can
be freed. Deferred callbacks
are drained before controller teardown, outside spin locks. Detach refuses open
endpoint/stream handles and pending playback drains. The shutdown method stops
all three hardware engines and fences bus mastering. The build-time
`[audio.ac97] enabled` option is independent of `[audio.hda] enabled`.

## Validation status

Compilation and static analysis are permitted by the repository's current
development rules; emulator and hardware execution are not. Runtime behavior
still needs validation on the target machine. In particular, check stereo
playback at 48000 and 44100 Hz, pause/resume, repeated open/close, concurrent
playback/capture, both input sources, mixer readback, delayed servicing, and
refusal to detach a busy controller. VirtualBox must have audio output and,
for recording, audio input enabled with its controller set to ICH AC97.
