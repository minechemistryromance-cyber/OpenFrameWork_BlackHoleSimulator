//
//  attractor.hpp
//

#ifndef attractor_hpp
#define attractor_hpp

#include "ofMain.h"
#include "mover.hpp"

class Attractor {
public:
	Attractor();
	void    setup(float x, float y, float m, float spin = 0.0f);
	ofVec2f attract(const Mover& mover);
	void    absorb(float massGained);
	void    absorbPhoton();
	void    updateRipples();
	void    display();

	// ── Merger ────────────────────────────────────────────────────────────────
	// Call every frame when two BHs exist. Returns true the frame they merge.
	// sep = current separation between the two BHs.
	bool    updateInspiral(float sep, float dt = 1.f);
	void    triggerMerger(float otherMass, ofVec2f otherPos);

	ofVec2f position;
	float   mass;
	float   G;
	float   currentRadius;
	float   photonRingRadius;
	float   iscoRadius;
	float   spinParam;
	float   ergoRadius;
	float   discAngle;

	// Inspiral / merger state
	bool    merging         = false;   // currently spiralling in
	bool    justMerged      = false;   // true for one frame after merge
	float   mergerFlash     = 0.f;     // 0..1 big white flash
	float   inspiralStrength= 0.f;     // grows as separation shrinks

	// Absorption flashes
	float   horizonFlash    = 0.f;
	float   photonFlash     = 0.f;

	vector<float> rippleRadii;
	vector<float> rippleAlphas;

private:
	void drawLensingGlow();
	void drawErgosphere();
	void drawAccretionDisc();
	void drawPhotonRing();
	void drawSecondaryImageArc();
	void drawISCORing();
	void drawEventHorizon();
	void drawHorizonGlow();
	void drawRipples();
	void drawMergerFlash();
};

#endif
