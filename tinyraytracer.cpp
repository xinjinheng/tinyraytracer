#define _USE_MATH_DEFINES
#include <tuple>
#include <vector>
#include <fstream>
#include <algorithm>
#include <cmath>
#include <random>
#include <limits>

struct vec3 {
    float x=0, y=0, z=0;
          float& operator[](const int i)       { return i==0 ? x : (1==i ? y : z); }
    const float& operator[](const int i) const { return i==0 ? x : (1==i ? y : z); }
    vec3  operator*(const vec3& v) const { return {x*v.x, y*v.y, z*v.z}; }
    vec3  operator+(const vec3& v) const { return {x+v.x, y+v.y, z+v.z}; }
    vec3  operator-(const vec3& v) const { return {x-v.x, y-v.y, z-v.z}; }
    vec3  operator-()              const { return {-x, -y, -z};          }
    vec3& operator+=(const vec3& v) { x += v.x; y += v.y; z += v.z; return *this; }

    // Template operators for all numeric types
    template <typename T>
    vec3 operator*(const T v) const {
        return vec3{x * static_cast<float>(v), y * static_cast<float>(v), z * static_cast<float>(v)};
    }

    template <typename T>
    vec3& operator*=(const T v) {
        x *= static_cast<float>(v);
        y *= static_cast<float>(v);
        z *= static_cast<float>(v);
        return *this;
    }

    template <typename T>
    vec3 operator/(const T v) const {
        return vec3{x / static_cast<float>(v), y / static_cast<float>(v), z / static_cast<float>(v)};
    }

    template <typename T>
    vec3& operator/=(const T v) {
        x /= static_cast<float>(v);
        y /= static_cast<float>(v);
        z /= static_cast<float>(v);
        return *this;
    }
    float norm() const { return std::sqrt(x*x+y*y+z*z); }
    vec3 normalized() const { return (*this)*(1.f/norm()); }
};

// Vector utility functions
auto dot(const vec3& v1, const vec3& v2) {
    return v1.x*v2.x + v1.y*v2.y + v1.z*v2.z;
}

auto cross(const vec3 v1, const vec3 v2) {
    return vec3{ v1.y*v2.z - v1.z*v2.y, v1.z*v2.x - v1.x*v2.z, v1.x*v2.y - v1.y*v2.x };
}

template <typename T>
vec3 operator*(T scalar, const vec3& v) {
    return v * scalar;
}



vec3 mix(const vec3& a, const vec3& b, float t) {
    return a * (1.0f - t) + b * t;
}

struct Material {
    float refractive_index = 1.0f;
    vec3 albedo = {1.0f, 1.0f, 1.0f};
    float roughness = 0.5f;
    float metallic = 0.0f;
};

// Cook-Torrance BRDF functions
float D_GGX(const vec3& N, const vec3& H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = std::max(0.0f, dot(N, H));
    float NdotH2 = NdotH * NdotH;

    float nom = a2;
    float denom = (NdotH2 * (a2 - 1.0f) + 1.0f);
    denom = M_PI * denom * denom;

    return nom / denom;
}

float G_Smith(const vec3& N, const vec3& V, const vec3& L, float roughness) {
    float NdotV = std::max(0.0f, dot(N, V));
    float NdotL = std::max(0.0f, dot(N, L));
    float ggx1 = (2.0f * NdotV) / (NdotV + std::sqrt(roughness * roughness + (1.0f - roughness * roughness) * NdotV * NdotV));
    float ggx2 = (2.0f * NdotL) / (NdotL + std::sqrt(roughness * roughness + (1.0f - roughness * roughness) * NdotL * NdotL));

    return ggx1 * ggx2;
}

vec3 F_Schlick(float cosTheta, const vec3& F0) {
    return F0 + (1.0f - F0) * std::pow(1.0f - cosTheta, 5.0f);
}

vec3 CookTorranceBRDF(const vec3& N, const vec3& V, const vec3& L, const Material& material) {
    vec3 H = (V + L).normalized();

    vec3 F0 = vec3{0.04f};
    F0 = mix(F0, material.albedo, material.metallic);

    float D = D_GGX(N, H, material.roughness);
    float G = G_Smith(N, V, L, material.roughness);
    vec3 F = F_Schlick(std::max(0.0f, dot(H, V)), F0);

    vec3 kS = F;
    vec3 kD = vec3{1.0f} - kS;
    kD *= 1.0f - material.metallic;

    float NdotL = std::max(0.0f, dot(N, L));
    float NdotV = std::max(0.0f, dot(N, V));

    vec3 numerator = D * G * F;
    float denominator = 4.0f * NdotV * NdotL + 0.0001f;
    vec3 specular = numerator / denominator;

    return (kD * material.albedo / M_PI + specular) * NdotL;
}

// Volume fog struct
struct VolumeFog {
    float density = 0.0f;
    vec3 color = {1.0f, 1.0f, 1.0f};
    float sigma_a = 0.0f;
    float sigma_s = 0.0f;
    float g = 0.0f;
};

// BVH node struct
struct BVHNode {
    AABB aabb;
    BVHNode* left;
    BVHNode* right;
    const Sphere* sphere;

    BVHNode() : left(nullptr), right(nullptr), sphere(nullptr) {}
    ~BVHNode() {
        delete left;
        delete right;
    }
};

// Build BVH tree
BVHNode* build_bvh(std::vector<const Sphere*>& spheres) {
    if (spheres.empty()) return nullptr;

    BVHNode* node = new BVHNode();

    if (spheres.size() == 1) {
        node->sphere = spheres[0];
        vec3 center0 = spheres[0]->center(0.0f);
        vec3 center1 = spheres[0]->center(1.0f);
        vec3 radius_vec = vec3{spheres[0]->radius, spheres[0]->radius, spheres[0]->radius};
        AABB aabb0(center0 - radius_vec, center0 + radius_vec);
        AABB aabb1(center1 - radius_vec, center1 + radius_vec);
        node->aabb = aabb0.union_with(aabb1);
        return node;
    }

    // Compute bounding box of all spheres
    AABB total_aabb;
    for (const Sphere* sphere : spheres) {
        vec3 center0 = sphere->center(0.0f);
        vec3 center1 = sphere->center(1.0f);
        vec3 radius_vec = vec3{sphere->radius, sphere->radius, sphere->radius};
        AABB aabb0(center0 - radius_vec, center0 + radius_vec);
        AABB aabb1(center1 - radius_vec, center1 + radius_vec);
        total_aabb = total_aabb.union_with(aabb0.union_with(aabb1));
    }

    // Find axis with maximum extent
    vec3 extent = total_aabb.max - total_aabb.min;
    int axis = 0;
    if (extent.y > extent.x) axis = 1;
    if (extent.z > extent[axis]) axis = 2;

    // Split spheres into two groups
    float split_pos = total_aabb.min[axis] + extent[axis] / 2.0f;
    std::vector<const Sphere*> left_spheres, right_spheres;
    for (const Sphere* sphere : spheres) {
        vec3 center0 = sphere->center(0.0f);
        vec3 center1 = sphere->center(1.0f);
        vec3 center = (center0 + center1) / 2.0f;
        if (center[axis] < split_pos) {
            left_spheres.push_back(sphere);
        } else {
            right_spheres.push_back(sphere);
        }
    }

    // If split failed, split in half
    if (left_spheres.empty() || right_spheres.empty()) {
        size_t half = spheres.size() / 2;
        left_spheres.assign(spheres.begin(), spheres.begin() + half);
        right_spheres.assign(spheres.begin() + half, spheres.end());
    }

    node->left = build_bvh(left_spheres);
    node->right = build_bvh(right_spheres);
    node->aabb = node->left->aabb.union_with(node->right->aabb);

    return node;
}

// Intersect ray with AABB
bool aabb_intersect(const AABB& aabb, const vec3& orig, const vec3& dir, float& tmin, float& tmax) {
    for (int i = 0; i < 3; ++i) {
        float invD = 1.0f / dir[i];
        float t0 = (aabb.min[i] - orig[i]) * invD;
        float t1 = (aabb.max[i] - orig[i]) * invD;
        if (invD < 0.0f) std::swap(t0, t1);
        tmin = t0 > tmin ? t0 : tmin;
        tmax = t1 < tmax ? t1 : tmax;
        if (tmax <= tmin) return false;
    }
    return true;
}

// Traverse BVH to find closest intersection
bool traverse_bvh(const BVHNode* node, const vec3& orig, const vec3& dir, float& t, vec3& N, Material& material, const Sphere*& sphere_ptr) {
    if (!node) return false;

    float tmin = 0.0f, tmax = std::numeric_limits<float>::max();
    if (!aabb_intersect(node->aabb, orig, dir, tmin, tmax)) return false;

    if (node->sphere) {
        // Intersect with moving sphere
        vec3 center0 = node->sphere->center(0.0f);
        vec3 center1 = node->sphere->center(1.0f);
        vec3 center = center0;
        vec3 L = orig - center;
        float a = dot(dir, dir);
        float b = 2.0f * dot(dir, L);
        float c = dot(L, L) - node->sphere->radius * node->sphere->radius;
        float discr = b * b - 4.0f * a * c;
        if (discr > 0.0f) {
            float t0 = (-b - std::sqrt(discr)) / (2.0f * a);
            float t1 = (-b + std::sqrt(discr)) / (2.0f * a);
            if (t0 > 0.0f && t0 < t) {
                t = t0;
                N = (orig + dir * t - center).normalized();
                material = node->sphere->material;
                sphere_ptr = node->sphere;
                return true;
            }
            if (t1 > 0.0f && t1 < t) {
                t = t1;
                N = (orig + dir * t - center).normalized();
                material = node->sphere->material;
                sphere_ptr = node->sphere;
                return true;
            }
        }
        return false;
    }

    bool hit_left = traverse_bvh(node->left, orig, dir, t, N, material, sphere_ptr);
    bool hit_right = traverse_bvh(node->right, orig, dir, t, N, material, sphere_ptr);

    return hit_left || hit_right;
}

// Scene intersection using BVH
bool scene_intersect(const vec3& orig, const vec3& dir, const std::vector<Sphere>& spheres, const BVHNode* bvh, float& t, vec3& N, Material& material, const Sphere*& sphere_ptr) {
    float tmin = std::numeric_limits<float>::max();
    bool hit = false;

    // Traverse BVH
    if (bvh) {
        hit = traverse_bvh(bvh, orig, dir, tmin, N, material, sphere_ptr);
    }

    t = tmin;
    return hit;
}

// Random number generator
std::random_device rd;
std::mt19937 gen(rd());
std::uniform_real_distribution<float> dis(0.0f, 1.0f);

float randf() {
    return dis(gen);
}

// Importance sampling for GGX
vec3 importance_sample_ggx(const vec3& N, float roughness, float u1, float u2) {
    float a = roughness * roughness;

    float phi = 2.0f * M_PI * u1;
    float cosTheta = std::sqrt((1.0f - u2) / (1.0f + (a * a - 1.0f) * u2));
    float sinTheta = std::sqrt(1.0f - cosTheta * cosTheta);

    vec3 H = vec3{
        std::cos(phi) * sinTheta,
        std::sin(phi) * sinTheta,
        cosTheta
    };

    // Align H to N
    vec3 up = std::abs(N.z) < 0.999f ? vec3{0.0f, 0.0f, 1.0f} : vec3{1.0f, 0.0f, 0.0f};
    vec3 tangent = cross(up, N).normalized();
    vec3 bitangent = cross(N, tangent);

    return tangent * H.x + bitangent * H.y + N * H.z;
}

// Cast ray with path tracing
vec3 cast_ray(const vec3& orig, const vec3& dir, const std::vector<Sphere>& spheres, const std::vector<vec3>& lights, const VolumeFog& fog, const BVHNode* bvh, int depth = 0) {
    const int max_depth = 5;
    if (depth > max_depth) return vec3{0.0f};

    float t;
    vec3 N;
    Material material;
    const Sphere* sphere_ptr = nullptr;

    if (!scene_intersect(orig, dir, spheres, bvh, t, N, material, sphere_ptr)) {
        // Render sky
        float t = 0.5f * (dir.y + 1.0f);
        return mix(vec3{1.0f}, vec3{0.5f, 0.7f, 1.0f}, t);
    }

    vec3 hit_point = orig + dir * t;
    vec3 V = (-dir).normalized();
    vec3 color = vec3{0.0f};

    // Direct lighting
    for (const vec3& light : lights) {
        vec3 L = (light - hit_point).normalized();
        float distance_to_light = (light - hit_point).norm();

        // Shadow check
        vec3 shadow_orig = hit_point + N * 0.001f;
        float shadow_t;
        vec3 shadow_N;
        Material shadow_material;
        const Sphere* shadow_sphere_ptr;
        if (scene_intersect(shadow_orig, L, spheres, bvh, shadow_t, shadow_N, shadow_material, shadow_sphere_ptr) && shadow_t < distance_to_light) {
            continue;
        }

        // Cook-Torrance BRDF
        vec3 brdf = CookTorranceBRDF(N, V, L, material);
        color += brdf * vec3{1.0f} * std::max(0.0f, dot(N, L));
    }

    // Indirect lighting (path tracing)
    if (material.metallic < 1.0f || material.roughness > 0.0f) {
        // Russian roulette termination
        float p = std::max(color.x, std::max(color.y, color.z));
        if (randf() > p) return color;

        // Importance sampling
        vec3 H = importance_sample_ggx(N, material.roughness, randf(), randf());
        vec3 new_dir = reflect(-V, H).normalized();
        vec3 new_orig = hit_point + N * 0.001f;

        vec3 indirect = cast_ray(new_orig, new_dir, spheres, lights, fog, bvh, depth + 1);
        color += indirect * CookTorranceBRDF(N, V, new_dir, material) / p;
    }

    // Volume fog
    if (fog.density > 0.0f) {
        // Simplified volume fog calculation
        float fog_distance = t;
        float transmittance = std::exp(-fog.density * fog_distance);
        color = color * transmittance + fog.color * (1.0f - transmittance);
    }

    return color;


struct Sphere {
    vec3 center0;
    vec3 center1;
    float radius;
    Material material;

    vec3 center(float t) const {
        return center0 + (center1 - center0) * t;
    }
};

struct AABB {
    vec3 min;
    vec3 max;

    AABB() : min{std::numeric_limits<float>::max()}, max{std::numeric_limits<float>::lowest()} {}

    AABB(const vec3& p) : min(p), max(p) {}

    AABB(const vec3& p1, const vec3& p2) {
        min = vec3{std::min(p1.x, p2.x), std::min(p1.y, p2.y), std::min(p1.z, p2.z)};
        max = vec3{std::max(p1.x, p2.x), std::max(p1.y, p2.y), std::max(p1.z, p2.z)};
    }

    AABB union_with(const AABB& other) const {
        AABB result;
        result.min.x = std::min(min.x, other.min.x);
        result.min.y = std::min(min.y, other.min.y);
        result.min.z = std::min(min.z, other.min.z);
        result.max.x = std::max(max.x, other.max.x);
        result.max.y = std::max(max.y, other.max.y);
        result.max.z = std::max(max.z, other.max.z);
        return result;
    }

    bool intersect(const vec3& orig, const vec3& dir, float& tmin, float& tmax) const {
        for (int i = 0; i < 3; ++i) {
            float invD = 1.0f / dir[i];
            float t0 = (min[i] - orig[i]) * invD;
            float t1 = (max[i] - orig[i]) * invD;
            if (invD < 0.0f) std::swap(t0, t1);
            tmin = t0 > tmin ? t0 : tmin;
            tmax = t1 < tmax ? t1 : tmax;
            if (tmin > tmax) return false;
        }
        return true;
    }

    AABB merge(const AABB& other) const {
        return AABB(
            vec3{std::min(min.x, other.min.x), std::min(min.y, other.min.y), std::min(min.z, other.min.z)},
            vec3{std::max(max.x, other.max.x), std::max(max.y, other.max.y), std::max(max.z, other.max.z)}
        );
    }
};

struct BVHNode {
    AABB aabb;
    BVHNode* left = nullptr;
    BVHNode* right = nullptr;
    const Sphere* sphere = nullptr;

    ~BVHNode() {
        delete left;
        delete right;
    }
};

BVHNode* build_bvh(std::vector<const Sphere*>& spheres, int start, int end) {
    if (start >= end) return nullptr;

    BVHNode* node = new BVHNode();

    if (end - start == 1) {
        node->sphere = spheres[start];
        vec3 center = node->sphere->center(0.5f);
        node->aabb = AABB(center - vec3{node->sphere->radius}, center + vec3{node->sphere->radius});
        return node;
    }

    // Compute bounding box of all spheres
    AABB total_aabb;
    for (int i = start; i < end; ++i) {
        vec3 center = spheres[i]->center(0.5f);
        AABB sphere_aabb(center - vec3{spheres[i]->radius}, center + vec3{spheres[i]->radius});
        total_aabb = total_aabb.merge(sphere_aabb);
    }

    // Split along the longest axis
    vec3 size = total_aabb.max - total_aabb.min;
    int axis = 0;
    if (size.y > size.x) axis = 1;
    if (size.z > size[axis]) axis = 2;

    // Partition spheres
    float split_pos = total_aabb.min[axis] + size[axis] * 0.5f;
    auto mid = std::partition(spheres.begin() + start, spheres.begin() + end, [axis, split_pos](const Sphere* s) {
        return s->center(0.5f)[axis] < split_pos;
    });

    int mid_idx = mid - spheres.begin();
    if (mid_idx == start || mid_idx == end) {
        mid_idx = start + (end - start) / 2;
    }

    node->left = build_bvh(spheres, start, mid_idx);
    node->right = build_bvh(spheres, mid_idx, end);
    node->aabb = node->left->aabb.merge(node->right->aabb);

    return node;
}

BVHNode* build_bvh(const std::vector<Sphere>& spheres) {
    std::vector<const Sphere*> sphere_ptrs;
    for (const Sphere& s : spheres) {
        sphere_ptrs.push_back(&s);
    }
    return build_bvh(sphere_ptrs, 0, sphere_ptrs.size());
}

std::tuple<bool, float> ray_sphere_intersect_bvh(const vec3& orig, const vec3& dir, const Sphere& s) {
    vec3 center = s.center(0.5f);
    vec3 L = center - orig;
    float tca = dot(L, dir);
    float d2 = dot(L, L) - tca * tca;
    if (d2 > s.radius * s.radius) return {false, 0.0f};
    float thc = std::sqrt(s.radius * s.radius - d2);
    float t0 = tca - thc, t1 = tca + thc;
    if (t0 > 0.001f) return {true, t0};
    if (t1 > 0.001f) return {true, t1};
    return {false, 0.0f};
}

std::tuple<bool, float, const Sphere*> traverse_bvh(const vec3& orig, const vec3& dir, const BVHNode* node) {
    if (!node) return {false, 0.0f, nullptr};

    float tmin = 0.001f;
    float tmax = std::numeric_limits<float>::max();
    if (!node->aabb.intersect(orig, dir, tmin, tmax)) return {false, 0.0f, nullptr};

    if (node->sphere) {
        auto [hit, t] = ray_sphere_intersect_bvh(orig, dir, *node->sphere);
        return hit ? std::make_tuple(true, t, node->sphere) : std::make_tuple(false, 0.0f, nullptr);
    }

    auto [hit_left, t_left, sphere_left] = traverse_bvh(orig, dir, node->left);
    auto [hit_right, t_right, sphere_right] = traverse_bvh(orig, dir, node->right);

    if (!hit_left && !hit_right) return {false, 0.0f, nullptr};
    if (!hit_left) return {true, t_right, sphere_right};
    if (!hit_right) return {true, t_left, sphere_left};
    return t_left < t_right ? std::make_tuple(true, t_left, sphere_left) : std::make_tuple(true, t_right, sphere_right);
}

struct VolumeFog {
    float density = 0.01f;
    vec3 color = {0.5f, 0.5f, 0.5f};
    float sigma_a = 0.05f;
    float sigma_s = 0.1f;
    float g = 0.0f;
};

// Random number generator
std::random_device rd;
std::mt19937 gen(rd());
std::uniform_real_distribution<float> dis(0.0f, 1.0f);

float randf() {
    return dis(gen);
}

// Cook-Torrance BRDF components
float D_GGX(const vec3& N, const vec3& H, float alpha) {
    float alpha2 = alpha * alpha;
    float NdotH = std::max(0.0f, dot(N, H));
    float NdotH2 = NdotH * NdotH;
    float denom = (NdotH2 * (alpha2 - 1.0f) + 1.0f);
    denom = M_PI * denom * denom;
    return alpha2 / denom;
}

float G_Smith(const vec3& N, const vec3& V, const vec3& L, float alpha) {
    float NdotV = std::max(0.0f, dot(N, V));
    float NdotL = std::max(0.0f, dot(N, L));
    float G1 = 2.0f * NdotV / (NdotV + std::sqrt(alpha * alpha + (1.0f - alpha * alpha) * NdotV * NdotV));
    float G2 = 2.0f * NdotL / (NdotL + std::sqrt(alpha * alpha + (1.0f - alpha * alpha) * NdotL * NdotL));
    return G1 * G2;
}

vec3 F_Schlick(const vec3& H, const vec3& V, const vec3& F0) {
    float HdotV = std::max(0.0f, dot(H, V));
    return F0 + (vec3{1.0f} - F0) * std::pow(1.0f - HdotV, 5.0f);
}

vec3 CookTorranceBRDF(const vec3& N, const vec3& V, const vec3& L, const Material& material) {
    vec3 H = (V + L).normalized();
    float NdotV = std::max(0.0f, dot(N, V));
    float NdotL = std::max(0.0f, dot(N, L));
    float NdotH = std::max(0.0f, dot(N, H));
    float VdotH = std::max(0.0f, dot(V, H));

    vec3 F0 = vec3{0.04f};
    F0 = mix(F0, material.albedo, material.metallic);

    float D = D_GGX(N, H, material.roughness);
    float G = G_Smith(N, V, L, material.roughness);
    vec3 F = F_Schlick(H, V, F0);

    vec3 specular = (D * G * F) / (4.0f * NdotV * NdotL + 1e-8f);

    vec3 diffuse = material.albedo / M_PI;
    diffuse *= (1.0f - material.metallic);

    return (diffuse + specular) * NdotL;
}

// Volume fog functions
float HGPhase(float cosTheta, float g) {
    float g2 = g * g;
    return (1.0f - g2) / (4.0f * M_PI * std::pow(1.0f + g2 - 2.0f * g * cosTheta, 1.5f));
}

vec3 VolumeScattering(const vec3& orig, const vec3& dir, float t_max, const VolumeFog& fog, const std::vector<Sphere>& spheres, const std::vector<vec3>& lights) {
    vec3 L = vec3{0.0f};
    float t = 0.0f;
    while (t < t_max) {
        t += -std::log(1.0f - randf()) / fog.density;
        if (t > t_max) break;

        vec3 p = orig + dir * t;

        vec3 scattered = vec3{0.0f};
        for (const vec3& light : lights) {
            vec3 light_dir = (light - p).normalized();
            float light_dist = (light - p).norm();

            bool visible = true;
            float t_shadow = 0.0f;
            while (t_shadow < light_dist) {
                t_shadow += -std::log(1.0f - randf()) / fog.density;
                if (t_shadow > light_dist) break;
                vec3 p_shadow = p + light_dir * t_shadow;
                for (const Sphere& s : spheres) {
                    if ((p_shadow - s.center(0.5f)).norm() < s.radius) {
                        visible = false;
                        break;
                    }
                }
                if (!visible) break;
            }
            if (!visible) continue;

            float cosTheta = dot(dir, -light_dir);
            float phase = HGPhase(cosTheta, fog.g);
            vec3 Li = vec3{1.0f};
            scattered += Li * phase * fog.sigma_s;
        }

        float transmittance = std::exp(-(fog.sigma_a + fog.sigma_s) * t);
        L += scattered * transmittance;
    }
    return L;
}

// Helper functions
vec3 random_half_vector(const vec3& N) {
    float theta = 2.0f * M_PI * randf();
    float phi = std::acos(2.0f * randf() - 1.0f);
    vec3 dir = vec3{std::sin(phi) * std::cos(theta), std::sin(phi) * std::sin(theta), std::cos(phi)};
    if (dot(dir, N) < 0.0f) dir = -dir;
    return dir;
}

vec3 reflect(const vec3 &I, const vec3 &N) {
    return I - N*2.f*dot(I, N);
}

vec3 refract(const vec3 &I, const vec3 &N, const float eta_t, const float eta_i=1.f) {
    float cosi = - std::max(-1.f, std::min(1.f, dot(I, N)));
    if (cosi<0) return refract(I, -N, eta_i, eta_t);
    float eta = eta_i / eta_t;
    float k = 1 - eta*eta*(1 - cosi*cosi);
    return k<0 ? vec3{1,0,0} : I*eta + N*(eta*cosi - std::sqrt(k));
}

// Scene intersection
std::tuple<bool, vec3, vec3, Material, float> scene_intersect(const vec3& orig, const vec3& dir, const BVHNode* bvh) {
    vec3 pt, N;
    Material material;
    float nearest_dist = 1e10;
    bool hit = false;

    // Check checkerboard plane
    if (std::abs(dir.y) > 0.001f) {
        float d = -(orig.y + 4.0f) / dir.y;
        vec3 p = orig + dir * d;
        if (d > 0.001f && d < nearest_dist && std::abs(p.x) < 10.0f && p.z < -10.0f && p.z > -30.0f) {
            nearest_dist = d;
            pt = p;
            N = vec3{0, 1, 0};
            material.albedo = (int(0.5f * pt.x + 1000.0f) + int(0.5f * pt.z)) & 1 ? vec3{0.3f, 0.3f, 0.3f} : vec3{0.3f, 0.2f, 0.1f};
            material.roughness = 0.8f;
            material.metallic = 0.0f;
            hit = true;
        }
    }

    // Check spheres using BVH
    auto [bvh_hit, bvh_t, sphere] = traverse_bvh(orig, dir, bvh);
    if (bvh_hit && bvh_t < nearest_dist) {
        nearest_dist = bvh_t;
        pt = orig + dir * bvh_t;
        N = (pt - sphere->center(0.5f)).normalized();
        material = sphere->material;
        hit = true;
    }

    return {hit, pt, N, material, nearest_dist};
}

// Path tracing with Russian roulette
vec3 cast_ray(const vec3& orig, const vec3& dir, const std::vector<Sphere>& spheres, const std::vector<vec3>& lights, const VolumeFog& fog, const BVHNode* bvh, int depth=0) {
    if (depth > 6) return vec3{0.0f};

    auto [hit, point, N, material, t_max] = scene_intersect(orig, dir, bvh);
    if (!hit) {
        return vec3{0.2f, 0.7f, 0.8f};
    }

    vec3 V = -dir;
    vec3 L = vec3{0.0f};

    // Direct lighting
    for (const vec3& light : lights) {
        vec3 light_dir = (light - point).normalized();
        auto [shadow_hit, shadow_pt, shadow_N, shadow_mat, shadow_t_max] = scene_intersect(point, light_dir, bvh);
        if (!shadow_hit || (shadow_pt - point).norm() > (light - point).norm()) {
            L += CookTorranceBRDF(N, V, light_dir, material);
        }
    }

    // Indirect lighting (path tracing)
    vec3 indirect = vec3{0.0f};
    if (material.metallic < 1.0f || material.roughness > 0.01f) {
        vec3 H = random_half_vector(N);
        vec3 L_dir = reflect(-V, H);
        float pdf = D_GGX(N, H, material.roughness) * dot(N, H) / (4.0f * dot(V, H));
        indirect = cast_ray(point, L_dir, spheres, lights, fog, bvh, depth + 1) * CookTorranceBRDF(N, V, L_dir, material) / pdf;
    }

    // Refraction
    vec3 refracted = vec3{0.0f};
    if (material.refractive_index != 1.0f) {
        vec3 refract_dir = refract(dir, N, material.refractive_index).normalized();
        refracted = cast_ray(point, refract_dir, spheres, lights, fog, bvh, depth + 1) * (1.0f - material.metallic);
    }

    // Russian roulette termination
    float p = std::max(L[0], std::max(L[1], L[2]));
    if (depth > 3) {
        if (randf() > p) return L + refracted;
        indirect /= p;
    }

    // Volume scattering
    L += VolumeScattering(orig, dir, t_max, fog, spheres, lights);

    return L + indirect + refracted;
}

int main() {
    constexpr int width = 1024;
    constexpr int height = 768;
    constexpr float fov = 1.05f;
    std::vector<vec3> framebuffer(width*height);

    // Dynamic spheres with motion
    std::vector<Sphere> spheres = {
        {{-3.0f, 0.0f, -16.0f}, {-3.0f, 1.0f, -16.0f}, 2.0f, {1.0f, {0.4f, 0.4f, 0.3f}, 0.1f, 0.0f}},
        {{-1.0f, -1.5f, -12.0f}, {-1.0f, -1.5f, -14.0f}, 2.0f, {1.5f, {0.6f, 0.7f, 0.8f}, 0.05f, 0.0f}},
        {{1.5f, -0.5f, -18.0f}, {2.5f, -0.5f, -18.0f}, 3.0f, {1.0f, {0.3f, 0.1f, 0.1f}, 0.9f, 0.0f}},
        {{7.0f, 5.0f, -18.0f}, {7.0f, 3.0f, -18.0f}, 4.0f, {1.0f, {1.0f, 1.0f, 1.0f}, 0.01f, 1.0f}}
    };

    std::vector<vec3> lights = {
        {-20.0f, 20.0f, 20.0f},
        {30.0f, 50.0f, -25.0f},
        {30.0f, 20.0f, 30.0f}
    };

    // Volume fog configuration
    VolumeFog fog;
    fog.density = 0.02f;
    fog.color = {0.5f, 0.5f, 0.5f};
    fog.sigma_a = 0.03f;
    fog.sigma_s = 0.07f;
    fog.g = 0.3f;

    // Build BVH for acceleration
    std::vector<const Sphere*> sphere_ptrs;
    for (const auto& sphere : spheres) {
        sphere_ptrs.push_back(&sphere);
    }
    BVHNode* bvh = build_bvh(sphere_ptrs);

    #pragma omp parallel for
    for (int pix = 0; pix < width*height; pix++) {
        int x = pix % width;
        int y = pix / width;
        vec3 color = vec3{0.0f};

        // 4x MSAA
        for (int sx = 0; sx < 2; sx++) {
            for (int sy = 0; sy < 2; sy++) {
                // Depth of field
                float theta = randf() * 2.0f * M_PI;
                float r = 0.1f * std::sqrt(randf());
                vec3 aperture_pos = vec3{r * std::cos(theta), r * std::sin(theta), 0.0f};

                float dx = (x + (sx + 0.5f) * 0.5f) - width / 2.0f;
                float dy = -(y + (sy + 0.5f) * 0.5f) + height / 2.0f;
                float dir_z = -height / (2.0f * tan(fov/2.0f));
                vec3 focal_dir = vec3{dx, dy, dir_z}.normalized();
                vec3 focal_point = vec3{0,0,0} + focal_dir * 15.0f;

                vec3 ray_dir = (focal_point - aperture_pos).normalized();
                color += cast_ray(aperture_pos, ray_dir, spheres, lights, fog, bvh);
            }
        }

        color /= 4.0f;
        framebuffer[pix] = color;
    }

    // Clean up BVH
    delete bvh;

    // Write to PPM file
    std::ofstream ofs("./out.ppm", std::ios::binary);
    if (!ofs.is_open()) {
        std::cerr << "Failed to open output file!" << std::endl;
        return 1;
    }
    ofs << "P6\n" << width << " " << height << "\n255\n";
    for (vec3& color : framebuffer) {
        float max_val = std::max(1.0f, std::max(color[0], std::max(color[1], color[2])));
        for (int chan : {0,1,2})
            ofs << (char)(255 * color[chan]/max_val);
    }
    return 0;
}