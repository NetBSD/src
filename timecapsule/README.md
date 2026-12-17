# NetBSD for the AirPort Time Capsule

A fork of NetBSD 11 that runs on Apple's AirPort Time Capsule (J28, model A1470) and the
AirPort Extreme (J28E, model A1521), which is the same board without the disk and the
accelerometer. The goal is to keep these units useful after macOS drops AFP and the old
management software: SMB file sharing, including Time Machine, on an open system.

Status: setting up. No hardware support has been merged yet. See `docs/features/README.md`.

## Branches

| Branch | What it holds | Who uses it |
|---|---|---|
| `timecapsule-11` | Everything that works, on NetBSD 11. The default branch | Everyone: clone and build this |
| `netbsd-11` | Untouched upstream mirror | Merging NetBSD updates only. Do not build from it |
| `edwin-timecapsule-<series>` | One series in progress | Its author; deleted after merging |
| `edwin-<fix>` from `trunk` | A generic fix meant for upstream NetBSD | Upstream submission only |
| `trunk` | NetBSD-current | Base for upstream fixes |

Features are commits on `timecapsule-11`, not branches. Releases are tags such as `tc-11.1-1`,
each with a prebuilt netboot image and slot image attached.

## Building

Not available yet. `timecapsule/build.sh` will wrap NetBSD's own `build.sh` and cross-build from
macOS or Linux: toolchain, the `TIMECAPSULE_J28` kernel, userland, ramdisk and boot stub, ending
with a netboot image and a slot image. See `docs/BUILDING.md` once it exists.

## Documentation

- `docs/README.md`: where things are and how the documentation works
- `docs/features/`: one specification per feature, detailed enough to write your own
  implementation without reading this code
- `docs/history/`: dated lab notes, measurements and dead ends

## Licence

NetBSD's own licences apply to the tree. New code is under the 2-clause BSD licence. The Wi-Fi
open core (`sys/dev/pci/bwac`, when it arrives) is GPL-2.0 and is the one exception.
