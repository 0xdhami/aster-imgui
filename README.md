# Aster

A standalone Dear ImGui interface for Windows. Rearrange the cards, resize the sidebar and toolbar, and try nine color themes over a lightning storm. Each preset tints the frosted glass, including detached panels and popups.

[![Aster with the Neutron profile](docs/aster.png)](docs/aster-preview.mp4?raw=true)

[Full menu preview](docs/aster-preview.mp4?raw=true) · [All nine glass presets](docs/glass-presets.mp4?raw=true) · [Panel resizing demo](docs/panel-resize.mp4?raw=true)

## Controls

| Action | How |
| --- | --- |
| Move a card | Drag its title or description to another position. The other cards move into place. |
| Resize a pair | Right-click either card to switch between two columns and stacked full-width cards. |
| Resize the tab | Open the three-dot menu and select **Expand cards** or **Compact cards**. |
| Reduce motion | Choose **Reduce motion** in the three-dot menu. The app uses the Windows animation preference at startup. |
| Pin a control | Drop the card on the sidebar, or open its details and click **Pin**. |
| Edit a control | Click a card or a pinned row. Click the switch to change just its state. |
| Change a binding | Click the key label and press a key. Backspace or Delete clears it. The gear selects Hold or Toggle. |
| Collapse or expand | Click the comet beside Aster. |
| Full left sidebar | Drag the Aster badge past the left edge and release. The panel sits flush against the menu and the cards use its full width. The three-dot menu also has **Full left sidebar**. |
| Dock inside | Drag the badge back inside the menu. Drop it in the top-left or top-right corner to place the sidebar beside the toolbar. |
| Resize the sidebar | Drag a vertical edge to change its width or fold it to icons. Pull the top or bottom edge inward for a shorter, centered panel. Pull outward for space for pins or full height. |
| Move the toolbar | Drag the gap next to Neutron to either side. Drag it back to the top to dock above the cards or inside the menu. |
| Resize the toolbar | Drag its ends to change its length. On a full-width bar, pull the upper edge up to reveal labels or down to hide them. |
| Restore the original layout | Choose **Reset layout** in the three-dot menu. |
| Show favorites | Star a card and click the star on the toolbar. |
| Change the theme | Click the moon, then select a swatch. |
| Change scale | Hold Ctrl and use the wheel, plus or minus. Ctrl+0 restores the default zoom. The window limits the maximum scale. |
| Move the menu | Drag the background or a gap between cards. |
| Window and exit | F11 switches between fullscreen and windowed modes. Escape closes the current popup, clears the favorites filter or exits. |

Controls store local state for the current session. The app has no game connection. Pages outside the recorded walkthrough use sample settings.

## Build

Use a Windows x64 machine with CMake 3.21 or newer, the Visual Studio Desktop development with C++ workload and a Windows SDK.

```powershell
cmake -S . -B build -A x64 -DASTER_TESTS=ON
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
.\build\Release\Aster.exe
```

The interaction tests cover panel grips, docking previews, full-height alignment at three window sizes, card resizing at 60, 120 and 240 Hz, interrupted transitions, reordering, color changes and popup controls.

The EXE embeds the fonts, icons and background. It can run outside the build directory.

## Capture and benchmark

```powershell
.\build\Release\Aster.exe --capture aster.png
.\build\Release\Aster.exe --benchmark timing.txt
```

The capture defaults to 1920 by 1080. Set `ASTER_WIDTH` and `ASTER_HEIGHT` to capture another size. The benchmark times 240 frames after warmup without presenting to the display. The interactive window uses synchronized presentation.

## Credits

- [Dear ImGui](vendor/imgui/LICENSE.txt) 1.91.9b with the Win32 and DirectX 11 backends.
- [Inter](assets/Inter-OFL.txt) in two weights, subset for this interface.
- Filled Remix Icon glyphs from the [ff0l icon library](https://ff0l.github.io/ff0l-icon-library/preview/), normalized and [packaged for the menu](assets/Remix-LICENSE.txt).
- The design follows the Aster reference recording. The supplied lightning photo is embedded in the executable.
