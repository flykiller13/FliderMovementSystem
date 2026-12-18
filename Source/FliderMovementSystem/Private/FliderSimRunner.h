#pragma once

#include <thread>
#include <chrono>
#include <atomic>

#include "FliderSim.h"

// A class meant to run a deterministic simulation of a flider
// on a separate thread
class FliderSimRunner {
public:
	FliderSimRunner();
	~FliderSimRunner();
	
	void Start(const FFliderState& InitialState);
	void Stop();
	
	FFliderState GetState() { return Sim.GetState(); }
	
private:
	std::thread SimThread;
	std::atomic<bool> bIsRunning;

	void ThreadLoop();
	
	FliderSim Sim;
};
