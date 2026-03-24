//
//  photon.hpp
//  Photons travel at fixed speed, deflected by GR bending formula.
//  Trail is drawn OUTSIDE the FBO (screen-space) so it doesn't persist.
//

#ifndef photon_hpp
#define photon_hpp

#include "ofMain.h"

class Photon {
public:
	Photon() {}

	void setup(ofVec2f worldPos, ofVec2f worldTarget, float speed = 5.f) {
		pos    = worldPos;
		vel    = (worldTarget - worldPos).getNormalized() * speed;
		this->speed = speed;
		alive  = true;
		opacity= 1.f;
		age    = 0;
		maxAge = 500;
		trail.clear();
		absorbed = false;
	}

	// Returns true if this photon was absorbed this frame (for flash trigger)
	bool update(const vector<pair<ofVec2f, float>>& attractors) {
		if (!alive) {
			opacity -= 0.05f;
			if (opacity < 0.f) opacity = 0.f;
			return false;
		}

		ofVec2f totalAccel(0, 0);
		for (auto& [bhPos, Rs] : attractors) {
			ofVec2f delta = bhPos - pos;
			float   r     = delta.length();
			if (r < 1.f) r = 1.f;
			if (r < Rs) {
				alive    = false;
				absorbed = true;
				opacity  = 0.f;   // trail gone immediately on absorption
				trail.clear();
				return true;      // absorbed this frame
			}
			float mag = 2.f * Rs / (r * r);
			totalAccel += delta.getNormalized() * mag;
		}

		vel += totalAccel;
		float spd = vel.length();
		if (spd > 0.01f) vel = vel.getNormalized() * speed;
		pos += vel;

		trail.push_back(pos);
		if ((int)trail.size() > maxTrail) trail.erase(trail.begin());

		age++;
		if (age > maxAge - 60)
			opacity = ofMap(age, maxAge - 60, maxAge, 1.f, 0.f, true);
		if (age >= maxAge) { alive = false; opacity = 0.f; }
		return false;
	}

	void display() {
		if (opacity <= 0.f) return;

		// Trail — bright gold-white, higher alpha than before
		for (int i = 1; i < (int)trail.size(); i++) {
			float t = (float)i / (float)trail.size();
			float a = t * t * 255.f * opacity;   // max 255, was 200
			ofSetColor(255, 245, 170, (int)a);
			ofSetLineWidth(1.0f + t * 1.2f);
			ofDrawLine(trail[i-1].x, trail[i-1].y, trail[i].x, trail[i].y);
		}

		// Head glow
		if (alive) {
			ofFill();
			ofSetColor(255, 255, 200, (int)(100 * opacity));
			ofDrawCircle(pos.x, pos.y, 5.f);
			ofSetColor(255, 255, 255, (int)(255 * opacity));
			ofDrawCircle(pos.x, pos.y, 2.f);
		}
	}

	ofVec2f         pos, vel;
	vector<ofVec2f> trail;
	bool            alive    = true;
	bool            absorbed = false;
	float           opacity  = 1.f;
	int             age      = 0;
	int             maxAge   = 500;
	int             maxTrail = 80;
	float           speed    = 5.f;
};

#endif
