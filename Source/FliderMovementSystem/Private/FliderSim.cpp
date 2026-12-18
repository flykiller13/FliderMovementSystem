#include "FliderSim.h"

using namespace std;

void FliderSim::Update(float DeltaTime)
{
	lock_guard<mutex> Lock(StateMtx_);
	
	CurrentState_.Position.X += CurrentState_.Velocity.X * DeltaTime;
	CurrentState_.Position.Y += CurrentState_.Velocity.Y * DeltaTime;
	CurrentState_.Position.Z += CurrentState_.Velocity.Z * DeltaTime;
	
}

void FliderSim::SetState(const FFliderState& newState)
{
	lock_guard<mutex> Lock(StateMtx_);
	
	CurrentState_ = newState;
}

FFliderState FliderSim::GetState()
{
	lock_guard<mutex> Lock(StateMtx_);
	
	return CurrentState_;
}

