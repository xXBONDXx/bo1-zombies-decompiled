# BO1 Zombies

Decompiled engine code for Black Ops 1 Zombies, so mods can change the engine itself, not just scripts and maps.

![](images/1.webp)

![](images/2.webp)

## Performance

What the engine now does on its own (the changed defaults reach a new config only: a saved `players\config.cfg`
keeps its values, so set them in the console as shown below):

| | before | now |
| --- | --- | --- |
| GPU on a laptop with two GPUs | could be the integrated one (the drivers' game profiles know BlackOps.exe, not BO1Zombies.exe) | the discrete one (NVIDIA Optimus / AMD PowerXpress exports); a choice in Windows' Graphics settings still wins |
| frame cap, `com_maxfps` | 85 | the monitor's refresh rate if above 85 Hz, else 85 (144 gives a 166 fps cap, as the limiter counts whole ms; v-sync holds it to 144) |
| full-screen refresh rate, `r_displayRefresh` | the lowest of at least 60 Hz | the desktop's |
| v-sync, `r_vsync 1` | one back buffer: a frame that misses a refresh waits for the next one (60 -> 30 fps for that frame) | `r_tripleBuffer 1`: a second back buffer, so the GPU starts the next frame at once |
| Windows power throttling | Windows decides | off for normal play (headless runs keep Windows' defaults) |

On an existing config, in the console (`~`):

```
seta com_maxfps 144
seta r_tripleBuffer 1
vid_restart
```

(`com_maxfps`: your monitor's refresh rate, or 0 for no cap.) For exclusive full screen (`r_fullscreen 1`), pick the
refresh rate in the options menu.

More quality for a GPU with headroom (each costs little on any GPU from the last ten years):

- `seta r_texFilterAnisoMin 16`: 16x anisotropic filtering on every mipmapped texture (1, the default, gives the
  textures that do not ask for more plain trilinear filtering).
- `seta r_aaSamples 4`, then `vid_restart`: 4x multisampling.

Triple buffering can add up to one frame of input latency while the GPU runs ahead of the display. `seta r_tripleBuffer 0`
and `vid_restart` give the retail v-sync back. In the borderless window (`Play.bat`), Windows composes every frame, so
`r_vsync 0` with `com_maxfps` at the refresh rate does not tear and has less latency.

To measure, add `+set bo1_frameperf 50` to the command line: every 5 s the console log (`console_mp.log`) gets a
`BO1_FRAMEPERF` line with the frame-time percentiles, the GPU time per frame and the slowest Present, and a frame that
takes longer than the value (50 ms) is reported on its own.

To build with whole-program optimization (less CPU time per frame, a much slower link), configure with
`-DBO1_LTCG=ON`.
