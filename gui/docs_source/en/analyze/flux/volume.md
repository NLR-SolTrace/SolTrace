---
title: "Ray Volume"
---

Use **Ray Volume** in Analyze to visualize where post-interaction rays concentrate in space.

The clipping region defaults to a box fitted to the result scene. Adjust its center and size, or switch to a sphere. Incoming solar rays are always excluded. **Coming Immediately From** selects segments after a selected optical element until the next physical interaction. **Coming From** includes subsequent segments along the same ray. Enable **Extend Escaping Rays** to continue outgoing rays to the clipping boundary.

**Generate Ray Volume** accumulates the distance traveled by the retained rays within cubic voxels and normalizes the scalar field by its largest value. The longest-axis resolution defaults to 128. The values describe relative ray path density for that volume. The grid memory estimate uses the clipping region dimensions and includes the maximum grid size at the selected resolution. The actual grid fits the retained rays. A small cube on the clipping region shows the estimated voxel size at the selected resolution. Isosurface meshes require additional memory.

Add, edit, or remove entries in the isovalue list. Each value must be between zero and one. The contours use a consistent tetrahedral interpolation of the grid, so higher-density regions remain enclosed by lower-density contours. The highest surface is always opaque. Under **Appearance**, select a color map, lighting, and a surface mode.

- **Opaque Shells** displays opaque surfaces, showing the back faces of the lower isosurfaces.
- **Translucent Shells** shows the back faces of the lower isosurfaces at the selected outer opacity.
- **Fading Front Faces** shows the front faces of all surfaces, with opacity decreasing from the highest to the lowest isovalue.

The outer surface opacity controls the lower surfaces in the translucent and fading modes. You can also hide the surfaces and scene geometry.

Generated volumes belong to the selected simulation result. Select an existing volume from **Created Volumes**, and edit the isovalue list to update its contours automatically using the existing grid. Generate another volume to compare a different clipping region, filter, or resolution.
