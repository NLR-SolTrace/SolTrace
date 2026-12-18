---
title: "Ray Contributions"
---

Contribution filters determine which interactions add power to a newly computed flux map. They do not alter the saved trace result or an existing map.

- **All** includes every contribution. Turn off **Include Direct Sun Rays** to exclude hits with no earlier physical interaction.
- **Coming Immediately From** includes a hit when its previous physical interaction was on any selected element.
- **Coming From** includes a hit when any earlier physical interaction was on a selected element.

For example, suppose a ray travels from the sun to B, then C, then the mapped element A.

- **All** includes the hit on A.
- **Coming Immediately From** includes the hit on A if C is selected. Selecting B alone excludes this hit.
- **Coming From** includes the hit on A if B, C, or both are selected.

Each hit on A is evaluated using that ray's history up to the hit. Selecting several elements includes hits matching any selected element. Reflection, transmission, and absorption count as physical interactions. Virtual crossings are skipped when checking the previous element.

Select elements in the list or choose **Pick from Viewport**. Click elements in the viewport to add or remove them, then choose **Done Picking** or press Esc to return to the filter list.

**Only Rays Terminating Here** limits any mode to hits absorbed by the mapped element. **Reset Filters** restores **All**, includes direct sunlight, and clears the element selection and the termination filter for the next map.
