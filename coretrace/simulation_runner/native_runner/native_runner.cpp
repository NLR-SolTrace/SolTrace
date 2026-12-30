
#include "native_runner.hpp"

#include <chrono>
#include <exception>
#include <map>
#include <mutex>
#include <sstream>
#include <thread>

// SimulationData headers
#include "composite_element.hpp"
#include "element.hpp"
#include "simulation_parameters.hpp"
#include "simulation_data.hpp"
#include "simulation_data_export.hpp"

// NativeRunner headers
#include "native_runner_types.hpp"
#include "trace.hpp"
#include "trace_logger.hpp"

using SolTrace::Runner::RunnerState;
using SolTrace::Runner::RunnerStatistics;
using SolTrace::Result::GroupResult;

namespace SolTrace::NativeRunner
{

    NativeRunner::NativeRunner() : SimulationRunner(),
                                   as_power_tower(false),
                                   number_of_threads(1)
    {
        this->my_logger = make_trace_logger();
        this->my_manager = make_thread_manager(this->my_logger);
        return;
    }

    NativeRunner::~NativeRunner()
    {
        m_groups.clear();
        this->my_manager = nullptr;
        this->my_logger = nullptr;
        return;
    }

    RunnerStatus NativeRunner::initialize()
    {
        return RunnerStatus::SUCCESS;
    }

    RunnerStatus NativeRunner::setup_simulation(SimulationData *data)
    {
        this->reset_state();

        RunnerStatus sts;

        this->tsys.ClearAll();

        data->enforce_elements_ready();

        sts = this->setup_parameters(data);

        if (sts == RunnerStatus::SUCCESS)
            sts = this->setup_sun(data);

        if (sts == RunnerStatus::SUCCESS)
            sts = this->setup_elements(data);
        
        if (sts == RunnerStatus::SUCCESS)
            this->set_state(RunnerState::READY);

        return sts;
    }

    RunnerStatus NativeRunner::setup_parameters(const SimulationData *data)
    {
        // Get Parameter data
        const SimulationParameters &sim_params = data->get_simulation_parameters();
        this->tsys.sim_errors_sunshape = sim_params.include_sun_shape_errors;
        this->tsys.sim_errors_optical = sim_params.include_optical_errors;
        this->tsys.sim_raycount = sim_params.number_of_rays;
        this->tsys.sim_raymax = sim_params.max_number_of_rays;
        this->tsys.seed = sim_params.seed;
        return RunnerStatus::SUCCESS;
    }

    RunnerStatus NativeRunner::setup_sun(const SimulationData *data)
    {
        if (data->get_number_of_ray_sources() > 1)
        {
            throw std::invalid_argument("NativeRunner: Only 1 ray source is supported.");
        }
        else if (data->get_number_of_ray_sources() <= 0)
        {
            throw std::invalid_argument("NativeRunner: Ray source is required.");
        }

        ray_source_ptr sun = data->get_ray_source();
        this->tsys.Sun.Origin = sun->get_position();
        this->tsys.Sun.ShapeIndex = sun->get_shape();
        this->tsys.Sun.GenTypeIndex = sun->get_gen_type();

        // Set sunshape data
        switch (sun->get_shape())
        {
        case SunShape::GAUSSIAN:
            this->tsys.Sun.Sigma = sun->get_sigma();
            break;
        case SunShape::PILLBOX:
            this->tsys.Sun.Sigma = sun->get_half_width();
            break;
        case SunShape::LIMBDARKENED:
            this->tsys.Sun.MaxAngle = 4.65; // [mrad]
            this->tsys.Sun.MaxIntensity = 1.0;
            break;
        case SunShape::BUIE_CSR:
        {
            this->tsys.Sun.MaxAngle = 43.6; // [mrad]
            this->tsys.Sun.MaxIntensity = 1.0;
            double kappa, gamma;
            sun->calculate_buie_parameters(kappa, gamma);
            this->tsys.Sun.buie_kappa = kappa;
            this->tsys.Sun.buie_gamma = gamma;
            break;
        }
        case SunShape::USER_DEFINED:
        {
            std::vector<double> angle, intensity;
            sun->get_user_data(angle, intensity);
            int npoints = angle.size();

            // Set user data
            this->tsys.Sun.MaxAngle = 0;
            this->tsys.Sun.MaxIntensity = 0;

            this->tsys.Sun.SunShapeAngle.resize(2 * npoints - 1);
            this->tsys.Sun.SunShapeIntensity.resize(2 * npoints - 1);

            for (int i = 0; i < npoints; i++)
            {
                this->tsys.Sun.SunShapeAngle[npoints + i - 1] = angle[i];
                this->tsys.Sun.SunShapeIntensity[npoints + i - 1] = intensity[i];

                if (angle[i] > this->tsys.Sun.MaxAngle)
                    this->tsys.Sun.MaxAngle = angle[i];
                if (intensity[i] > this->tsys.Sun.MaxIntensity)
                    this->tsys.Sun.MaxIntensity = intensity[i];
            }
            // fill negative angle side of array -> I don't think we need this.
            // for (int i = 0; i < npoints - 1; i++)
            //{
            //    this->tsys.Sun.SunShapeAngle[i] = -angle[npoints - i - 1];
            //    this->tsys.Sun.SunShapeIntensity[i] = intensity[npoints - i - 1];
            //}
            break;
        }
        default:
            if (data->get_simulation_parameters().include_sun_shape_errors)
            {
                throw std::invalid_argument("Unrecognized sun shape.");
            }
            break;
        }

        return RunnerStatus::SUCCESS;
    }

    RunnerStatus NativeRunner::setup_elements(const SimulationData *data)
    {
        // TODO: Improve error messages from this function.

        RunnerStatus sts = RunnerStatus::SUCCESS;
        auto my_map = std::map<int_fast64_t, tstage_ptr>();
        // int_fast64_t current_stage_id = -1;
        tstage_ptr current_stage = nullptr;
        // int_fast64_t element_number = 1;
        bool element_found_before_stage = false;

        if (data->get_number_of_elements() <= 0)
        {
            throw std::invalid_argument("SimulationData has no elements.");
        }

        if (use_stages)
        {
            for (auto iter = data->get_const_iterator();
                 !data->is_at_end(iter);
                 ++iter)
            {
                element_ptr el = iter->second;
                if (el->is_enabled() && el->is_stage())
                {
                    tstage_ptr stage = make_tstage(el, this->eparams);
                    auto retval = my_map.insert(
                        std::make_pair(el->get_stage(), stage));

                    // current_stage_id = stage->stage_id;

                    // std::cout << "Created stage " << el->get_stage()
                    //           << " with " << stage->ElementList.size() << " elements"
                    //           << std::endl;

                    if (retval.second == false)
                    {
                        throw std::runtime_error("Duplicate stage numbers found.");
                    }

                    current_stage = stage;
                    // element_number = 1;
                }
                else if (el->is_enabled() && el->is_single())
                {
                    if (current_stage == nullptr)
                    {
                        element_found_before_stage = true;
                        continue;
                    }
                    else if (el->get_stage() != current_stage->stage_id)
                    {
                        throw std::runtime_error(
                            "Element does not match current stage");
                    }

                    optical_set_ptr optics = el->get_optical_property_set();
                    if (optics == nullptr)
                        throw std::runtime_error("Element has invalid optical property set.");
                    telement_ptr elem = make_telement(iter->second,
                                                      current_stage,
                                                      this->eparams,
                                                      *optics);
                    // ++element_number;
                    // current_stage->ElementList.push_back(elem);
                    current_stage->add_element(elem);
                }
            }
        }

        if (my_map.size() != 0 && element_found_before_stage)
        {
            throw std::runtime_error("Element found without a stage");
        }

        if (my_map.size() == 0)
        {
            // No stage elements found in the passed in data. However,
            // the runner requires stages. So make a single stage
            // and put everything there. Note that the coordinates are
            // set to correspond to global coordinates. This is necessary
            // so that the element coordinate setup in make_element are
            // correct.
            // int_fast64_t element_number = 1;
            auto stage = make_tstage(this->eparams);
            stage->ElementList.reserve(data->get_number_of_elements());
            for (auto iter = data->get_const_iterator();
                 !data->is_at_end(iter);
                 ++iter)
            {
                element_ptr el = iter->second;
                if (el->is_enabled() && el->is_single())
                {
                    optical_set_ptr optics = el->get_optical_property_set();
                    if (optics == nullptr)
                        throw std::runtime_error("Element has invalid optical property set.");
                    telement_ptr tel = make_telement(el,
                                                     stage,
                                                     this->eparams,
                                                     *optics);
                    // stage->ElementList.push_back(tel);
                    // ++element_number;
                    this->check_supported_options(tel);
                    stage->add_element(tel);
                }
            }
            my_map.insert(std::make_pair(0, stage));
        }

        // std::map (according to the documentation) is automatically
        // ordered by the keys so inserting into a map will sort the stages
        // and we can just transfer the pointers, in order, to the StageList
        // simply by pulling them out of the map.
        int_fast64_t last_stage_id = -1;
        for (auto iter = my_map.cbegin();
             iter != my_map.cend();
             ++iter)
        {
            assert(last_stage_id < iter->first);
            last_stage_id = iter->first;
            this->tsys.StageList.push_back(iter->second);
        }

        set_groups(data->get_groups());

        if (sts == RunnerStatus::SUCCESS)
        {
            // std::cout << "Setting ZAperture..." << std::endl;
            // Compute and set ZAperture field in each element
            bool success = set_aperture_planes(&this->tsys);
            sts = success ? RunnerStatus::SUCCESS : RunnerStatus::ERROR;
        }

        return sts;
    }

    RunnerStatus NativeRunner::update_simulation(SimulationData *data)
    {
        // TODO: Do a more efficient implementation of this?
        this->tsys.ClearAll();
        return this->setup_simulation(data);
        // return RunnerStatus::SUCCESS;
    }

    RunnerStatus NativeRunner::run_simulation()
    {
        RunnerStatus sts = this->runnable();

        if (sts != RunnerStatus::SUCCESS) return sts;

        this->set_seeds();

        sts = trace_native(
            this->my_manager,
            this->my_logger,
            &this->tsys,
            this->seeds,
            this->number_of_threads,
            this->tsys.sim_raycount,
            this->tsys.sim_raymax,
            this->tsys.sim_errors_sunshape,
            this->tsys.sim_errors_optical,
            this->as_power_tower);
        
        if (sts == RunnerStatus::SUCCESS || sts == RunnerStatus::MAXRAYS) this->set_state(RunnerState::RAN);

        return sts;
    }

    RunnerStatus NativeRunner::status_simulation(double *progress)
    {
        return this->my_manager->status(progress);
    }

    RunnerStatus NativeRunner::cancel_simulation()
    {
        // TODO: Should this have some sort of wait here for the termination?
        this->my_manager->cancel();
        return this->my_manager->status();
    }

    RunnerStatus NativeRunner::report_simulation(SolTrace::Result::SimulationResult *result,
                                                 int level)
    {
        // check groups exist if grouped statistics are requested
        size_t num_groups = m_groups.size();
        if ((level == RunnerStatistics::GROUPED_COUNTS || level == RunnerStatistics::ALL) && num_groups == 0)
        {
            return RunnerStatus::ERROR;
        }

        RunnerStatus retval = this->reportable();

        if (retval != RunnerStatus::SUCCESS) return retval;

        const TSystem *sys = this->get_system();
        const TRayData& ray_data = sys->RayData;
        std::map<unsigned int, SolTrace::Result::ray_record_ptr> ray_records;
        std::map<unsigned int, SolTrace::Result::ray_record_ptr>::iterator iter;
        uint_fast64_t ndata = ray_data.Count();

        bool sts;
        glm::dvec3 point, cosines;
        int element;
        int stage;
        uint_fast64_t raynum;

        telement_ptr el = nullptr;
        element_id elid;
        SolTrace::Result::ray_record_ptr rec = nullptr;
        SolTrace::Result::interaction_ptr intr = nullptr;
        SolTrace::Result::RayEvent rev;

        // set up grouped results
        int32_t group, prev_group = -2; // use -2 as sun
        std::vector<GroupResult> grouped_results;
        for (int32_t group_id = 0; group_id < (int32_t)num_groups; ++group_id)
            grouped_results.emplace_back(group_id, num_groups);

        // std::cout << "Num Events: " << ndata << std::endl;

        for (uint_fast64_t ii = 0; ii < ndata; ++ii)
        {
            sts = ray_data.Query(ii,
                                 point,
                                 cosines,
                                 &element,
                                 &stage,
                                 &raynum,
                                 &rev);

            if (!sts)
            {
                retval = RunnerStatus::ERROR;
                break;
            }

            // std::cout << "ii: " << ii
            //           << "\npoint: " << point
            //           << "\ndirection: " << cosines
            //           << "\nelement: " << element
            //           << "\nstage: " << stage
            //           << "\nraynum: " << raynum
            //           << "\nevent: " << ray_event_string(rev)
            //           << std::endl;
            if (element > 0)
            {
                el   = sys->StageList[use_stages ? stage - 1 : 0]->ElementList[element - 1];
                elid = el->sim_data_id;
            }
            else
            {
                elid = element;
            }

            group = rev == SolTrace::Result::RayEvent::CREATE ? -2 : this->get_group(elid);

            if ((level == RunnerStatistics::GROUPED_COUNTS || level == RunnerStatistics::ALL) && group >= 0)
            {
                grouped_results[group].increment(rev, prev_group);
            }
            if (level == RunnerStatistics::RAY_RECORDS || level == RunnerStatistics::ALL) 
            {
                iter = ray_records.find(raynum);
                if (iter == ray_records.end())
                {
                    rec = SolTrace::Result::make_ray_record(raynum);
                    result->add_ray_record(rec);
                    ray_records[raynum] = rec;
                    assert(rev == SolTrace::Result::RayEvent::CREATE);
                }
                else
                {
                    rec = iter->second;
                }

                intr = make_interaction_record(elid, rev, point, cosines);
                rec->add_interaction_record(intr);
            }
            
            prev_group = group;
        }

        // Attach sun results
        TSun &sun = this->tsys.Sun;
        double sun_width = sun.MaxXSun - sun.MinXSun;
        double sun_height = sun.MaxYSun - sun.MinYSun;
        result->set_sun_sampling_stats(sun_width, sun_height, this->tsys.SunRayCount);

        // attach grouped results
        result->set_grouped_results(grouped_results);

        return retval;
    }

    bool NativeRunner::set_aperture_planes(TSystem *tsys)
    {
        bool retval;

        for (auto iter = tsys->StageList.cbegin();
             iter != tsys->StageList.cend();
             ++iter)
        {
            retval = this->set_aperture_planes(*iter);
            if (!retval)
                break;
        }

        return retval;
    }

    bool NativeRunner::set_aperture_planes(tstage_ptr stage)
    {
        bool retval;

        for (auto eiter = stage->ElementList.begin();
             eiter != stage->ElementList.end();
             ++eiter)
        {
            retval = aperture_plane(*eiter);
            if (!retval)
                break;
        }

        return retval;
    }

    bool NativeRunner::aperture_plane(telement_ptr Element)
    {
        /*{Calculates the aperture plane of the element in element coord system.
        Applicable to rotationally symmetric apertures surfaces with small
        curvature: g, s, p, o, c, v, m, e, r, i.
          input - Element = Element record containing geometry of element
          output -
                 - Element.ZAperture  where ZAperture is the distance from
                   the origin to the plane.
        }*/

        Element->ZAperture =
            Element->icalc->compute_z_aperture(Element->aperture);

        return true;
    }

    void NativeRunner::set_seeds()
    {
        if (this->seeds.empty() ||
            this->seeds.size() != this->number_of_threads)
        {
            this->seeds.clear();
            for (unsigned k = 0; k < this->number_of_threads; ++k)
            {
                this->seeds.push_back(this->tsys.seed + 123 * k);
            }
        }
        else
        {
            ; // Intentional no-op
        }
        return;
    }

    void NativeRunner::check_supported_optical_distribution(DistributionType dt)
    {
        if (dt == DistributionType::NONE ||
            dt == DistributionType::GAUSSIAN ||
            dt == DistributionType::PILLBOX)

            // Intentional no-op
            ;

        else
        {
            std::stringstream ss;
            ss << "Unimplemented error distribution: "
               << distribution_string(dt)
               << std::endl;

            throw std::invalid_argument(ss.str());
        }
        return;
    }

    void NativeRunner::check_supported_options(telement_ptr telem)
    {
        check_supported_optical_distribution(
            telem->Optics.get_error_distribution(OpticalSide::Front));
        check_supported_optical_distribution(
            telem->Optics.get_error_distribution(OpticalSide::Back));

        // TODO: Put other checks here

        return;
    }

    int32_t NativeRunner::get_group(uint_fast64_t element_id) 
    {
        size_t num_groups = m_groups.size();
        if (num_groups > 0) {
            for (size_t i = 0; i < num_groups; ++i) {
                if (m_groups[i].count(element_id) > 0) {
                    return static_cast<int32_t>(i);
                }
            }
        }
        
        return -1;
    }
} // namespace SolTrace::NativeRunner
