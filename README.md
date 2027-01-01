# blood-gamepad

[![Tests](https://github.com/JustAGuy3103/blood-gamepad/actions/workflows/test.yml/badge.svg)](https://github.com/JustAGuy3103/blood-gamepad/actions/workflows/test.yml)

Game controllers for [Blood](https://github.com/anomalyco/blood) programs on Linux: buttons, sticks,
triggers and vibration, without any C library.

- The same button names for Xbox, PlayStation, Nintendo and other controllers
- Plugging in and out while the program runs
- Sticks with a dead zone, triggers from 0 to 1
- Works without root rights for the person at the computer

## Library

```sh
blood pkg add github:JustAGuy3103/blood-gamepad --name gamepad --tag v0.1.0 --path lib --caps Clock,Fs --allow-ffi
```

```blood
namespace app

pub fn main() needs { std.sys.Fs, std.sys.Clock, std.sys.Stdio } {
    provide { gamepad.Kernel } {
        try {
            let pads = gamepad.open()?
            defer (move pads).close()
            let running = true
            while running {
                for event in pads.update() {
                    match event {
                        .Connected { name, .. } => std.sys.Stdio.eprintln("Hello $name"),
                        .Pressed { button: .South, .. } => std.sys.Stdio.eprintln("Jump!"),
                        .Pressed { button: .Start, .. } => running = false,
                        _ => {},
                    }
                }
                for pad in pads.pads {
                    if pad.left.x > 0.5 { std.sys.Stdio.eprintln("Running to the right") }
                }
                std.sys.Clock.sleep(std.time.millis(16))
            }
        } catch {
            gamepad.Error { message } => std.sys.Stdio.eprintln(message),
        }
    }
}
```

`provide { gamepad.Kernel }` allows the library to make its system calls. `pads.rumble(pad.id, 1.0, 0.5,
std.time.millis(300))` vibrates, and `pads.wait(...)` waits without using the processor.

## Command line

```sh
mkdir -p build && blood build gamepad_cli.main -o build/gamepad
```

```sh
build/gamepad list
build/gamepad watch
build/gamepad rumble 5 --ms 300
```

## Limits

- Tested with simulated controllers and a real Linux kernel, not yet with every real controller. If
  buttons are swapped on yours, please open an issue with the output of `gamepad watch`.
- Linux only. Controllers must be known to the kernel as such (`BTN_GAMEPAD`). Joysticks, steering
  wheels and very old controllers are not.
- Motion sensors, touchpads, lights, batteries and extra paddles are not supported.
- If a controller is missing, `Gamepads.unreadable` counts the devices this user must not read.
  Desktop systems allow controllers for the person at the computer, but not over SSH.

## Changing it

| Change | File |
| --- | --- |
| Support a controller that names its buttons differently | `layout_for` in `lib/layout.blood` |
| Add a button | `Button` in `lib/pad.blood` and `layout_for` |
| Dead zone and when a trigger counts as pressed | `settled` and `Pad.axis` in `lib/pad.blood` |
| Finding, reading, vibration | `lib/gamepads.blood` |
| Kernel numbers and system calls | `lib/kernel.blood` |
| A new version | `version` in both `package.blood` files and in `cli/main.blood`, `--tag` in this file, and an entry in `CHANGELOG.md` |
| Blood version | `toolchain` in `workspace.blood` |

## Tests

```sh
blood check && blood lint && blood test
scripts/test-vm.sh
```

The second command starts a small virtual machine with QEMU, plugs simulated controllers in and out
and compares what the program reports. It runs in about half a minute, needs no root rights and does not touch
the devices of your computer.

## Changes

[CHANGELOG.md](CHANGELOG.md) lists what changed in each version and what does not work.

## License

MIT, see [LICENSE](LICENSE).
