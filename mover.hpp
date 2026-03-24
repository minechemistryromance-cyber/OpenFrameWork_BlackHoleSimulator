//
//  mover.hpp  —  Cartesian N-body physics, absorption sparks, respawn
//

#ifndef mover_hpp
#define mover_hpp

#include "ofMain.h"

struct AttractorInfo {
	ofVec2f pos;
	float   Rs;
	float   mass;
};

// A tiny spark emitted when a mover is absorbed
struct Spark {
	ofVec2f pos, vel;
	float   life;      // 1→0
	ofColor col;
};

class Mover {
public:
	Mover();

	// spawnBand: 0=near, 1=mid, 2=far  — controls initial distance bracket
	void setup(ofVec2f bhPos, float Rs, float bhMass, int spawnBand = -1);

	// Returns true the frame this mover crosses the event horizon
	bool update(bool enablePull, float pullStr, float pushStr,
				const vector<AttractorInfo>& attractors);

	void display();

	// Call after update() returns true to emit sparks at absorption point
	void emitSparks(ofVec2f absPos);

	ofVec2f         position;
	ofVec2f         velocity;
	float           mass;
	vector<ofVec2f> trail;
	int             maxTrail;

	enum Type { DUST, ASTEROID, STAR, HOTSTAR };
	Type  type;
	bool  alive;
	bool  beingAbsorbed;   // true for a few frames while shrinking into BH
	float absorbT;         // 0→1 absorption animation progress
	ofVec2f absorbTarget;  // BH centre to spiral toward
	float   opacity;

	vector<Spark> sparks;

private:
	void updateSparks();

	// Cached nearest black hole for display effects
	ofVec2f primaryBHPos;
	float   primaryBHRadius;
};

#endif
