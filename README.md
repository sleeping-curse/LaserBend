# LaserBend

**A real-time pitch-bending effect for guitar.**

LaserBend is a JUCE-based audio plugin combining pitch detection, transient detection and real-time pitch shifting to create expressive pitch-bend effects.

## Features

- Real-time pitch shifting.
- Automatic attack detection.
- Configurable upward and downward pitch bends.
- Adjustable bend range and transition time.
- Stereo audio processing.
- VST3 and standalone formats.

## Controls

| Parameter | Description | Range |
|---|---|---|
| Pitch Shift | Static transposition | -2 OCT / ORIGINAL / +2 OCT |
| Direction | Bend direction | DOWN / UP |
| Amount | Bend range | 0–36 semitones |
| Time | Time to reach the target pitch | 10–5000 ms |

### Default settings

- Pitch Shift: ORIGINAL
- Direction: DOWN
- Amount: 12 semitones
- Time: 300 ms

## Requirements

- Windows 64-bit
- VST3-compatible host for the plugin version

## Building from source

LaserBend is built with JUCE and Visual Studio.

Open `LaserBend.jucer` with Projucer, generate the Visual Studio project and build the desired configuration.

## License

GNU Affero General Public License v3.0 (AGPL-3.0).

See [LICENSE](LICENSE) for details.

---

**Sleeping Curse FX**