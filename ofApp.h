//
//  ofApp.h  —  Black Hole Simulation (inspiral + merger)
//

#pragma once

#include "ofMain.h"
#include "ofxGui.h"
#include "mover.hpp"
#include "attractor.hpp"
#include "photon.hpp"

struct Star {
	ofVec2f pos;
	float   brightness;
	float   radius;
	float   twinkle;
};

class ofApp : public ofBaseApp {
public:
	void setup()  override;
	void update() override;
	void draw()   override;

	void keyPressed(int key)               override;
	void mousePressed(int x, int y, int b) override;
	void windowResized(int w, int h)       override;

	void resetScene();
	void spawnStars(int count);
	void shootPhotons(ofVec2f worldPos, int count, float spreadRad);
	void  updateBinaryInspiral();
	Mover makeMover();
	ofVec2f screenToWorld(int sx, int sy);

	ofFbo   trailFbo;
	void    allocateFbo();

	Attractor       attractor;
	Attractor       attractor2;
	bool            hasSecondBH  = false;

	// Binary orbit state
	float           binaryPhase  = 0.f;
	float           binaryRadius = 0.f;

	vector<Mover>   movers;
	vector<Photon>  photons;
	vector<Star>    stars;

	bool  shootMode        = false;
	int   prevNumMovers    = 10;
	float prevBgAlpha      = 30.f;

	ofxPanel        gui;
	ofxFloatSlider  bgAlpha;
	ofxIntSlider    numMovers;
	ofxIntSlider    trailLength;
	ofxFloatSlider  bhMass;
	ofxFloatSlider  bhSpin;
	ofxFloatSlider  moverMass;
	ofxToggle       enablePull;
	ofxFloatSlider  pullStrength;
	ofxFloatSlider  pushStrength;
	ofxIntSlider    photonBurst;
	ofxFloatSlider  photonSpread;
	ofxFloatSlider  photonSpeed;
};
