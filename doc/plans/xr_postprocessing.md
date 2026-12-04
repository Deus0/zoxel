# XR post processing

Deferred 2026-12-01: other XR issues come first. This records how rendering and screenshots work now, and a plan for
when this is picked up. Start with Camera Outlines; do not turn on the whole desktop post stack as part of that change.

## Now

- `xr_render_system` (src/xr/fun/runtime.c) locates the eyes, acquires an output with `eye_begin`, calls
  `xr_render_eye`, then submits/releases it with `eye_end`.
- `xr_render_eye` (src/xr/fun/eye_render.c) draws into whatever is bound: a headset's swapchain image, or half the
  simulator's window. There is no eye render texture or post pass. Its order is world, eyelids, then 3D ui. The lids
  must stay behind the ui (the loading label is visible when they shut).
- The XR camera deliberately has no render texture (src/xr/pre/camera.c). PostProcessing, Camera Outlines, Tonemap and
  Bloom are greyed in XR (src/rendering/cameras/post_processing/eve/_.c).
- Desktop's render cameras have an fbo, colour texture, sampled depth and an RG32UI outline mask. Outlined models write
  the mask while `render_outlines` is on (src/rendering/cameras/sys/render3.c). The canvas's render texture then runs
  `render_texture_post` and `render_texture_outlines` (src/rendering/cameras/post_processing/fun).
- The outline pass is `outline()` in res/shaders/render_texture_rgb.frag and _rgba.frag. Its near, far and width come
  from the normal camera's ProjectionMatrix, FieldOfView and TextureSize
  (src/rendering/cameras/post_processing/fun/outlines.c). An XR eye instead has its own asymmetric projection, near
  0.01 and far 800; the shared XR camera's culling projection is not a substitute.
- The design and desktop implementation are in [Outlines](outlines.md); its remaining coverage list includes XR.
  doc/todo.md has the deferred XR outline item.

## Screenshots and tests

No headset screenshot path is needed. Tests set `zox_screenshot_request` with `zox_tst_path(...)`, and
`app_gpu_end_system` (src/apps/sdl/fun/opengl.c) saves the completed window at the end of that frame and clears the
request. A `.ppm` is written for pixel checks, with a `.png` beside it.

`--xr-sim` draws both eyes side by side, normally 1440x720. `tst xr_sim_eyes` (src/xr/tst/sim.c) requests
`tst/xr_sim_eyes/xr_sim.ppm`, reads it back, and checks both halves drew, the ground is upright, and the eyes differ by
parallax. Other XR tests use the same request; `zox_tst_xr_eyes_screenshot` (src/xr/tst/eyes.c) writes named views to
`tst/<test>/xr_eyes/`.

A new outline test can therefore use the ordinary screenshot hook and inspect each half independently.

## Recommendation

Keep the screen-space outline implementation. When outlines are on, draw an eye into an offscreen colour/depth/mask
target, run the existing outline shader with that eye's projection, and blit the result to its acquired swapchain image.
When outlines are off or unsupported, keep today's direct render: no target and no extra pass.

Do not route XR through the desktop canvas/ui system, and do not switch to voxel hulls. A canvas adds unrelated ui
machinery; hulls draw every model twice and lose the screen-space pass's inner edges.

The cost is a colour, depth and mask target plus a fullscreen pass for each eye. At headset resolutions the targets are
a significant allocation, and XR has a fixed frame budget. Measure both on a headset before calling this done.

## Steps

1. **Add a focused simulator test first**: `xr_outline_views` in src/xr/tst. Use a small void scene, an opaque vox
   model and the existing transparent slime fixture if it can be reused cheaply. Capture `on.ppm` and `off.ppm` through
   `zox_screenshot_request`. For each eye check the model's ring, the transparent ring, unchanged distant background,
   and parallax. Check the setting is supported and turns the effect off. Leave desktop `outline_views` as the broader
   style test; this test pins XR's targets, projection and output wiring.
2. **Add two eye targets**: ordered children of `xr_camera`, reusing TextureSize, TextureGPULink, FrameBufferLink,
   RenderBufferLink and CameraLink, with ChildIndex for the eye and an XrEyeTarget tag for lookup. No RenderCamera tag:
   the ordinary camera renderer must not pick them up. Create and size them with `zox_gpu_*` wrappers, lazily while
   outlines are on. Handle eye size changes and gpu dispose/restore. Keep the target data in entities, not a parallel
   array of raw entities.
3. **Generalize the outline uniforms**: factor the lower-level part of `render_texture_outlines` to take the depth/mask,
   target height and projection explicitly. Desktop keeps its current caller. XR passes the actual eye's projection;
   focal length comes from `projection.y.y`, near/far from its z column as the desktop helper already does. Do not
   overwrite the shared XR camera's projection or FieldOfView per eye.
4. **Add a direct fullscreen draw**: reuse the square mesh and render texture material/shader, factoring the draw out of
   the ui loop rather than making a fake canvas. For this first XR pass set blur, vignette, tint, bloom, tonemap and
   shader lids to 0, brightness and alpha to 1, and the shader's noise to 0 (a uniform, not a copied shader). Keep
   xr_render_eye's existing world -> lids -> 3D ui order.
5. **Connect the runtime**: `eye_begin` acquires as now; off/unsupported takes the old direct path. Otherwise bind the
   eye target, clear its mask and set `render_outlines`; draw the eye; rebind the acquired output through a runtime
   callback; draw the pass; unbind depth/mask units; `eye_end` submits/releases as now. The simulator rebinds the
   default framebuffer and its half-window viewport, GL XR its eye fbo, Vulkan XR its external target with a load pass.
   `zox_gpu_reset_fbo` alone is not enough for Vulkan's external target. The blit is one to one: no second projection
   or extra y flip. Restore depth, culling, blending and winding state.
6. **Expose it only once both backends work**: remove XR from Camera Outlines' SettingUnsupported condition and the
   outline-specific XR exclusion in camera_render3_system. Tonemap, Bloom and HDR output stay unsupported for now.
   Update this file, outlines.md, the XR camera/eye comments and the test index; move the todo item to done.md only
   after the tests and headset check.

## Verification

```bash
bash bsh/tst.sh xr_outline_views
bash bsh/tst.sh xr_outline_views --vulkan
bash bsh/tst.sh outline_views
bash bsh/tst.sh xr_sim_eyes
bash bsh/tst.sh xr_play
bash bsh/tst.sh xr_options
bash bsh/tst.sh pipeline_syncs
bash bsh/tst.sh all
```

Build both Android XR backends and check them on a headset. The simulator does not validate swapchain layouts,
submission synchronization, the headset's y orientation or its frame rate. Use the existing `[XR] ... eyes ... late
frames` timing log for on/off comparisons at the headset's refresh rate, and check target memory at its real eye size.
The known lavapipe/Vulkan outline failure is a separate baseline unless the new test shows an XR-specific regression.

## Later, not this task

- Bring XR tonemap, bloom and the other camera effects into the per-eye pass, each with its own support check and
  tests. If shader eyelids replace xr_render_eye's clears, split the eye into world -> post -> 3D ui so the loading ui
  stays visible; do not just enable MaterialLids after the whole eye draw.
- Viewport and overlay camera coverage, per-model outline colours and fog fade remain the sequencing in outlines.md.
- If target memory or pass cost is too high, measure before optimizing. Reusing one target between sequential eyes is
  possible when their sizes match, but two targets are the simple initial implementation and allow different sizes.
