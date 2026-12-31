# Build the Zeal Editor Suite

![Zeal UI demo using the same theme as the editors](images/workspace-buttons.png)

## Install and build

The four editors use the same [Zeal Development Environment (ZDE)](https://github.com/zoul0813/zeal-dev-environment) commands. Run these from the checkout you want to build:

```sh
zde deps install zos zvb coreutils zgdk zui
zde cmake
```

| Editor | Executable |
|---|---|
| [Sprite Editor](https://github.com/zoul0813/zeal-sprite-editor) | `bin/zse.bin` |
| [Tilemap Editor](https://github.com/zoul0813/zeal-tilemap-editor) | `bin/ztme.bin` |
| [Font Editor](https://github.com/zoul0813/zeal-font-editor) | `bin/zfe.bin` |
| [Sound FX Editor](https://github.com/zoul0813/zeal-sound-editor) | `bin/zsfe.bin` |

ZDE installs ZUI from the Software Collection and sets `ZUI_PATH` for the build.
The editors use the `SuiteTheme`, `Dropdown`, and `Forms` SDK components.

## Update

From the editor checkout, pull the latest source, sync the dependencies, and rebuild:

```sh
git pull --ff-only
zde deps install zos zvb coreutils zgdk zui
zde cmake
```

Replace the executable on your TF card with the newly built copy from `bin/`.
