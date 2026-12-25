# Zeal UI library — preview slice

The Zeal editor suite uses the sprite editor as its visual reference. Sprite
conversion must preserve native RGB pixels; font and tilemap may adopt the
shared look without altering controls, formats or capacity. See the approved
LAB-84 plan (revision 3).

The caller supplies the renderer (including VRAM mapping and stride), a
scanline buffer and a read-only theme. A missing theme or viewport variant
is an error. The core does not own VideoBoard or MMU state. The suite preset
will be a separate optional artifact pinned by all three editors. Native
layout targets are 256×240 mode 2 and 320×200 mode 3.

This is an early source slice, not a native preview or converted editor. Run
`sh tests/host.sh` for the renderer-contract check on a C99 host. Native
verification uses `zde --no-tty cmake` and the stock SDCC SDK.
