---
title: "Scripting"
---

Scripts can automate SolTrace workflows, expose parameters, and report output in the panel below. Load a built-in script or open a local script file, edit it if needed, then run it from the selected working directory.

New scripts should begin with a JSON object embedded in a block comment. The manifest supplies the script title, description, and an ordered `parameters` array. Each parameter declares an `id`, `type`, and `default`, with optional display `name`, `description`, bounds, step size, decimal precision, string choices, or vector unit. Supported types are `integer`, `real`, `string`, `vec3`/`vector3d`, and `position`. A `position` is passed to JavaScript as the same three-number array as a vector, while also offering a non-modal numeric editor and a translation widget in the 3D viewport. The older TITLE/DESC/PROPERTY header remains supported for existing scripts.

Open **Script API** from the Scripting panel or inside the editor. Search by function name, parameter, or description, or browse by API object. Select a function to see its signature, arguments, return type, and usage.

**Edit** opens a separate script editor with JavaScript syntax highlighting and the searchable API reference beside the code. Use **Apply** to validate the draft and make it available to run from the Scripting panel.

Use **Script Header** to edit the title, description, and parameters separately from the script body. **Update Draft** replaces the opening comment in the editor so you can review it before applying or saving the script.

## External API

On desktop, open **External API** from the Scripting panel and choose whether to allow edits. Start the connection and copy the connection details for a local client. Stopping the API closes existing connections and revokes the session token.

The connection details contain the endpoint (a Unix-domain socket on macOS/Linux or a named pipe on Windows), session token, write access, and API version. The protocol is newline-delimited UTF-8 JSON-RPC 2.0. Send a request object or a JSON-RPC batch array per line. Responses use the same newline framing. Notifications without an ID do not receive a response.

Authenticate each new connection before making API calls.

```json
{"jsonrpc":"2.0","id":1,"method":"rpc.authenticate","params":{"token":"<session token>"}}
{"jsonrpc":"2.0","id":2,"method":"api.list","params":{}}
{"jsonrpc":"2.0","id":3,"method":"db.get_scene_summary","params":{}}
```

`api.list` returns method names, descriptions, parameter schemas and read-only annotations. Both named and positional parameters are supported. The shared namespaces are `db`, `scenes`, `sim` and `flux`. `script.last_run` reads the last executed code, console output and available error details. Entity handles are numeric IDs scoped to their scene; query `flux.list_elements` for IDs from the selected result snapshot. For long-running simulations and flux maps, poll `sim.status` and `flux.get_stats`. Relative file paths use the script working directory.

For MCP-compatible clients, build SolTrace with `-DSOLTRACE_BUILD_MCP=ON`. The build requires Cargo and produces a native `soltrace-mcp` executable alongside the GUI. The desktop release bundles include this executable, so a Rust compiler is only needed for source builds. Use **Copy MCP Configuration** to get the command, endpoint argument and session token environment variable for your client. Restart or reconfigure the client when the SolTrace endpoint changes.
