#pragma once

class IPXManagerClass;

// Moves IPXManagerClass to DLL memory so it can hold 9 connections (10 players).
// See Spawner.Connections.cpp.
class IPXConnections
{
public:
	static bool Apply();

	// The live manager object (relocated once Apply() succeeded).
	static IPXManagerClass* Instance();
};