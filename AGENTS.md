This is a Blood workspace: `lib` (package `gamepad`) and `cli` (package `gamepad_cli`).

- Everything is in English: code, comments, messages and docs.
- Run `blood guide` for syntax and `blood guide std` for the standard library.
- Run `blood check`, `blood lint`, `blood test` and `scripts/test-vm.sh` after edits.
- `scripts/test-vm.sh` plugs simulated controllers into a virtual machine. Never load kernel modules
  or create devices on the computer itself.
- "Changing it" in `README.md` says which file to edit for which change.
- Only `lib/kernel.blood` and `lib/gamepads.blood` make system calls. The rest is pure and has unit tests.
- Differences between controllers belong into `layout_for`, each with a comment and a test.
