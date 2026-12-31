# Standalone Zeal UI examples

Each example is a separate CMake project. Copy the folder you want to build
into your workspace. With [ZDE](https://github.com/zoul0813/zeal-dev-environment)
installed, run these commands from that folder:

```sh
zde deps install zos zvb zui
zde cmake
```

## Suite theme demo

![ZUI demo with the suite theme, buttons, sample path and palette controls](../docs/images/workspace-buttons.png)

The [zuidemo project](zuidemo/) builds `build/zuidemo.bin`. Copy the binary
to your TF card. In ZShell, change to that directory and run `./zuidemo.bin`.
Press **F10** to open the menu, then use **Up / Down** and **Enter**
to choose **Edit Path**, **Switch Mode**, or **Options**. Press **Esc** to
cancel, **M** to switch bitmap modes, or **Q** to quit. Press **R** to see
how the pointer is clipped at the bottom-right edge.

The [demo source](zuidemo/main.c) passes `&zui_suite_theme` to `zui_init` and
uploads the preset's palette. Read the [forms guide](../docs/forms.md) to
see how the dialog controls are declared and connected to the keyboard.

## Custom theme example

![ZUI minimal example with a custom purple palette and green active button](../docs/images/custom-theme.png)

The [zuimin project](zuimin/) builds `build/zuimin.bin`. Copy the binary
to your TF card. In ZShell, change to that directory and run `./zuimin.bin`
to see two button styles. Press **Q** to quit.

The [minimal source](zuimin/main.c) defines its own palette and layout and
uses `ZUI_FONT5X7` for the font. Try changing its RGB565 colors and rebuilding.
This example needs only `ZUI::Core` and works with a core-only SDK.
