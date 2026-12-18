#include "FliderSimRunner.h"

FliderSimRunner::FliderSimRunner(): SimThread(), bIsRunning(false), Sim(FFliderState())
{
	
}

FliderSimRunner::~FliderSimRunner()
{
	Stop();
}

void FliderSimRunner::ThreadLoop()
{
	// High precision clock for timing
	using clock = std::chrono::steady_clock;
	
	const auto fixedDeltaTime = std::chrono::milliseconds(16); // ~60Hz
	constexpr float dt = 0.016f;
	auto nextUpdate = clock::now();

	while (bIsRunning) {
		// Process incoming data here
		// This data should come from an external location but we simulate simple forward movement
		Sim.Update(dt); 

		// Sleep until the next fixed interval to save CPU cycles
		nextUpdate += fixedDeltaTime;
		std::this_thread::sleep_until(nextUpdate);
	}
}

void FliderSimRunner::Start(const FFliderState& InitialState)
{
	if (bIsRunning) // already running
	{
		return;
	}
	
	Sim.SetState(InitialState);
	
	bIsRunning = true;
	SimThread = std::thread(&FliderSimRunner::ThreadLoop, this);
}

void FliderSimRunner::Stop()
{
	bIsRunning = false;
	if (SimThread.joinable()) {
		SimThread.join();
	}
}
