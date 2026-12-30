#include "mechanics/recovery.h"
#include <cmath>
#include <algorithm>

namespace kumori {

Recovery::Recovery() {}

ControllerInput Recovery::step(const GameState& state, float dt) {
    elapsed_ += dt;
    ControllerInput input;
    const auto& car = state.local_car;

    if (car.on_ground) {
        state_ = MechanicState::Finished;
        input.throttle = 1.f;
        return input;
    }

    // Orient wheels toward nearest surface for landing
    Vec3 vel_dir = car.velocity.normalized();
    float speed = car.speed();

    // If moving mostly horizontal, orient for forward landing
    // If falling fast, orient for flat landing
    Vec3 landing_normal = Vec3::up(); // default: land on floor

    // Check if we're near a wall
    float wall_dist_x = rl::FIELD_HALF_X - std::abs(car.position.x);
    float wall_dist_y = rl::FIELD_HALF_Y - std::abs(car.position.y);

    if (wall_dist_x < 300.f && car.position.z > 300.f) {
        landing_normal = {car.position.x > 0 ? -1.f : 1.f, 0.f, 0.f};
    } else if (wall_dist_y < 300.f && car.position.z > 300.f) {
        landing_normal = {0.f, car.position.y > 0 ? -1.f : 1.f, 0.f};
    }

    // Orient car so wheels face the landing surface
    // Car's -up should align with landing_normal (wheels down = up vector opposite to surface normal)
    Vec3 desired_up = landing_normal;
    Vec3 current_up = car.up();

    Vec3 correction = current_up.cross(desired_up);
    Vec3 local_correction = car.orientation.dot(correction);

    input.roll  = std::clamp(local_correction.x * 4.f, -1.f, 1.f);
    input.pitch = std::clamp(-local_correction.y * 4.f, -1.f, 1.f);

    // Also try to face forward (in direction of velocity)
    if (speed > 200.f) {
        Vec3 car_fwd = car.forward().flat().normalized();
        Vec3 vel_flat = vel_dir.flat().normalized();
        float cross_z = car_fwd.x * vel_flat.y - car_fwd.y * vel_flat.x;
        input.yaw = std::clamp(cross_z * 3.f, -1.f, 1.f);
    }

    // Boost to maintain momentum if pointing roughly right direction
    if (speed < 1500.f && car.boost > 5.f) {
        float alignment = car.forward().dot(vel_dir);
        if (alignment > 0.7f) {
            input.boost = true;
        }
    }

    // Wave dash on landing: if we have flip and are close to ground
    if (car.has_flip && !wave_dashed_ && car.position.z < 150.f && car.velocity.z < -100.f) {
        // Tilt nose up slightly for wave dash landing
        input.pitch = -0.5f;
        // Dodge forward on next frame when wheels are about to touch
        if (car.position.z < 50.f) {
            input.jump = true;
            input.pitch = -1.f;
            wave_dashed_ = true;
        }
    }

    input.throttle = 1.f;

    if (elapsed_ > 5.f) state_ = MechanicState::Failed;

    return input;
}

} // namespace kumori
