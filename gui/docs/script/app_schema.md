# App Script API

These globals control application state outside the current database. The database editing API remains available as `db`.

## sim.start(config)

Start a simulation using the current scene and current runner settings, patched by the optional `config` object.

Unspecified keys use the current UI defaults. The function returns `true` when a run was started and `false` when no current scene is available, a simulation is already running, or the selected configuration could not start.

Supported configuration keys:

- `runner`: runner name or alias. Accepted aliases include `cpu`, `legacy`, `native`, `embree`, `gpu`, and `optix`.
- `runner_index`: zero-based index in the visible runner list.
- `ray_count` or `rays`: number of rays to generate.
- `max_ray_count` or `max_rays_traced`: maximum traced ray count.
- `max_threads` or `threads`: worker thread count.
- `seed_value` or `seed`: random seed.
- `sun_shape` or `include_sun_shape_errors`: enable sun-shape errors.
- `optical_errors` or `include_optical_errors`: enable optical errors.
- `point_focus_system`: enable point-focus-system mode.

Example:

```js
sim.start({
  runner: "embree",
  ray_count: 100000,
  max_ray_count: 1000000,
  seed: 42,
  sun_shape: true,
  optical_errors: true
})
```

## scenes.set_current_index(index)

Select an open scene by zero-based list index. Returns `true` when the scene was selected.

Example:

```js
scenes.set_current_index(0)
```

## scenes.set_current_name(name)

Select the first open scene with the given display name. Returns `true` when a matching scene was selected.

Names are display names and are not guaranteed to be unique.

Example:

```js
scenes.set_current_name("Receiver Study")
```

## scenes.new_blank(name)

Create a new blank scene and select it. Empty names default to `Untitled`. Returns `true` when the request was accepted.

The `db` global is retargeted immediately, so later `db` calls in the same script operate on the new blank scene.

Example:

```js
scenes.new_blank("Generated Scene")
const element = db.create()
```

## scenes.new_from_file(relative_path, name_override)

Load a `.stinput` or `.json` scene file relative to the script working directory. Absolute paths and paths that escape the working directory are rejected. Returns `true` when the load was started.

Loading uses the normal asynchronous file loader, so the loaded scene is not available to later `db` calls in the same script execution.

Example:

```js
scenes.new_from_file("inputs/example.stinput", "Imported Example")
```

## scenes.export_json(relative_path)

Export the current scene as JSON to a path relative to the script working directory. Absolute paths and paths that escape the working directory are rejected. Returns `true` when the export succeeds.

Example:

```js
scenes.export_json("exports/current_scene.json")
```

## sim.list_runners()

List available runner names and numeric IDs.

## sim.status()

Return running, progress, stage, elapsed_seconds, runner and selected result_id.

## sim.list_results()

Return completed simulation results with stable UUIDs, their names, ray counts and flux map counts.

## sim.select_result(result_id)

Select a completed result by UUID. Returns true on success.

## sim.cancel()

Cancel an active trace.

## scenes.list()

List open scenes by index and name, indicating the current scene.

## flux.generate(config)

Asynchronously generate a surface flux map on an element of the selected simulation result. Supply element_id from flux.list_elements(). The returned object contains map_id (a string) and result_id, or error. The configuration object also accepts width/height (1–4096, default 1024), dni (default 1000 W/m²), smoothing_radius (0–8), surface_detail (1–16), color_map_id, include_direct_sun_rays, terminal_interactions_only, contribution_mode (all, immediately_from, from), upstream_elements (numeric entity IDs from the result scene), and result_id to require a particular selected result.

## flux.list_elements(filter)

Query the selected result snapshot by name, tag, offset and limit with numeric element IDs and ray counts. These IDs belong to the result, whose entity mapping can differ from the editable scene.

## flux.list()

List pending and completed maps for the selected result.

## flux.get_stats(map_id)

Poll a map by its string ID. Status is pending, complete, failed, or missing. Completed maps include their display name, peak, average and minimum flux, plotted power, interaction counts, uncertainty and centroid.

## flux.export_map(map_id, relative_path)

Save the selected result's completed map as a PNG, relative to the script working directory. Returns true on success.

## flux.rename_map(map_id, name)

Rename a completed map in the selected result. An empty name restores the default numbered label. Returns true on success.

## flux.delete_map(map_id)

Delete a completed map from the selected result. Returns true on success.
