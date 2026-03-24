//
//  attractor.cpp
//

#include "attractor.hpp"

static const float BH_SCALE = 1.8f;

Attractor::Attractor() {
	discAngle        = 0.f;
	spinParam        = 0.f;
	mass             = 200.f;
	G                = 1.f;
	horizonFlash     = 0.f;
	photonFlash      = 0.f;
	mergerFlash      = 0.f;
	merging          = false;
	justMerged       = false;
	inspiralStrength = 0.f;
	currentRadius    = sqrt(mass) * 2.f * BH_SCALE;
	photonRingRadius = currentRadius * 1.5f;
	iscoRadius       = currentRadius * 3.f;
	ergoRadius       = currentRadius;
}

void Attractor::setup(float x, float y, float m, float spin) {
	position         = ofVec2f(x, y);
	mass             = m;
	G                = 1.f;
	spinParam        = ofClamp(spin, 0.f, 0.998f);
	horizonFlash     = 0.f;
	photonFlash      = 0.f;
	mergerFlash      = 0.f;
	merging          = false;
	justMerged       = false;
	inspiralStrength = 0.f;
	currentRadius    = sqrt(mass) * 2.f * BH_SCALE;
	photonRingRadius = currentRadius * 1.5f;
	iscoRadius       = currentRadius * (1.f + 2.f * (1.f - spinParam));
	iscoRadius       = ofClamp(iscoRadius, currentRadius * 1.05f, currentRadius * 3.f);
	ergoRadius       = currentRadius * (1.f + spinParam);
	rippleRadii.clear();
	rippleAlphas.clear();
}

ofVec2f Attractor::attract(const Mover& mover) {
	ofVec2f dir  = position - mover.position;
	float   dist = ofClamp(dir.length(), 5.f, 25.f);
	float   str  = (G * mass * mover.mass) / (dist * dist);
	dir.normalize();
	return dir * str;
}

void Attractor::absorb(float massGained) {
	mass += massGained * 0.1f;
	horizonFlash = 1.0f;
	rippleRadii.push_back(currentRadius);
	rippleAlphas.push_back(1.f);
}

void Attractor::absorbPhoton() {
	photonFlash  = 1.0f;
	horizonFlash = ofClamp(horizonFlash + 0.4f, 0.f, 1.f);
	rippleRadii.push_back(currentRadius * 0.9f);
	rippleAlphas.push_back(0.6f);
}

// ── Inspiral ──────────────────────────────────────────────────────────────────
bool Attractor::updateInspiral(float sep, float dt) {
	justMerged = false;

	float mergeThresh = currentRadius * 2.5f;
	if (sep < mergeThresh) {
		justMerged = true;
		return true;
	}

	float maxSep = 500.f;
	inspiralStrength = ofClamp(1.f - (sep / maxSep), 0.f, 1.f);
	inspiralStrength = inspiralStrength * inspiralStrength * inspiralStrength;

	merging = (sep < 300.f);

	if (merging && ofGetFrameNum() % 8 == 0) {
		float alpha = 0.3f + inspiralStrength * 0.5f;
		rippleRadii.push_back(currentRadius);
		rippleAlphas.push_back(alpha);
	}

	return false;
}

void Attractor::triggerMerger(float otherMass, ofVec2f /*otherPos*/) {
	mass        += otherMass;
	mergerFlash  = 1.f;
	horizonFlash = 1.f;

	for (int i = 0; i < 6; i++) {
		rippleRadii.push_back(currentRadius + i * 15.f);
		rippleAlphas.push_back(1.f - i * 0.12f);
	}
	currentRadius    = sqrt(mass) * 2.f * BH_SCALE;
	photonRingRadius = currentRadius * 1.5f;
	iscoRadius       = currentRadius * (1.f + 2.f * (1.f - spinParam));
	iscoRadius       = ofClamp(iscoRadius, currentRadius * 1.05f, currentRadius * 3.f);
	ergoRadius       = currentRadius * (1.f + spinParam);
}

// ─────────────────────────────────────────────────────────────────────────────
void Attractor::updateRipples() {
	currentRadius    = sqrt(mass) * 2.f * BH_SCALE;
	photonRingRadius = currentRadius * 1.5f;
	iscoRadius       = currentRadius * (1.f + 2.f * (1.f - spinParam));
	iscoRadius       = ofClamp(iscoRadius, currentRadius * 1.05f, currentRadius * 3.f);
	ergoRadius       = currentRadius * (1.f + spinParam);
	discAngle       += 0.003f + spinParam * 0.005f;

	horizonFlash = ofClamp(horizonFlash - 0.025f, 0.f, 1.f);
	photonFlash  = ofClamp(photonFlash  - 0.06f,  0.f, 1.f);
	mergerFlash  = ofClamp(mergerFlash  - 0.012f, 0.f, 1.f);

	for (int i = (int)rippleRadii.size() - 1; i >= 0; i--) {
		rippleRadii[i]  += 2.2f;
		rippleAlphas[i] -= 0.012f;
		if (rippleAlphas[i] <= 0.f) {
			rippleRadii.erase(rippleRadii.begin() + i);
			rippleAlphas.erase(rippleAlphas.begin() + i);
		}
	}
}

// ── LENSING GLOW ─────────────────────────────────────────────────────────────
void Attractor::drawLensingGlow() {
	ofNoFill();
	ofSetLineWidth(1.f);
	float base = photonRingRadius;
	for (int i = 1; i <= 10; i++) {
		float r = base + i * base * 0.35f;
		float a = 28.f / (float)i;
		ofSetColor(180, 210, 255, (int)a);
		ofDrawCircle(position.x, position.y, r);
	}
}

// ── ERGOSPHERE ────────────────────────────────────────────────────────────────
void Attractor::drawErgosphere() {
	if (spinParam < 0.1f) return;
	ofNoFill();
	for (int i = 0; i < 6; i++) {
		float t   = (float)i / 6.f;
		float r   = ofLerp(currentRadius * 1.02f, ergoRadius, t);
		float a   = (1.f - t) * spinParam * 32.f;
		float hue = fmod(discAngle * 30.f + t * 40.f, 255.f);
		ofSetColor(ofColor::fromHsb(hue, 180, 255, (int)a));
		ofSetLineWidth(1.5f);
		ofDrawCircle(position.x, position.y, r);
	}
}

// ── ISCO RING ─────────────────────────────────────────────────────────────────
void Attractor::drawISCORing() {
	ofFill();
	ofSetColor(255, 190, 60, 30);
	for (int i = 0; i < 80; i++) {
		if (i % 2 == 0) continue;
		float a = (float)i / 80.f * TWO_PI;
		ofDrawCircle(position.x + iscoRadius * cos(a),
					 position.y + iscoRadius * sin(a), 1.2f);
	}
}

// ── ACCRETION DISC ────────────────────────────────────────────────────────────
void Attractor::drawAccretionDisc() {
	ofFill();
	float innerR = photonRingRadius * 1.05f;
	float outerR = currentRadius * 4.8f;
	int   rings  = 22;
	int   segs   = 100;

	// #4 — disc temperature responds to BH mass
	// Low mass = hot orange-white core, high mass = blue-white (X-ray binary)
	float tempFactor = ofClamp((mass - 100.f) / 600.f, 0.f, 1.f);

	for (int ri = 0; ri < rings; ri++) {
		float t = (float)ri / (float)(rings - 1);
		float baseR, baseG, baseB;

		if (t < 0.35f) {
			float u = t / 0.35f;
			baseR = ofLerp(255, ofLerp(255, 180, tempFactor), u);
			baseG = ofLerp(255, 215, u);
			baseB = ofLerp(ofLerp(80, 255, tempFactor), 60, u);
		} else {
			float u = (t - 0.35f) / 0.65f;
			baseR = ofLerp(ofLerp(255, 180, tempFactor), 160, u);
			baseG = ofLerp(215,  30, u);
			baseB = ofLerp( 60,   5, u);
		}

		float baseAlpha = ofLerp(230.f, 18.f, t);
		float ringR     = ofLerp(innerR, outerR, t);
		float v         = sqrt(ofClamp(currentRadius / (2.f * ringR), 0.f, 0.95f));
		float gamma     = 1.f / sqrt(1.f - v * v);
		float grav      = sqrt(ofClamp(1.f - currentRadius / ringR, 0.f, 1.f));

		// #7 — gravitational redshift: inner disc light climbs out and reddens
		float gravRedshift = (1.f - grav) * 60.f;

		for (int si = 0; si < segs; si++) {
			float a0    = (float)si       / (float)segs * TWO_PI + discAngle;
			float a1    = (float)(si + 1) / (float)segs * TWO_PI + discAngle;
			float amid  = (a0 + a1) * 0.5f;
			float bproj = v * cos(amid);
			float g     = (1.f / (gamma * (1.f - bproj))) * grav;
			if (bproj > 0.f) g *= (1.f + spinParam * 0.4f);
			float g4 = g * g * g * g;
			float dr = (bproj < 0) ? -bproj * 50 : 0;
			float db = (bproj > 0) ?  bproj * 70 : 0;

			ofSetColor(
				ofClamp((baseR + dr + gravRedshift) * g, 0, 255),
				ofClamp( baseG                      * g, 0, 255),
				ofClamp((baseB + db - gravRedshift) * g, 0, 255),
				ofClamp(baseAlpha * ofClamp(g4, 0, 3.f),  0, 255));

			float nextR = ofClamp(ofLerp(innerR, outerR, (float)(ri+1)/(float)(rings-1)), innerR, outerR);
			ofVec2f p0(position.x + ringR  * cos(a0), position.y + ringR  * sin(a0));
			ofVec2f p1(position.x + ringR  * cos(a1), position.y + ringR  * sin(a1));
			ofVec2f p2(position.x + nextR  * cos(a1), position.y + nextR  * sin(a1));
			ofVec2f p3(position.x + nextR  * cos(a0), position.y + nextR  * sin(a0));
			ofDrawTriangle(p0, p1, p2);
			ofDrawTriangle(p0, p2, p3);
		}
	}
}

// ── PHOTON RING ───────────────────────────────────────────────────────────────
void Attractor::drawPhotonRing() {
	ofNoFill();
	for (int i = 5; i >= 0; i--) {
		float r = photonRingRadius + i * 1.8f;
		float w = (i == 0) ? 1.2f : 2.5f + (float)i;
		ofSetLineWidth(w);

		// #5 — ring pulses and colour-shifts on absorption events
		float boost = 1.f + photonFlash * 2.5f + horizonFlash * 1.2f;
		float a = (i == 0) ? ofClamp(240.f * boost, 0, 255)
						   : ofClamp(70.f / (float)(i + 1) * boost, 0, 255);

		
		// Shift toward blue-white on photon hit, orange-white on mass absorption
		int cr = (int)ofClamp(255 - photonFlash * 60.f + horizonFlash * 20.f, 0, 255);
		int cb = (int)ofClamp(255 + photonFlash * 80.f - horizonFlash * 80.f, 0, 255);
		ofSetColor(cr, 255, cb, (int)a);
		ofSetColor(cr, 255, cb, (int)a);
		ofDrawCircle(position.x, position.y, r);
	}
}

// ── SECONDARY IMAGE ARC ───────────────────────────────────────────────────────
void Attractor::drawSecondaryImageArc() {
	ofNoFill();
	ofSetLineWidth(0.9f);
	float r    = photonRingRadius * 1.12f;
	int   segs = 70;
	for (int half = 0; half < 2; half++) {
		float base = (half == 0) ? 0.f : PI;
		for (int i = 0; i < segs; i++) {
			float a0  = base + discAngle + (float)i       / (float)segs * PI;
			float a1  = base + discAngle + (float)(i + 1) / (float)segs * PI;
			float brt = sin((float)i / (float)segs * PI);
			ofSetColor(255, 170, 70, (int)(brt * 26.f));
			ofDrawLine(position.x + r * cos(a0), position.y + r * sin(a0),
					   position.x + r * cos(a1), position.y + r * sin(a1));
		}
	}
}

// ── EVENT HORIZON ─────────────────────────────────────────────────────────────
void Attractor::drawEventHorizon() {
	ofFill();
	float cr = currentRadius;

	ofSetColor(255, 100,  15, 10);  ofDrawCircle(position.x, position.y, cr * 2.2f);
	ofSetColor(255, 140,  30, 20);  ofDrawCircle(position.x, position.y, cr * 1.7f);
	ofSetColor(255, 190,  70, 34);  ofDrawCircle(position.x, position.y, cr * 1.3f);
	ofSetColor(255, 220, 120, 55);  ofDrawCircle(position.x, position.y, cr * 1.1f);

	if (merging && inspiralStrength > 0.f) {
		float is = inspiralStrength;
		ofSetColor(255, (int)(80 * (1.f - is)), 0, (int)(is * 60.f));
		ofDrawCircle(position.x, position.y, cr * (1.35f + is * 0.3f));
	}

	ofSetColor(0, 0, 0, 255);
	ofDrawCircle(position.x, position.y, cr);
}

// ── HORIZON GLOW ─────────────────────────────────────────────────────────────
void Attractor::drawHorizonGlow() {
	if (horizonFlash <= 0.f && photonFlash <= 0.f) return;
	ofFill();
	float cr = currentRadius;
	if (horizonFlash > 0.f) {
		float hf = horizonFlash;
		ofSetColor(255, 200,  80, (int)(hf * 190.f)); ofDrawCircle(position.x, position.y, cr * 2.8f);
		ofSetColor(255, 240, 180, (int)(hf * 230.f)); ofDrawCircle(position.x, position.y, cr * 2.0f);
		ofSetColor(255, 255, 255, (int)(hf * 190.f)); ofDrawCircle(position.x, position.y, cr * 1.3f);
	}
	if (photonFlash > 0.f) {
		float pf = photonFlash;
		ofSetColor(160, 210, 255, (int)(pf * 130.f)); ofDrawCircle(position.x, position.y, cr * 3.2f);
		ofSetColor(200, 230, 255, (int)(pf * 210.f)); ofDrawCircle(position.x, position.y, cr * 1.6f);
		ofSetColor(255, 255, 255, (int)(pf * 255.f)); ofDrawCircle(position.x, position.y, cr * 1.05f);
	}
}

// ── MERGER FLASH ─────────────────────────────────────────────────────────────
void Attractor::drawMergerFlash() {
	if (mergerFlash <= 0.f) return;
	ofFill();
	float cr = currentRadius;
	float mf = mergerFlash;
	ofSetColor(255, 255, 255, (int)(mf * 255.f)); ofDrawCircle(position.x, position.y, cr * (1.f + (1.f - mf) * 4.f));
	ofSetColor(200, 240, 255, (int)(mf * 180.f)); ofDrawCircle(position.x, position.y, cr * (1.f + (1.f - mf) * 6.f));
	ofSetColor(255, 220, 120, (int)(mf * 220.f)); ofDrawCircle(position.x, position.y, cr * 2.f);
	ofSetColor(255, 255, 255, (int)(mf * 255.f)); ofDrawCircle(position.x, position.y, cr * 1.2f);
}

// ── RIPPLES ───────────────────────────────────────────────────────────────────
void Attractor::drawRipples() {
	ofNoFill();
	ofSetLineWidth(0.8f);
	for (int i = 0; i < (int)rippleRadii.size(); i++) {
		float a = rippleAlphas[i];
		if (merging)
			ofSetColor(100, 220, 255, (int)(a * 160.f));
		else
			ofSetColor(120, 200, 255, (int)(a * 130.f));
		ofDrawCircle(position.x, position.y, rippleRadii[i]);
	}
}

// ── display ───────────────────────────────────────────────────────────────────
void Attractor::display() {
	drawLensingGlow();
	drawErgosphere();
	drawAccretionDisc();
	drawSecondaryImageArc();
	drawISCORing();
	drawPhotonRing();
	drawEventHorizon();
	drawHorizonGlow();
	drawMergerFlash();
	drawRipples();
}
