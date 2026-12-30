---
title: "Flux Map Display"
---

Each computation adds a numbered map to **Computed Flux Maps**. Compute another map for the same element to compare settings or ray contributions. Select a map to preview it and show it on that element in the viewport. Use the pencil button to rename a map. Clear the name to restore its original numbered label. Use the trash button to remove that map from the current result. Exported files stay on disk, and new exports include the map number in the filename.

The Bins view shows the computed flux map as a surface texture. The Points view shows the projected ray interaction locations and is useful for checking whether the selected element, ray count, and surface parameterization are behaving as expected.

The color map selected when the map was computed is baked into the image and retained with its color bar. Changing the generation selection affects newly computed maps only.

Scene geometry is shown by default to keep the map in context. Enable **Hide Scene Geometry** when the mapped surface is obscured by other elements.

Flux-map values are scaled by solar DNI when ray-area metadata is available. Compute another map to apply new settings. Saved PNG images embed their generation settings and key ray and power values as image metadata.
