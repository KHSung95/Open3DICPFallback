#ifndef NOMINMAX
#define NOMINMAX
#endif

#include <open3d/Open3D.h>

#include <Eigen/Dense>

#include <algorithm>
#include <array>
#include <cmath>
#include <memory>
#include <limits>
#include <tuple>
#include <vector>

namespace
{
    constexpr int kMaxPoints = 200000;
    constexpr int kMinIcpPoints = 10;
    constexpr int kStageCount = 3;

    constexpr std::array<double, kStageCount> kVoxelRatios = {0.02, 0.01, 0.005};
    constexpr std::array<double, kStageCount> kCorrMultipliers = {3.0, 2.0, 1.2};
    constexpr std::array<int, kStageCount> kMaxIterations = {70, 50, 35};

    template <typename T>
    T MaxValue(T left, T right)
    {
        return (left > right) ? left : right;
    }

    bool IsFiniteMatrix(const Eigen::Matrix4d& matrix)
    {
        for (int row = 0; row < 4; row++)
        {
            for (int col = 0; col < 4; col++)
            {
                if (!std::isfinite(matrix(row, col)))
                {
                    return false;
                }
            }
        }

        return true;
    }

    Eigen::Matrix4d LoadRowMajorMatrix(const double* matrix)
    {
        Eigen::Matrix4d result;
        for (int row = 0; row < 4; row++)
        {
            for (int col = 0; col < 4; col++)
            {
                result(row, col) = matrix[(row * 4) + col];
            }
        }

        return result;
    }

    void WriteRowMajorMatrix(const Eigen::Matrix4d& matrix, double* out_matrix)
    {
        for (int row = 0; row < 4; row++)
        {
            for (int col = 0; col < 4; col++)
            {
                out_matrix[(row * 4) + col] = matrix(row, col);
            }
        }
    }

    std::shared_ptr<open3d::geometry::PointCloud> BuildPointCloudWithStrideDownsample(const double* xyz, int count)
    {
        int stride = 1;
        if (count > kMaxPoints)
        {
            stride = MaxValue(1, count / kMaxPoints);
        }

        auto cloud = std::make_shared<open3d::geometry::PointCloud>();
        cloud->points_.reserve(static_cast<size_t>((count + stride - 1) / stride));

        for (int i = 0; i < count; i += stride)
        {
            const int base_index = i * 3;
            cloud->points_.emplace_back(xyz[base_index], xyz[base_index + 1], xyz[base_index + 2]);
        }

        return cloud;
    }

    std::shared_ptr<open3d::geometry::PointCloud> PreprocessCloud(
        const std::shared_ptr<open3d::geometry::PointCloud>& cloud,
        double voxel_size)
    {
        std::shared_ptr<open3d::geometry::PointCloud> down = cloud;
        if (voxel_size > 0.0)
        {
            down = cloud->VoxelDownSample(voxel_size);
        }

        if (down && down->points_.size() >= 50)
        {
            try
            {
                std::tuple<std::shared_ptr<open3d::geometry::PointCloud>, std::vector<size_t>> outlier_result =
                    down->RemoveStatisticalOutliers(20, 2.0, false);
                const std::vector<size_t>& inlier_indices = std::get<1>(outlier_result);
                if (inlier_indices.size() >= 20)
                {
                    down = down->SelectByIndex(inlier_indices, false);
                }
            }
            catch (...)
            {
            }
        }

        return down ? down : cloud;
    }

    void EstimateNormalsIfNeeded(const std::shared_ptr<open3d::geometry::PointCloud>& cloud, double voxel_size)
    {
        if (!cloud || cloud->points_.size() < 3)
        {
            return;
        }

        const double radius = MaxValue(voxel_size * 2.5, 1e-6);
        cloud->EstimateNormals(open3d::geometry::KDTreeSearchParamHybrid(radius, 30));
    }

    bool RunMultiscaleIcp(
        const std::shared_ptr<open3d::geometry::PointCloud>& source,
        const std::shared_ptr<open3d::geometry::PointCloud>& target,
        const Eigen::Matrix4d& init_transform,
        Eigen::Matrix4d* out_final_transform,
        double* out_fitness,
        double* out_inlier_rmse)
    {
        if (!source || !target || source->points_.empty() || target->points_.empty())
        {
            return false;
        }

        const auto source_box = source->GetAxisAlignedBoundingBox();
        const auto target_box = target->GetAxisAlignedBoundingBox();
        const double source_diag = source_box.GetExtent().norm();
        const double target_diag = target_box.GetExtent().norm();
        const double ref_diag = MaxValue(MaxValue(source_diag, target_diag), 1e-6);

        Eigen::Matrix4d current_transform = init_transform;
        double current_fitness = 0.0;
        double current_rmse = std::numeric_limits<double>::infinity();

        for (int stage_idx = 0; stage_idx < kStageCount; stage_idx++)
        {
            const double voxel_ratio = MaxValue(kVoxelRatios[stage_idx], 1e-6);
            const double corr_multiplier = MaxValue(kCorrMultipliers[stage_idx], 1e-3);
            const double voxel = MaxValue(ref_diag * voxel_ratio, 1e-4);
            const double max_corr_dist = MaxValue(voxel * corr_multiplier, 1e-3);

            std::shared_ptr<open3d::geometry::PointCloud> source_stage = PreprocessCloud(source, voxel);
            std::shared_ptr<open3d::geometry::PointCloud> target_stage = PreprocessCloud(target, voxel);

            if (!source_stage || !target_stage ||
                source_stage->points_.size() < kMinIcpPoints ||
                target_stage->points_.size() < kMinIcpPoints)
            {
                source_stage = source;
                target_stage = target;
            }

            const int stage_iterations = MaxValue(kMaxIterations[stage_idx], 5);
            const auto criteria = open3d::pipelines::registration::ICPConvergenceCriteria(1e-7, 1e-7, stage_iterations);

            open3d::pipelines::registration::RegistrationResult result;
            if (stage_idx == 0)
            {
                const auto estimator = open3d::pipelines::registration::TransformationEstimationPointToPoint();
                result = open3d::pipelines::registration::RegistrationICP(
                    *source_stage,
                    *target_stage,
                    max_corr_dist,
                    current_transform,
                    estimator,
                    criteria);
            }
            else
            {
                EstimateNormalsIfNeeded(source_stage, voxel);
                EstimateNormalsIfNeeded(target_stage, voxel);

                const auto estimator = open3d::pipelines::registration::TransformationEstimationPointToPlane();
                result = open3d::pipelines::registration::RegistrationICP(
                    *source_stage,
                    *target_stage,
                    max_corr_dist,
                    current_transform,
                    estimator,
                    criteria);
            }

            if (!IsFiniteMatrix(result.transformation_))
            {
                return false;
            }

            current_transform = result.transformation_;
            current_fitness = std::isfinite(result.fitness_) ? result.fitness_ : 0.0;
            current_rmse = std::isfinite(result.inlier_rmse_) ? result.inlier_rmse_ : 0.0;
        }

        *out_final_transform = current_transform;
        *out_fitness = current_fitness;
        *out_inlier_rmse = current_rmse;
        return true;
    }
}

extern "C" __declspec(dllexport) int __cdecl ClevisOpen3dIcp_EstimatePointCloudShift(
    const double* source_xyz,
    int source_count,
    const double* refer_xyz,
    int refer_count,
    const double* initial_transform,
    double max_correspondence_distance,
    int max_iterations,
    double* out_delta_transform,
    double* out_fitness,
    double* out_inlier_rmse)
{
    (void)max_correspondence_distance;
    (void)max_iterations;

    if (source_xyz == nullptr || refer_xyz == nullptr || initial_transform == nullptr || out_delta_transform == nullptr)
    {
        return 1;
    }

    if (source_count <= 0 || refer_count <= 0)
    {
        return 2;
    }

    try
    {
        const std::shared_ptr<open3d::geometry::PointCloud> source_cloud = BuildPointCloudWithStrideDownsample(source_xyz, source_count);
        const std::shared_ptr<open3d::geometry::PointCloud> refer_cloud = BuildPointCloudWithStrideDownsample(refer_xyz, refer_count);

        if (!source_cloud || !refer_cloud ||
            source_cloud->points_.size() < kMinIcpPoints ||
            refer_cloud->points_.size() < kMinIcpPoints)
        {
            return 3;
        }

        const Eigen::Matrix4d init_transform = LoadRowMajorMatrix(initial_transform);
        if (!IsFiniteMatrix(init_transform))
        {
            return 4;
        }

        Eigen::Matrix4d final_transform;
        double final_fitness = 0.0;
        double final_rmse = 0.0;
        if (!RunMultiscaleIcp(source_cloud, refer_cloud, init_transform, &final_transform, &final_fitness, &final_rmse))
        {
            return 5;
        }

        const double determinant = init_transform.determinant();
        if (!std::isfinite(determinant) || std::abs(determinant) < 1e-12)
        {
            return 6;
        }

        const Eigen::Matrix4d delta_transform = final_transform * init_transform.inverse();
        if (!IsFiniteMatrix(delta_transform))
        {
            return 7;
        }

        WriteRowMajorMatrix(delta_transform, out_delta_transform);

        if (out_fitness != nullptr)
        {
            *out_fitness = final_fitness;
        }

        if (out_inlier_rmse != nullptr)
        {
            *out_inlier_rmse = final_rmse;
        }

        return 0;
    }
    catch (...)
    {
        return 100;
    }
}
