// The computer's serves: which kinds and where to, how long he holds, how well he times it and how often it goes out.
#include "computer.h"

static float how_often_he_misses(const Among *a) { return mix(0.1f, 0.05f, a->player->rating.serve); }

static ServeHabit serves_by_button(const Among *a)
{
    const BrainNumbers *mind = a->brain;
    return (ServeHabit){
        .slice = 0.2f,
        .topspin = 0.1f,
        .flat = 0.7f,
        .left = 0.2f,
        .centre = 0.6f,
        .right = 0.2f,
        .halfway = 0.3f,
        .deep = 0.7f,
        .holds = curve(mind->chance_b, 0,0.8, 0.2,0.85, 0.9,0.9, 1,1),
        .timing = curve(mind->chance_b, 0,-0.2, 0.2,-0.1, 0.5,0, 1,0.1),
        .aiming = curve(mind->chance_a, 0,0.3, 0.2,0.5, 0.5,0.7, 1,1),
        .misses = how_often_he_misses(a),
        .beyond = 0.2f,
    };
}

static ServeHabit serves_by_stick(const Among *a)
{
    const BrainNumbers *mind = a->brain;
    return (ServeHabit){
        .flat = 1.0f,
        .left = 0.3f,
        .centre = 0.4f,
        .right = 0.3f,
        .halfway = 0.5f,
        .deep = 0.5f,
        .holds = curve(mind->chance_b, 0,0.7, 0.2,0.8, 0.9,0.9, 1,1),
        .timing = curve(mind->chance_a, 0,-0.2, 0.2,-0.1, 0.8,0.1, 1,0.2),
        .aiming = curve(mind->chance_a, 0,0.3, 0.5,0.7, 0.9,0.9, 1,1),
        .misses = how_often_he_misses(a),
        .beyond = 0.2f,
        .by_stick = true,
    };
}

static ServeHabit serves_and_volleys(const Among *a)
{
    const BrainNumbers *mind = a->brain;
    const bool from_his_left = a->player->place.z >= 0.0f;
    return (ServeHabit){
        .slice = !from_his_left,
        .flat = from_his_left,
        .left = from_his_left ? 0.8f : 0.2f,
        .right = from_his_left ? 0.2f : 0.8f,
        .halfway = 0.5f,
        .deep = 0.5f,
        .holds = curve(mind->chance_b, 0,0.8, 0.2,0.85, 0.9,0.9, 1,1),
        .aiming = curve(mind->chance_a, 0,0.3, 0.5,0.7, 0.9,0.9, 1,1),
        .misses = how_often_he_misses(a),
        .beyond = 0.2f,
        .by_stick = true,
        .comes_in = true,
    };
}

static ServeHabit serves_spin_and_volleys(const Among *a)
{
    const BrainNumbers *mind = a->brain;
    const bool from_his_left = a->player->place.z >= 0.0f;
    return (ServeHabit){
        .slice = !from_his_left,
        .topspin = from_his_left,
        .left = from_his_left ? 0.4f : 0.3f,
        .centre = 0.3f,
        .right = from_his_left ? 0.3f : 0.4f,
        .halfway = 0.5f,
        .deep = 0.5f,
        .holds = curve(mind->chance_b, 0,0.8, 0.2,0.85, 0.9,0.9, 1,1),
        .timing = curve(mind->chance_b, 0,-0.2, 0.2,-0.1, 0.5,0, 1,0.1),
        .aiming = curve(mind->chance_a, 0,0.3, 0.5,0.7, 0.9,0.9, 1,1),
        .misses = how_often_he_misses(a),
        .beyond = 0.2f,
        .comes_in = true,
    };
}

const Play SERVE_BY_BUTTON = { .serve = serves_by_button };
const Play SERVE_BY_STICK = { .serve = serves_by_stick };
const Play SERVE_AND_COME_IN = { .serve = serves_and_volleys };
const Play SPIN_SERVE_AND_COME_IN = { .serve = serves_spin_and_volleys };
