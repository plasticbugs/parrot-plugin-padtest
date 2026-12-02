Changes since 0.1.7:

- Shows Xbox 360, Xbox One and Series pads, and the Logitech F310 in either mode. The Xbox pad support is ported from OGX-Mini (MIT).
- Pads are now asked for their reports as often as they want to be asked, which got the Logitech F310 working on a hub. That's key 2 (EPX), now the default. Key 1 (SLOT) puts back the old way, to compare.
- New rows follow pad 1's USB transfers, to show where a pad's reports stop.
- A hub port that the hub keeps turning off is given up on instead of being tried again and again.
- HID pads are asked to send their state every 32 ms even when nothing changes, so a lost press or release is put right.
- The top line shows how long USB interrupts take.
- Fixes the stray lines and screen glitches on consoles without the Super Game Module.

Source: https://github.com/plasticbugs/parrot-plugin-padtest/tree/v0.1.10
