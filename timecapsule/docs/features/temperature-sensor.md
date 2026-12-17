# Temperature sensor (EMC1414)

## Purpose and scope

Both boards carry an SMSC (now Microchip) EMC1414: one temperature
diode inside the chip and three external ones. This page specifies a
driver that reports the four temperatures, exposes the chip's limits,
and reports limit crossings as they happen through the chip's ALERT#
output.

The same driver serves the EMC1412 (two channels) and EMC1413 (three),
which share the register map. Only the EMC1414 has been tested.

Left out: the extended temperature range, the chip's beta correction,
ideality and filter settings, the conversion rate, and THERM#. THERM#
goes to the fan controller, not to this driver.

## Hardware interface

The chip is at I2C address 0x7c on the SoC's I2C controller (see
`i2c-controller.md`). Every register is one byte, read and written with
a register number followed by the data.

Identification:

| Register | Meaning | Value read on both boards |
|---|---|---|
| 0xfd | product ID | 0x25 (EMC1414) |
| 0xfe | manufacturer ID | 0x5d (SMSC) |
| 0xff | revision | 0x04 |

Per channel: channel 0 is the internal diode, 1 to 3 the external ones.

| Channel | Temperature high byte | Temperature low byte | High limit | Low limit | THERM limit |
|---|---|---|---|---|---|
| 0 internal | 0x00 | 0x29 | 0x05 | 0x06 | 0x20 |
| 1 external 1 | 0x01 | 0x10 | 0x07 | 0x08 | 0x19 |
| 2 external 2 | 0x23 | 0x24 | 0x15 | 0x16 | 0x1a |
| 3 external 3 | 0x2a | 0x2b | 0x2c | 0x2d | 0x30 |

Status registers. Reading one clears what it has latched:

| Register | Meaning |
|---|---|
| 0x02 | general status |
| 0x35 | high limit status: bit n = channel n above its high limit |
| 0x36 | low limit status: bit n = channel n below its low limit |
| 0x37 | THERM status: bit n = channel n above its THERM limit |

Configuration register 0x03 reads 0x00 on both boards. That selects the
default range, 0 to 127 °C, and ALERT# in latched interrupt mode. This
driver never writes it.

Temperature format, default range: the high byte is whole degrees
Celsius, unsigned. Bits 7 to 5 of the low byte are eighths of a degree;
bits 4 to 0 are not used.

    temperature (°C) = high + (low >> 5) / 8

Limit registers hold whole degrees, unsigned, 0 to 127.

The chip has no non-volatile memory: at power-on every limit is back to
its default. Measured on both boards: high 85 °C (0x55), low 0, THERM
85 °C (0x55) on every channel. Apple's firmware never changes them.

ALERT# is an open-drain, active-low output. In latched mode it goes low
when any channel crosses its high or low limit and stays low until the
status registers have been read. On both boards it is wired to ChipCommon
GPIO 1.

## Required behaviour

### Attach

1. Read 0xfd and 0xfe and report them. If the manufacturer is not 0x5d,
   report that, but carry on.
2. For each channel, read the high, low and THERM limits and keep them as
   the values found at attach. If a read fails, keep the power-on value
   instead (85, 0, 85).
3. Offer one temperature sensor per channel: 4 for the EMC1414, 3 for the
   EMC1413, 2 for the EMC1412, selected by the device tree's compatible
   string.
4. If the device tree gives an interrupt, set up ALERT# (below), then
   handle it once at once, to collect anything latched before attach.

### Reading a temperature

Read the channel's high byte, then its low byte, and convert as above.
If either read fails, report the sensor as invalid, not as 0.

### Limits

| Chip limit | Reported as |
|---|---|
| high | warning maximum |
| low | warning minimum, only when not 0 |
| THERM | critical maximum |

A low limit of 0, the power-on value, means "no lower limit" in practice,
so it is not reported.

To set a limit, convert to whole degrees, rounding toward zero, clamp to
0 to 127, and write the register. Then read the three status registers,
so ALERT# re-arms for the new limits.

"Restore" writes back the three limits found at attach, then reads the
status registers.

### ALERT#

On a falling edge of ALERT#:

1. Outside interrupt context, read 0x02, 0x35, 0x36 and 0x37. This also
   releases ALERT#.
2. For each channel the state is the first that applies: above THERM
   (0x37 bit set) = critical over; above high (0x35) = warning over;
   below low (0x36) = warning under; otherwise normal.
3. Hand each channel's state to the system's sensor framework at once,
   so listeners hear of a crossing without waiting for the next poll.
4. Log a line when a channel's state changes to anything but normal.

Several edges before the work runs need only one pass: the pass reads
the latest status anyway.

## Timing and ordering

- The chip converts continuously. With the power-on conversion rate
  (register 0x04 = 0x06) a new limit took effect within 2 seconds in the
  tests.
- Every access holds the I2C bus for its whole sequence: high byte and low
  byte of one reading, or the writes and status reads of one limit change.
- The ALERT# interrupt itself does no I2C: the bus can't be used from
  interrupt context. It queues the work and returns.

## Errors and recovery

| Failure | Result |
|---|---|
| Temperature read fails | that sensor invalid until the next good read |
| Limit read fails | that limit not reported this time |
| Limit write fails | nothing; the next read of the limits shows the chip's value |
| ID reads fail at attach | IDs reported as 0, manufacturer mismatch reported; attach continues |
| No interrupt, or it can't be set up | ALERT# not used; limit states come only from the framework's own polling |

A dead bus shows as every sensor invalid. The driver can't recover the
bus: see `i2c-controller.md`.

## External interface

Device tree, under the I2C controller's node:

```dts
temperature-sensor@7c {
	compatible = "smsc,emc1414";	/* or smsc,emc1413, smsc,emc1412 */
	reg = <0x7c>;
	/* optional: ALERT#, active low, latched until the status is read */
	interrupts-extended = <&chipcommon 1 IRQ_TYPE_EDGE_FALLING>;
};
```

The driver attaches only through the compatible string. It does not
probe addresses.

What the user sees, in NetBSD:

```
emctemp0 at iic0 addr 0x7c: EMC141x temperature sensor, 4 channels (product 0x25, mfr 0x5d)
emctemp0: ALERT# on chipcommon gpio 1
```

Four `envstat` sensors named internal, external1, external2 and external3
(a board's `envsys.conf` may rename them), each with WarnMax, CritMax and,
when set, WarnMin. A crossing logs, for example,
`emctemp0: internal: high limit exceeded (ALERT#)`, with the driver's
channel name even when `envsys.conf` renamed the sensor.

## Conformance tests

Setup: a unit running the kernel, a raw I2C tool as for the controller's
tests, and the sensor framework's command-line tool (NetBSD `envstat`).
The tests change only channel 0's high and low limits and restore them.
They leave the THERM limits alone, so the fan's over-temperature path is
not triggered.

| # | Steps | Expected |
|---|---|---|
| 1 | Boot | attach line with product 0x25, manufacturer 0x5d; ALERT# set up |
| 2 | Read each channel through the framework | 10 to 90 °C |
| 3 | For each channel: framework reading, then the registers, then the framework again | the register value lies between the two readings, ±0.25 °C |
| 4 | Set channel 0's warning maximum to 20 °C | register 0x05 = 0x14 |
| 5 | Wait 2 s | log: internal, high limit exceeded |
| 6 | Restore | register 0x05 back to its attach value |
| 7 | Set channel 0's warning minimum to 100 °C | register 0x06 = 0x64 |
| 8 | Wait 2 s | log: internal, low limit exceeded |
| 9 | Restore | register 0x06 back to its attach value |

Example: `tools/emctemp_conformance.sh` in the development notes
repository. All nine passed on the Time Capsule on 2026-12-17.

## Sources and confidence

| Fact | Source | Licence | Public |
|---|---|---|---|
| Register map, temperature and limit formats, status registers, ALERT# behaviour | Microchip EMC1412 and EMC1413/EMC1414 data sheets | vendor documents | yes |
| Register map | confirmed by reads on both boards (HARDWARE.md) and by the conformance tests | measurement | yes |
| IDs 0x25 / 0x5d / 0x04, configuration 0x00, power-on limits | register reads on both boards, stock firmware and ours | measurement | yes |
| ALERT# on GPIO 1, THERM# on GPIO 19 | measured on the J28E (THERMAL.md) | measurement | yes |
| Limit change takes effect within 2 s | conformance tests 5 and 8 | measurement | yes |

Linux's `emc1403.c` (GPL-2.0) has the same register map and was used to
check it. Nothing here depends on it.

## Known limits and open questions

- Only the default range (0 to 127 °C) is supported. Readings below 0 °C
  would show as 0.
- Limits are whole degrees; finer settings are rounded toward zero.
- The external diodes' locations come from Apple's thermal model (board
  ambient, power supply, 2.4 GHz radio, 5 GHz radio, in channel order).
  Only the power supply's is confirmed, by its pads on the power supply
  board.
- The EMC1412 and EMC1413 paths are untested.

## Example implementation

NetBSD: `sys/dev/i2c/emctemp.c`, device `emctemp`, `attach emctemp at
iic` in `files.i2c`.

- `emctemp_attach()`, `emctemp_refresh()`: attach and reading.
- `emctemp_get_limits()`, `emctemp_set_limits()`: the envsys limit hooks.
  `limits == NULL` means restore (`envstat -S`).
- `emctemp_alert_intr()` queues `emctemp_alert_work()` on a workqueue;
  only one item is queued at a time. The work calls
  `sysmon_envsys_sensor_event()` for each channel.
- The ALERT# code is under `#ifdef FDT` and used only when the device came
  from the device tree.
- Choices left free: the workqueue (any context that may sleep would do),
  and logging only on state changes.
