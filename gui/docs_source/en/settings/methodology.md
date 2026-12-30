---
title: "Methodology"
---

SolTrace uses Monte Carlo ray tracing. It samples rays from the configured source and follows their interactions with the elements in the scene. Geometry determines where a ray hits. The assigned optical material determines how it interacts with that surface.

Run a small trace first to check alignment and ray paths. Increase the number of collected rays when you need to reduce statistical noise in results such as flux maps. Review the ray launch limit as well, since reaching it can stop the trace before the collection target is met.
