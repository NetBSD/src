# I2C controller

## Purpose and scope

The SoC's I2C controller is the board's only path to its real-time clock,
temperature sensor and, on the Time Capsule, the accelerometer. This page
specifies a polled master driver for it.

Left out: the controller's slave mode, its interrupts, bit-bang mode, SMBus
packet error checking (PEC), clock rates other than 100 and 400 kHz,
10-bit addresses, and the quick command with the read bit (see Required
behaviour for why).

## Hardware interface

The BCM53018 has one iProc I2C (SMBus) controller. The board's devices are
on it:

| Address | Device | Time Capsule (J28) | AirPort Extreme (J28E) |
|---|---|---|---|
| 0x1d | ST LIS3DSH accelerometer | fitted | not fitted |
| 0x68 | DS1307 real-time clock | fitted | fitted |
| 0x7c | SMSC EMC1414 temperature sensor | fitted | fitted |

Nothing else answers on either board. The controller's registers are at
physical address 0x18009000, 0x50 bytes. All registers are 32 bits wide.
Only the registers and fields below are used. Bits not listed are left as
they are (read-modify-write) or written as 0 where a whole register is
written.

| Offset | Register | Field | Bits | Use |
|---|---|---|---|---|
| 0x00 | CFG | RST | 31 | 1 = controller held in reset |
| | | SMBEN | 30 | 1 = controller enabled |
| 0x04 | TIMGCFG | MODE400 | 31 | 0 = 100 kHz, 1 = 400 kHz |
| 0x0c | MSTRFIFOCTL | MSTRRXFIFOFLSH | 31 | write 1: empty the master RX FIFO |
| | | MSTRTXFIFOFLSH | 30 | write 1: empty the master TX FIFO |
| 0x30 | MSTRCMD | MSTRSTARTBUSYCMD | 31 | write 1: start; reads 1 until done |
| | | MSTRSTS | 27:25 | how the last transaction ended, below |
| | | MSTRSMBUSPROTO | 12:9 | protocol number, below |
| | | MSTRRDBYTECNT | 7:0 | number of bytes to read |
| 0x38 | EVTEN | (all) | 31:0 | event (interrupt) enables; written 0 |
| 0x3c | EVTSTS | (all) | 31:0 | event status, write 1 to clear |
| 0x40 | MSTRDATAWR | MSTRWRSTS | 31 | 1 = this is the transaction's last byte |
| | | data | 7:0 | one byte into the TX FIFO |
| 0x44 | MSTRDATARD | data | 7:0 | one byte out of the RX FIFO |

MSTRSTS values:

| Value | Meaning |
|---|---|
| 0 | success |
| 1 | lost arbitration |
| 2 | NACK on the first byte (the address) |
| 3 | NACK on a later byte |
| 4 | SMBus timeout (TTIMEOUT) exceeded |
| 5 | transmit TLOW MEXT exceeded |
| 6 | receive TLOW MEXT exceeded |
| 7 | not defined |

Protocol numbers used: 0 = quick command, 7 = block write, 8 = block read,
10 = block write-block read process call. The controller defines 1 to 6
and 9 as well (send byte, receive byte, write byte, read byte, write word,
read word, process call); this implementation does not use them.

At most 63 entries of each FIFO can be used in one transaction. A read of
64 bytes stalls the controller until the timeout; 63 work. An address byte
takes one TX FIFO entry.

## Required behaviour

### Initialisation

1. Read CFG, set RST and clear SMBEN, write it back.
2. Wait at least 100 µs.
3. Clear RST, write CFG.
4. Write MSTRRXFIFOFLSH and MSTRTXFIFOFLSH to MSTRFIFOCTL.
5. Set SMBEN in CFG.
6. Wait at least 50 µs.
7. Set or clear MODE400 in TIMGCFG for the bus speed. Keep the other bits.
8. Write 0 to EVTEN. Read EVTSTS and write the value back to clear it.

The speed comes from the device tree, below. Any value of 400000 or more
selects 400 kHz; anything else, or no value, selects 100 kHz.

### One transaction

The address byte is the 7-bit address shifted left by one, with bit 0 = 1
for a read and 0 for a write. "Mark" means setting MSTRWRSTS in the same
write to MSTRDATAWR.

1. If MSTRSTARTBUSYCMD reads 1, wait for it to clear (see Timing). If it
   does not, initialise the controller and check again; still busy: fail
   with "busy".
2. Flush both FIFOs (MSTRFIFOCTL, as in initialisation step 4).
3. Fill the TX FIFO and choose the protocol from the operation:

   | Operation | TX FIFO contents | Protocol | MSTRRDBYTECNT |
   |---|---|---|---|
   | write N > 0 bytes | address(W), N bytes, last one marked | 7 | 0 |
   | write 0 bytes (quick) | address(W) | 0 | 0 |
   | write C > 0 bytes, then read N > 0 bytes with a repeated start | address(W), C bytes, address(R) marked | 10 | N |
   | read N > 0 bytes | address(R) | 8 | N |

   The controller sends the TX FIFO as it is. Protocol 7 adds no byte count
   and protocol 10 none either: the bytes on the bus are the address bytes
   and data written to the FIFO, in order. A caller that wants an SMBus block
   transfer puts the count byte in the data itself.
4. Write the protocol, MSTRRDBYTECNT and MSTRSTARTBUSYCMD = 1 to MSTRCMD in
   one write.
5. Poll MSTRCMD until MSTRSTARTBUSYCMD reads 0.
6. Read MSTRSTS from that same value. On 0, for a read, read MSTRDATARD N
   times; bits 7:0 are the bytes in bus order.

Limits that follow from the 63 usable FIFO entries:

| Operation | Limit |
|---|---|
| write | 62 bytes (plus the address) |
| write then read | 61 bytes written, 63 read |
| read | 63 bytes |

A request over a limit fails with "invalid argument" before anything is put
on the bus. An address above 0x7f, or an operation that does not end with
a stop condition, fails with "not supported" (every transaction here ends
with one).

**No quick command with the read bit.** It fails with "not supported" and
nothing goes on the bus. A device that acknowledges a read address starts
sending its first data byte at once. If that byte's first bit is 0, the
device holds SDA low, the controller cannot send its stop condition, and
the bus hangs: measured with the DS1307, whose first byte was 0x49. Use a
one-byte read instead where a device must be probed with a read.

## Timing and ordering

- Reset pulse: at least 100 µs (initialisation step 2).
- After enabling: at least 50 µs before the first transaction (step 6).
- Transaction timeout: the implementation polls MSTRSTARTBUSYCMD up to
  100,000 times with 1 µs between reads, which is at least 100 ms. The
  longest legal transaction, 64 bytes plus addresses at 100 kHz, takes about
  6 ms without clock stretching.
- Read the RX FIFO only after MSTRSTARTBUSYCMD has cleared. The whole read
  then sits in the FIFO, so no status per entry is needed.
- One transaction at a time. The driver does no locking of its own: the
  caller holds the bus (in NetBSD, `iic_acquire_bus`).

## Errors and recovery

| Detected by | Result | Recovery |
|---|---|---|
| MSTRSTS 1 | "try again" | flush both FIFOs |
| MSTRSTS 2 or 3 | "no device" | flush both FIFOs |
| MSTRSTS 4, 5 or 6 | "timed out" | flush both FIFOs |
| MSTRSTS 7 | "I/O error" | initialise the controller |
| MSTRSTARTBUSYCMD still 1 after the timeout | "timed out" | initialise the controller |
| busy before starting, and still busy after initialising | "busy" | none |

After every one of these the next transaction must work: a NACK from an
absent address must not leave the bus or the controller stuck. Measured:
NACKs, and a controller stalled by a 64-byte read, both recover this way.

Not recovered: a device holding SDA low. Initialising the controller does
not release a device's SDA, and does not even clear a master command left
pending by the hang (see Known limits).

## External interface

Device tree: the SoC's node, from Linux's `bcm5301x.dtsi`, used unchanged:

```dts
i2c0: i2c@18009000 {
	compatible = "brcm,iproc-i2c";
	reg = <0x18009000 0x50>;
	interrupts = <GIC_SPI 89 IRQ_TYPE_LEVEL_HIGH>;
	#address-cells = <1>;
	#size-cells = <0>;
	clock-frequency = <100000>;
	status = "disabled";
};
```

The board file sets `status = "okay"` and lists the devices as child nodes.
`interrupts` is ignored: the driver polls. `clock-frequency` selects the
speed as described in Initialisation.

What the user sees: one attach line naming the speed, then the bus's
devices attaching below it. In NetBSD:

```
iproci2c0 at simplebus0: iProc I2C, 100000 Hz, polled
iic0 at iproci2c0: I2C bus
```

## Conformance tests

Setup: a unit running the kernel, reachable over SSH, and a tool that issues
one raw transfer at a time (NetBSD: the `I2C_IOCTL_EXEC` ioctl on
`/dev/iic0`). The writes go only to the DS1307's battery-backed RAM,
registers 0x08 to 0x3f, saved first and restored at the end. Tests of
limits and NACKs use address 0x50, where nothing answers on either board:
a limit not enforced shows up as "no device", never as a write.

| # | Steps | Expected |
|---|---|---|
| 1 | Boot | controller attaches at 100 kHz; RTC, temperature sensor and (Time Capsule) accelerometer attach |
| 2 | Read 1 byte after command 0xfd, 0xfe, 0xff from 0x7c | 0x25, 0x5d, 0x04 |
| 3 | Time Capsule: read 1 byte after command 0x0f from 0x1d | 0x3f |
| 4 | Read 8 bytes after command 0x00 from 0x68; read registers 3-6 one at a time | bytes 3-6 equal |
| 5 | Write 56 pattern bytes after command 0x08 to 0x68, read 56 back; twice, different patterns | equal both times |
| 6 | Write command 0x08 alone to 0x68, then read 1, 8 and 56 bytes with no command (resetting the pointer each time) | the RAM's bytes |
| 7 | Read 63 bytes after command 0x00 from 0x68 | bytes 8-62 equal the RAM |
| 8 | Quick write to 0x68 | success |
| 9 | Quick read to 0x68, then read 0x7c register 0xfe | "not supported", then 0x5d: the bus was not touched |
| 10 | Quick write, write, and read-after-command to 0x50 | "no device" each; a read of 0x7c works afterwards |
| 11 | To 0x50: write 62 bytes; write 63; read 63; read 64; read 63 after a command; read 64 after a command | "no device", "invalid argument", "no device", "invalid argument", "no device", "invalid argument" |
| 12 | 500 back-to-back 1-byte reads of 0x7c register 0xfe | all 0x5d |

Example: `tools/i2c_conformance.sh` in the development notes repository,
with `iictest` as the raw-transfer tool.

## Sources and confidence

| Fact | Source | Licence | Public |
|---|---|---|---|
| Register offsets, field positions, MSTRSTS codes, protocol numbers | Broadcom's iProc I2C driver in Trusted Firmware-A: `include/drivers/brcm/i2c/i2c_regs.h`, `drivers/brcm/i2c/i2c.c`, commit 1b491eead580 | BSD-3-Clause | yes |
| Initialisation order, 100 µs reset, 50 µs after enable | the same TF-A driver, `iproc_i2c_init()` | BSD-3-Clause | yes |
| Polling timeout of 100,000 × 1 µs | the same TF-A driver, `BUS_BUSY_COUNT` | BSD-3-Clause | yes |
| Protocol 7 sends the FIFO with no count added | TF-A writes the count byte into the FIFO itself for block write; confirmed by test 5 | BSD-3-Clause; measurement | yes |
| TX FIFO layout for protocol 10 (address(W), command, address(R) marked) | measured: tests 2-5 and 7 | measurement | yes |
| Protocol 8 reads MSTRRDBYTECNT bytes, with no count byte from the device | measured: test 6 | measurement | yes |
| 63 usable FIFO entries | RX: measured, a 64-byte read times out and 63 work (2026-12-17). TX: 58 entries measured (test 5); 63 assumed, as RX | measurement, assumption | yes |
| Quick read hangs the bus | measured 2026-12-16 with the DS1307: SDA held low, bus freed only by clocking SCL (bit-bang) or power-cycling the DS1307 | measurement | yes |
| Base address 0x18009000, size 0x50 | Linux `bcm5301x.dtsi` (used unchanged as an interface) and NetBSD `bcm53xx_reg.h` | GPL-2.0 / BSD | yes |
| Bus contents | bus scans of both boards, HARDWARE.md | measurement | yes |

An earlier version of this driver followed Linux's `i2c-bcm-iproc.c`
(GPL-2.0) for its register names and protocol mapping. That source is
replaced by the TF-A driver and the measurements above.

## Known limits and open questions

- 400 kHz is untested: both boards' device trees select 100 kHz.
- The TX FIFO is measured only to 58 entries. Testing 63 would need a
  device with more than 56 writable bytes in a row that can be safely
  overwritten; none on these boards has that.
- Recovering from a device that holds SDA low is not implemented. A bus
  clear works: in bit-bang mode (CFG bit 29; register 0x14 = SCL in,
  SCL output enable, SDA in, SDA output enable in bits 31 to 28, where
  enable 0 drives the line low), one or two SCL pulses released SDA, and
  a start then stop with SCL high freed the bus. But the controller kept
  the hung command: MSTRSTARTBUSYCMD read 0 while disabled and 1 again
  once re-enabled, through RST and through MSTRCMD bit 30 (abort, named
  in TF-A). Its next transaction hung the bus again. What resets the
  master state is unknown; a power cycle does.
- Transfers longer than the FIFO would need refilling it during the
  transaction. Nothing on these boards needs that.
- MSTRSTS 7 is not defined in any public source; it is treated as an
  unknown failure.

## Example implementation

NetBSD: `sys/arch/arm/broadcom/iproc_i2c.c`, device `iproci2c`, attached
from the device tree (`files.iproc`, included from `files.generic`).

- `iproci2c_init()`: initialisation, also used for recovery.
- `iproci2c_exec()`: one transaction, the `i2c_controller` `ic_exec` hook.
  NetBSD's `i2c_exec()` passes a command buffer and a data buffer; for a
  write the driver sends them back to back, for a read the command bytes
  become the write half of protocol 10.
- Errors map to errno: "try again" = `EAGAIN`, "no device" = `ENXIO`,
  "timed out" = `ETIMEDOUT`, "invalid argument" = `EINVAL`, "busy" =
  `EBUSY`, "I/O error" = `EIO`, and `ENOTSUP` for an operation without a
  stop or an address above 0x7f.
- Choices the specification leaves free: polling instead of interrupts,
  and reading the RX FIFO after the transaction instead of during it.
