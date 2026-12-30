#pragma once

#include "analysis/volume/ray_volume.h"
#include "support/asynctask.h"

namespace SolTrace::GUI::Data {
class SimulationResult;
using SimulationResultPtr = std::shared_ptr<SimulationResult>;
} // namespace SolTrace::GUI::Data

namespace SolTrace::GUI::Analysis {

/// Extract nested contours using a fixed tetrahedral decomposition of the grid.
Support::Result<Data::Mesh, QString>
volume_to_mesh(Support::TaskControl& control,
               RayVolumeField const& field,
               double                isovalue,
               int                   progress_start = 0,
               int                   progress_end   = 100);

/// Rasterize and mesh in one background task. Reuse the previous field and
/// matching contours.
Support::Result<RayVolumePtr, QString>
generate_ray_volume(Support::TaskControl&     control,
                    RayVolumeSettings         settings,
                    QVector<double>           levels,
                    Data::SimulationResultPtr results,
                    RayVolumePtr              previous = { });

} // namespace SolTrace::GUI::Analysis
