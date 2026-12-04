#pragma once

// Moves the engine's 8-entry end-of-game score arrays into SPAWNER_MAX_PLAYERS-entry arrays.
// See Spawner.ScoreArrays.cpp.
class ScoreArrays
{
public:
	static bool Apply();
};
