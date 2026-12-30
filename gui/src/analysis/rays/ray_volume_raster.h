#pragma once

#include "analysis/volume/ray_volume.h"
#include "data/simulationresult.h"
#include "support/asynctask.h"

namespace SolTrace::GUI::Analysis {

/// Dense grid dimensions including the empty contour halo.
glm::ivec3 ray_volume_grid_dimensions(glm::dvec3 extent, unsigned resolution);

/// Add the exact length of a clipped ray segment within each dense voxel.
void raster_segment(RayVolumeField& field, ClippedRaySegment const& segment);

/// Filter and clip ray segments, fit a padded grid, raster and normalize.
Support::Result<std::shared_ptr<const RayVolumeField>, QString>
compute_ray_volume_raster(Support::TaskControl&     control,
                          RayVolumeSettings         settings,
                          Data::SimulationResultPtr results);

} // namespace SolTrace::GUI::Analysis
