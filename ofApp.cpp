//
//  ofApp.cpp  —  Black Hole Simulation
//
//  
#include "ofApp.h"

static const int   NUM_STARS  = 300;
static const float STAR_FIELD = 650.f;
static const float INSPIRAL_RATE = 0.012f;

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::allocateFbo() {
	trailFbo.allocate(ofGetWidth(), ofGetHeight(), GL_RGBA);
	trailFbo.begin();
	ofClear(0, 0, 0, 255);
	trailFbo.end();
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::setup() {
	ofSetFrameRate(60);
	ofSetBackgroundAuto(true);
	ofBackground(0);
	ofSetCircleResolution(120);

	hasSecondBH  = false;
	shootMode    = false;
	binaryPhase  = 0.f;
	binaryRadius = 0.f;

	attractor.setup(0, 0, 200.f, 0.f);

	gui.setup("Controls", "settings.xml", 10, 10);
	gui.add(bgAlpha.setup    ("BG Alpha",       30,    0,    255));
	gui.add(numMovers.setup  ("Num Movers",     10,    0,    80));
	gui.add(trailLength.setup("Trail Len",      30,    5,    120));
	gui.add(bhMass.setup     ("BH Mass",        200,   20,   800));
	gui.add(bhSpin.setup     ("BH Spin (a)",    0.0,   0.0,  0.998));
	gui.add(moverMass.setup  ("Mover Mass",     2.0,   0.5,  10));
	gui.add(enablePull.setup ("Geodesic Pull",  true));
	gui.add(pullStrength.setup("Pull Str",      1.0,   0.0,  2.0));
	gui.add(pushStrength.setup("Push Str",      1.0,   0.0,  2.0));
	gui.add(photonBurst.setup ("Photon Burst",  3,     1,    20));
	gui.add(photonSpread.setup("Photon Spread", 0.12f, 0.0f, 0.6f));
	gui.add(photonSpeed.setup ("Photon Speed",  5.0f,  2.0f, 12.0f));

	prevNumMovers = numMovers;
	allocateFbo();
	resetScene();
}

ofVec2f ofApp::screenToWorld(int sx, int sy) {
	return ofVec2f(sx - ofGetWidth() * 0.5f, sy - ofGetHeight() * 0.5f);
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::spawnStars(int count) {
	stars.clear();
	for (int i = 0; i < count; i++) {
		Star s;
		s.pos        = ofVec2f(ofRandom(-STAR_FIELD, STAR_FIELD), ofRandom(-STAR_FIELD, STAR_FIELD));
		s.brightness = ofRandom(0.2f, 1.0f);
		s.radius     = ofRandom(0.4f, 1.8f);
		s.twinkle    = ofRandom(TWO_PI);
		stars.push_back(s);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
Mover ofApp::makeMover() {
	Mover m;
	// Pick nearest / primary BH as anchor
	ofVec2f bhPos = attractor.position;
	float   Rs    = attractor.currentRadius;
	float   bMass = attractor.mass;
	m.setup(bhPos, Rs, bMass, -1);  // -1 = random band
	m.mass     = moverMass;
	m.maxTrail = trailLength;
	return m;
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::resetScene() {
	hasSecondBH  = false;
	binaryPhase  = 0.f;
	binaryRadius = 0.f;
	attractor.setup(0, 0, 200.f, (float)bhSpin);
	bhMass = 200.f;

	movers.clear();
	photons.clear();
	spawnStars(NUM_STARS);

	int count = numMovers;
	for (int i = 0; i < count; i++) {
		Mover m;
		m.setup(attractor.position, attractor.currentRadius, attractor.mass, i % 3);
		m.mass     = moverMass;
		m.maxTrail = trailLength;
		movers.push_back(m);
	}
	prevNumMovers = count;

	trailFbo.begin();
	ofClear(0, 0, 0, 255);
	trailFbo.end();
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::shootPhotons(ofVec2f worldPos, int count, float spreadRad) {
	ofVec2f towardBH = (attractor.position - worldPos).getNormalized();
	float   baseAng  = atan2(towardBH.y, towardBH.x);
	for (int i = 0; i < count; i++) {
		float offset = (count == 1) ? 0.f : ofMap(i, 0, count-1, -spreadRad, spreadRad);
		float ang = baseAng + offset;
		ofVec2f dir(cos(ang), sin(ang));
		Photon ph;
		ph.setup(worldPos, worldPos + dir * 300.f, photonSpeed);
		photons.push_back(ph);
	}
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::updateBinaryInspiral() {
	if (!hasSecondBH) return;

	ofVec2f delta     = attractor2.position - attractor.position;
	float   sep       = delta.length();
	float   totalMass = attractor.mass + attractor2.mass;
	float   decayRate = INSPIRAL_RATE * totalMass * 0.001f
					  / max(sep * sep * 0.0001f, 0.01f);
	decayRate = ofClamp(decayRate, 0.002f, 0.08f);

	ofVec2f com = (attractor.position  * attractor.mass
				 + attractor2.position * attractor2.mass) / totalMass;

	ofVec2f d1 = attractor.position  - com;
	ofVec2f d2 = attractor2.position - com;
	ofVec2f t1(-d1.y, d1.x); t1.normalize();
	ofVec2f t2(-d2.y, d2.x); t2.normalize();
	float spinFactor = ofClamp(sep / 400.f, 0.f, 1.f);

	attractor.position  += (com - attractor.position)  * decayRate + t1 * spinFactor * decayRate * sep * 0.12f;
	attractor2.position += (com - attractor2.position) * decayRate + t2 * spinFactor * decayRate * sep * 0.12f;

	bool merged = attractor.updateInspiral(sep);
	attractor2.updateInspiral(sep);

	if (merged) {
		ofVec2f mergePos = (attractor.position  * attractor.mass
						  + attractor2.position * attractor2.mass) / totalMass;
		attractor.position = mergePos;
		attractor.triggerMerger(attractor2.mass, attractor2.position);
		bhMass      = attractor.mass;
		hasSecondBH = false;

		trailFbo.begin();
		ofSetColor(255, 255, 255, 80);
		ofFill();
		ofDrawRectangle(0, 0, ofGetWidth(), ofGetHeight());
		trailFbo.end();
	}
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::update() {
	attractor.mass      = bhMass;
	attractor.spinParam = ofClamp((float)bhSpin, 0.f, 0.998f);
	attractor.updateRipples();

	if (hasSecondBH) {
		attractor2.mass      = bhMass;
		attractor2.spinParam = ofClamp((float)bhSpin, 0.f, 0.998f);
		attractor2.updateRipples();
		updateBinaryInspiral();
	}

	if ((int)numMovers != prevNumMovers) {
		prevNumMovers = numMovers;
		resetScene();
		return;
	}

	vector<AttractorInfo> attrInfos;
	{ AttractorInfo ai; ai.pos=attractor.position; ai.Rs=attractor.currentRadius; ai.mass=attractor.mass; attrInfos.push_back(ai); }
	if (hasSecondBH) { AttractorInfo ai; ai.pos=attractor2.position; ai.Rs=attractor2.currentRadius; ai.mass=attractor2.mass; attrInfos.push_back(ai); }

	// Stars
	for (auto& s : stars) {
		s.twinkle += 0.04f;
		ofVec2f nearest  = attractor.position;
		float   nearDist = (s.pos - attractor.position).length();
		if (hasSecondBH) {
			float d2 = (s.pos - attractor2.position).length();
			if (d2 < nearDist) { nearest = attractor2.position; nearDist = d2; }
		}
		if (nearDist > attractor.currentRadius * 2.f) {
			ofVec2f dir = (nearest - s.pos).getNormalized();
			float pull = ofClamp(attractor.mass * 0.00003f / (nearDist * nearDist * 0.0001f + 1.f), 0.f, 0.08f);
			s.pos += dir * pull;
		} else {
			s.pos        = ofVec2f(ofRandom(-STAR_FIELD, STAR_FIELD), ofRandom(-STAR_FIELD, STAR_FIELD));
			s.brightness = ofRandom(0.2f, 1.0f);
		}
	}

	// ── Movers: update + auto-respawn ─────────────────────────────────────────
	int respawnCount = 0;
	for (auto& m : movers) {
		m.mass     = moverMass;
		m.maxTrail = trailLength;
		bool absorbed = m.update(enablePull, pullStrength, pushStrength, attrInfos);
		if (absorbed) {
			// Find which BH absorbed it and flash it
			float d1 = (m.absorbTarget - attractor.position).length();
			if (hasSecondBH) {
				float d2 = (m.absorbTarget - attractor2.position).length();
				if (d2 < d1) { attractor2.absorb(m.mass); }
				else          { attractor.absorb(m.mass); bhMass = attractor.mass; }
			} else {
				attractor.absorb(m.mass);
				bhMass = attractor.mass;
			}
			respawnCount++;
		}
	}

	// Remove fully dead movers (animation finished)
	movers.erase(remove_if(movers.begin(), movers.end(),
		[](const Mover& m){ return !m.alive && m.opacity <= 0.f && m.sparks.empty(); }),
		movers.end());

	// Respawn one new mover for each that was absorbed, keeping pool at numMovers
	// Count only living/animating movers toward the target
	int living = (int)count_if(movers.begin(), movers.end(), [](const Mover& m){ return m.alive || m.beingAbsorbed; });
	int target = (int)numMovers;
	int toSpawn = target - living;
	for (int i = 0; i < toSpawn; i++) {
		movers.push_back(makeMover());
	}

	// Photons
	vector<pair<ofVec2f,float>> bhList;
	bhList.push_back({attractor.position, attractor.currentRadius});
	if (hasSecondBH) bhList.push_back({attractor2.position, attractor2.currentRadius});

	for (auto& p : photons) {
		bool absorbed = p.update(bhList);
		if (absorbed) {
			float d1 = (p.pos - attractor.position).length();
			if (hasSecondBH) {
				float d2 = (p.pos - attractor2.position).length();
				if (d2 < d1) attractor2.absorbPhoton();
				else          attractor.absorbPhoton();
			} else {
				attractor.absorbPhoton();
			}
		}
	}
	photons.erase(remove_if(photons.begin(), photons.end(),
		[](const Photon& p){ return !p.alive && p.opacity <= 0.f; }), photons.end());
	while ((int)photons.size() > 300) photons.erase(photons.begin());
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::draw() {
	trailFbo.begin();
	ofEnableAlphaBlending();
	ofSetColor(0, 0, 0, (int)(float)bgAlpha);
	ofFill();
	ofDrawRectangle(0, 0, ofGetWidth(), ofGetHeight());

	ofPushMatrix();
	ofTranslate(ofGetWidth() * 0.5f, ofGetHeight() * 0.5f);

	ofFill();
	for (auto& s : stars) {
		float shimmer = 0.7f + 0.3f * sin(s.twinkle);
		float a       = s.brightness * shimmer * 190.f;

		// Bend apparent position away from each BH (gravitational lensing)
		ofVec2f apparentPos = s.pos;
		ofVec2f bhList2[2]  = { attractor.position, attractor2.position };
		int     bhCount     = hasSecondBH ? 2 : 1;
		for (int b = 0; b < bhCount; b++) {
			ofVec2f delta   = s.pos - bhList2[b];
			float   r       = delta.length() + 0.001f;
			float   Rs      = (b == 0) ? attractor.currentRadius : attractor2.currentRadius;
			float   deflect = (Rs * Rs) / (r * r);
			apparentPos    += delta.getNormalized() * deflect * 60.f;
		}

		ofSetColor(200 + (int)(s.brightness * 55), 215, 255, (int)a);
		ofDrawCircle(apparentPos.x, apparentPos.y, s.radius * shimmer);
	}

	if (hasSecondBH && attractor.merging) {
		float str = attractor.inspiralStrength;
		ofSetLineWidth(0.5f + str * 2.f);
		ofSetColor(255, 200, 80, (int)(str * 80.f));
		ofNoFill();
		ofDrawLine(attractor.position.x, attractor.position.y,
				   attractor2.position.x, attractor2.position.y);
	}

	attractor.display();
	if (hasSecondBH) attractor2.display();

	// Movers always visible (orbit mode only hides photons)
	for (auto& m : movers) m.display();

	ofPopMatrix();
	trailFbo.end();

	ofSetColor(255);
	trailFbo.draw(0, 0);

	ofPushMatrix();
	ofTranslate(ofGetWidth() * 0.5f, ofGetHeight() * 0.5f);
	if (shootMode) {
		for (auto& p : photons) p.display();

		ofVec2f wm = screenToWorld(ofGetMouseX(), ofGetMouseY());
		ofNoFill();
		ofSetColor(255, 215, 60, 230);
		ofSetLineWidth(1.4f);
		ofDrawCircle(wm.x, wm.y, 10.f);
		ofDrawLine(wm.x - 18, wm.y, wm.x + 18, wm.y);
		ofDrawLine(wm.x, wm.y - 18, wm.x, wm.y + 18);
		ofSetColor(255, 215, 60, 120);
		ofSetLineWidth(0.8f);
		ofDrawLine(wm.x, wm.y, attractor.position.x, attractor.position.y);
	}
	ofPopMatrix();

	gui.draw();

	int hx = 12, hy = ofGetHeight() - 12;
	ofSetColor(80, 80, 80);
	ofDrawBitmapString("SPACE=reset  F=fullscreen  S=shoot/orbit  RClick=2nd BH (auto-inspiral)", hx, hy); hy -= 18;
	if (shootMode) ofSetColor(255, 215, 60); else ofSetColor(80, 80, 80);
	ofDrawBitmapString(shootMode ? "[S] SHOOT — click fires photons" : "[S] ORBIT — click spawns mover", hx, hy); hy -= 18;
	ofSetColor(80, 80, 80);
	string info = "Rs=" + ofToString(attractor.currentRadius,1) + " ISCO=" + ofToString(attractor.iscoRadius,1);
	if (hasSecondBH) {
		float sep = (attractor2.position - attractor.position).length();
		info += "  BH2 sep=" + ofToString(sep,0);
		if (attractor.merging) info += " INSPIRAL";
	}
	int living = (int)count_if(movers.begin(), movers.end(), [](const Mover& m){ return m.alive || m.beingAbsorbed; });
	ofDrawBitmapString(info + "  Ph:" + ofToString(photons.size()) + "  Mv:" + ofToString(living) + "/" + ofToString((int)numMovers) + "  FPS:" + ofToString(ofGetFrameRate(),1), hx, hy);
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::mousePressed(int x, int y, int button) {
	if (gui.getShape().inside(x, y)) return;
	ofVec2f wPos = screenToWorld(x, y);

	if (button == OF_MOUSE_BUTTON_LEFT) {
		if (shootMode) {
			shootPhotons(wPos, photonBurst, photonSpread);
		} else {
			// Manually spawn a mover near click position
			Mover m;
			ofVec2f ref = attractor.position;
			if (hasSecondBH) {
				float d1 = (wPos - attractor.position).length();
				float d2 = (wPos - attractor2.position).length();
				if (d2 < d1) ref = attractor2.position;
			}
			float r     = (wPos - ref).length();
			float angle = atan2(wPos.y - ref.y, wPos.x - ref.x);
			// Use setup but override position to where user clicked
			m.setup(ref, attractor.currentRadius, attractor.mass, -1);
			m.position = wPos;
			// Give it a tangential kick
			ofVec2f tang(-sin(angle), cos(angle));
			float vCirc  = sqrt(attractor.mass * 0.8f / max(r, 1.f));
			m.velocity   = tang * vCirc * ofRandom(0.5f, 1.2f);
			m.mass       = moverMass;
			m.maxTrail   = trailLength;
			movers.push_back(m);
			prevNumMovers = (int)count_if(movers.begin(), movers.end(), [](const Mover& mv){ return mv.alive || mv.beingAbsorbed; });
		}
	} else if (button == OF_MOUSE_BUTTON_RIGHT) {
		if (hasSecondBH) {
			float d = (wPos - attractor2.position).length();
			if (d < attractor2.currentRadius * 5.f) hasSecondBH = false;
			else attractor2.setup(wPos.x, wPos.y, bhMass, bhSpin);
		} else {
			attractor2.setup(wPos.x, wPos.y, bhMass, bhSpin);
			hasSecondBH = true;
		}
	}
}

// ─────────────────────────────────────────────────────────────────────────────
void ofApp::keyPressed(int key) {
	if (key == ' ')               resetScene();
	if (key == 'f' || key == 'F') ofToggleFullscreen();
	if (key == 's' || key == 'S') {
		shootMode = !shootMode;
		trailFbo.begin();
		ofClear(0, 0, 0, 255);
		trailFbo.end();
	}
}

void ofApp::windowResized(int w, int h) { allocateFbo(); }
