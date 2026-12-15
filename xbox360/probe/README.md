 # Xbox 360 diagnostic title

This target is a **toolchain and hardware smoke test**, not the Web Dashers game.

It checks XSDK startup, GPU/display initialization, frame presentation, controller input, and a read-back check of the resolved frame. It exits with the Back button. The build workflow uploads the resulting unsigned XEX as a GitHub Actions artifact.

## Build

The GitHub Actions workflow `.github/workflows/xbox360-xex.yml` builds XSDK and this title from source, then verifies that the XEX exists and is non-empty.

## Important scope boundary

A successful diagnostic XEX only proves that the Xbox 360 toolchain and basic title runtime work. It does not contain Web Dashers gameplay, assets, menus, physics, collision, audio, or the game renderer. Those subsystems must be ported and integrated separately before this repository can be described as a playable Web Dashers port.
