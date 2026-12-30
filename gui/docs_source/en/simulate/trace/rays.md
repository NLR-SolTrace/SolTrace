---
title: "Ray Counts"
---

Rays to Collect is the target for rays that hit a scene element. Rays that miss every element do not count toward it. Choose a preset or enter an exact count with Custom. More collected rays reduce statistical noise and take longer to collect.

Ray Launch Limit is the stop condition for launched rays, including misses. Auto recalculates the limit whenever the target changes, using the next power of ten above the target, up to 2 billion. A preset or custom limit stays fixed. A trace that reaches its launch limit early can still return partial results.

CPU cores controls how many worker threads the CPU runners may use. The seed makes repeated traces reproducible.
