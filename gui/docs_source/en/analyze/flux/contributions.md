---
title: "Ray Contributions"
---

Contribution filters determine which interactions add power to a newly computed flux map. They do not alter the saved trace result or an existing map.

- **All** includes every contribution. Turn off **Include Direct Sun Rays** to exclude hits with no earlier physical interaction.
- **Coming Immediately From** includes a hit when its previous physical interaction was on any selected element.
- **Coming From** includes a hit when any earlier physical interaction was on a selected element.

For a ray that hits B, then C, then the mapped element A, selecting B matches **Coming From**. Selecting C matches either mode. The filters count reflection, transmission, and absorption as physical interactions and skip virtual crossings.

Select elements in the list or choose **Pick from Viewport**. Click elements in the viewport to add or remove them, then choose **Done Picking** or press Esc to return to the filter list.

**Only Rays Terminating Here** limits any mode to hits absorbed by the mapped element. **Reset Filters** restores **All**, includes direct sunlight, and clears the element selection and the termination filter for the next map.
