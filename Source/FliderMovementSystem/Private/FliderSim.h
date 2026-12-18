#pragma once
#include <mutex>

struct FliderVec3 { float X, Y, Z; };
struct FliderQuat { float X, Y, Z, W; };

// Represents the state of a flider
struct FFliderState
{
	FliderVec3 Position = { 0, 0, 0 };
	FliderVec3 Velocity = { 0, 0, 0 };
	FliderQuat Rotation = { 0, 0, 0, 1 };
	float Throttle = 0;
};

// A simulator class meant to fake the flight of a flider
// Holds the current state of the flider and updates it over time
class FliderSim
{
public:
	FliderSim(const FFliderState& initialState) : CurrentState_(initialState) {}
	void Update(float DeltaTime); // Thread safe update of position based on velocity
	void SetState(const FFliderState& newState);
	FFliderState GetState(); // Thread safe getter - Returns a copy
	
private:
	std::mutex StateMtx_;
	FFliderState CurrentState_;
	
};
