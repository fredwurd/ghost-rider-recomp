# Upscalers and display output

## What this build does

The game renders its original PlayStation 2 framebuffer (up to 640x448). Ghost Rider Recomp presents that framebuffer with:

- Window sizes from 1280x720 to 3840x2160 (4K UHD), windowed or fullscreen.
- 16:9 widescreen output using either stretch (default, no black bars) or center crop, plus the original 4:3 shape and stretch-to-window.
- A host presentation cap of 30, 60, 120 or 144 fps, VSync on/off.
- Three OpenGL filters:
  - **Nearest** for sharp pixels.
  - **Bilinear** for smooth filtering.
  - **Bicubic + RCAS**: a two-pass spatial filter. Pass one upscales with a Catmull-Rom bicubic filter; pass two applies Robust Contrast Adaptive Sharpening (RCAS), derived from AMD FidelityFX FSR 1. The sharpness slider controls the RCAS strength.

The guest PS2 clock still runs at 60 Hz. The launcher's frame-rate option caps host presentation and does not change game logic speed.

## AMD FSR 4: not active in this build

FSR 4 is **not** implemented or enabled here. Reason:

- AMD's public FSR 4 upscaling path ships in the AMD FidelityFX SDK 2.4 as signed DLLs (`amd_fidelityfx_upscaler_dx12.dll` / `amd_fidelityfx_upscaler_vk.dll`) and needs a Direct3D 12 or Vulkan present path, plus temporal data (motion vectors, depth, jitter) that this recomp's present path does not produce.
- Ghost Rider Recomp draws with OpenGL through raylib and presents one post-processed 2D framebuffer. Loading the signed DLLs here would not make FSR 4 work.
- The in-game launcher and the RecompLauncher manifest say this plainly instead of showing a switch that does nothing.

Adding real FSR 4 later requires a D3D12 or Vulkan backend, per-frame depth/motion-vector output, and redistributing AMD's signed SDK files under AMD's license. Bicubic + RCAS is labeled as a spatial filter everywhere and is never called FSR 4.

## NVIDIA DLSS 5: not available

DLSS 5 is **not** implemented. Reason:

- DLSS 5 is partner-only. There is no public SDK download this project can use, and it requires NVIDIA RTX 50-series hardware with Direct3D 12 or Vulkan.
- The build machine for this release has an AMD GPU, so DLSS 5 could not be run or tested even with an SDK.

The Upscalers tab shows the detected GPU and reports DLSS 5 as unavailable in this build. It never shows a fake DLSS toggle.

## Fullscreen, 4K, HDR and screenshots

- **Fullscreen** (`F11` while playing, or the Fullscreen switch in the Video tab) switches to the monitor's native video mode: 3840x2160 on a 4K display, 1920x1080 on a 1080p display. Switching back restores the window resolution picked in the Video tab.
- **Windowed sizes** larger than the desktop work area scale down to fit, keeping the aspect ratio. For example, 3840x2160 windowed on a 3840x2160 display becomes 3598x2024 so the title bar and lower edge stay on screen. Use Fullscreen to fill a 4K display at 3840x2160.
- **Checked on the build machine** (AMD Radeon RX 7900 XTX, 3840x2160 at 150% Windows scaling): 4K fullscreen filled the screen and held 60 guest fps / 60 host fps; returning to windowed gave a centered 1924x1127 window for the 1920x1080 preset.
- **HDR note:** the build machine has Windows HDR (Advanced Color) enabled on this display. Fullscreen captures there looked darker and more saturated than windowed mode, while windowed mode and the raw framebuffer pixels had the expected colors. This build presents SDR output through OpenGL. If fullscreen looks too dark on your HDR display, turn HDR off for the display or use a windowed size.
- **Screenshots** (`F12` while playing) are written to `{data}/screenshots/screenshot_YYYYMMDD_HHMMSS.png` at the real framebuffer size: 3840x2160 in 4K fullscreen and 1920x1080 in a 1080p window. Raylib's own `F12` handler also drops a `screenshotNNN.png` in the working directory; ignore or delete it.

## Choosing the best picture

1. Open the launcher with `F1`, `Esc` or controller Select.
2. Go to **Video**.
3. Choose **3840 x 2160 (4K UHD)** (or 1440p / 1080p), **16:9 stretch**, **60 fps**, VSync on.
4. Choose **Bicubic + RCAS sharpening**. Adjust **RCAS sharpening** to taste (default 35%).
5. Close the launcher with `F1` / `Esc`; the game resumes.

The same options are available from RecompLauncher's game settings through `recomplauncher.json`.
