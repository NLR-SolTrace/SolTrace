#pragma once

#include "analysis/flux/baked_flux_map.h"
#include "analysis/rays/ray_clip.h"
#include "support/grid3d.h"

#include <memory>

namespace SolTrace::GUI::Analysis {

struct RayVolumeSettings {
    RayClipRegion          clip;
    unsigned               resolution        = 128;
    FluxContribution::Mode contribution_mode = FluxContribution::All;
    QList<Data::Entity>    upstream_elements;
    bool                   include_transmitted = true;
    bool                   extend_escaping     = true;
};

/// Cell-centered normalized track-length field in world coordinates.
struct RayVolumeField {
    Support::Grid3D<float> values;
    glm::dvec3             origin { 0.0 }; // lower corner of voxel (0,0,0)
    double                 voxel_size           = 1.0;
    double                 normalization_factor = 0.0;
    double                 total_length         = 0.0;
    quint64                segment_count        = 0;
};

struct RayVolumeSurface {
    double     level;
    Data::Mesh mesh;
};

struct RayVolume {
    RayVolumeSettings                     settings;
    std::shared_ptr<const RayVolumeField> field;
    QVector<RayVolumeSurface>             surfaces;
};

using RayVolumePtr = std::shared_ptr<const RayVolume>;

} // namespace SolTrace::GUI::Analysis
