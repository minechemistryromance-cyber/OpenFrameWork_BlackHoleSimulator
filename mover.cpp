//
//  mover.cpp
//

#include "mover.hpp"

Mover::Mover()
	: mass(1.f)
	, maxTrail(40)
	, type(DUST)
	, alive(true)
	, beingAbsorbed(false)
	, absorbT(0.f)
	, opacity(1.f)
	, primaryBHPos(0, 0)
	, primaryBHRadius(1.f) {
	velocity = ofVec2f(0, 0);
}

void Mover::setup(ofVec2f bhPos, float Rs, float bhMass, int spawnBand) {
	alive          = true;
	beingAbsorbed  = false;
	absorbT        = 0.f;
	opacity        = 1.f;
	trail.clear();
	sparks.clear();

	primaryBHPos    = bhPos;
	primaryBHRadius = Rs;

	// near: just outside ISCO, mid: medium, far: wide field
	float minR, maxR;
	int band = (spawnBand >= 0) ? spawnBand : (int)(ofRandom(3.f));
	switch (band) {
		case 0:  minR = Rs * 3.5f;  maxR = Rs * 6.f;  break;
		case 1:  minR = Rs * 6.f;   maxR = Rs * 14.f; break;
		default: minR = Rs * 14.f;  maxR = Rs * 28.f; break;
	}

	float r     = ofRandom(minR, maxR);
	float angle = ofRandom(TWO_PI);
	position    = bhPos + ofVec2f(cos(angle), sin(angle)) * r;

	// Circular speed + random eccentricity so paths vary
	float vCirc = sqrt(bhMass * 0.8f / r);
	float sign  = (ofRandom(1.f) > 0.5f) ? 1.f : -1.f;
	ofVec2f tang(-sin(angle), cos(angle));
	float ecc   = ofRandom(0.3f, 1.35f);   // <1 = ellipse, >1 = flyby/escape
	velocity    = tang * vCirc * ecc * sign;

	float roll = ofRandom(1.f);
	if      (roll < 0.40f) type = DUST;
	else if (roll < 0.65f) type = ASTEROID;
	else if (roll < 0.85f) type = STAR;
	else                   type = HOTSTAR;

	mass = (type == DUST)     ? ofRandom(0.5f, 1.5f)
		 : (type == ASTEROID) ? ofRandom(1.f,  3.f)
							  : ofRandom(2.f,  6.f);
}

bool Mover::update(bool enablePull, float pullStr, float /*pushStr*/,
				   const vector<AttractorInfo>& attractors) {
	updateSparks();

	// Absorption animation: spiral into BH centre over ~20 frames
	if (beingAbsorbed) {
		absorbT  += 0.055f;
		position  = position.interpolate(absorbTarget, 0.18f);
		opacity   = ofClamp(1.f - absorbT, 0.f, 1.f);

		trail.push_back(position);
		if ((int)trail.size() > maxTrail) trail.erase(trail.begin());

		if (absorbT >= 1.f) {
			alive   = false;
			opacity = 0.f;
		}
		return false;
	}

	if (!alive) {
		opacity -= 0.04f;
		if (opacity < 0.f) opacity = 0.f;
		return false;
	}

	ofVec2f accel(0, 0);
	bool    hitHorizon = false;
	int     hitIdx     = -1;

	float nearestDist = FLT_MAX;
	float nearestRs   = 1.f;
	ofVec2f nearestPos = primaryBHPos;

	for (int i = 0; i < (int)attractors.size(); i++) {
		const auto& a = attractors[i];
		ofVec2f delta = a.pos - position;
		float dist    = delta.length();

		if (dist < nearestDist) {
			nearestDist = dist;
			nearestRs   = a.Rs;
			nearestPos  = a.pos;
		}

		if (dist < a.Rs) {
			hitHorizon = true;
			hitIdx     = i;
			break;
		}

		if (enablePull) {
			float softR = max(dist, a.Rs * 1.1f);
			float mag   = a.mass * pullStr / (softR * softR);
			mag        *= (1.f + 1.5f * a.Rs / softR);  // GR-ish softening
			accel      += delta.getNormalized() * mag;
		}
	}

	primaryBHPos    = nearestPos;
	primaryBHRadius = nearestRs;

	if (hitHorizon) {
		beingAbsorbed = true;
		absorbTarget  = attractors[hitIdx].pos;
		absorbT       = 0.f;
		emitSparks(position);
		return true;   // tell ofApp: flash BH + respawn
	}

	velocity += accel;

	float spd = velocity.length();
	if (spd > 18.f) {
		velocity = velocity.getNormalized() * 18.f;
	}

	// Gravitational time dilation: slow asymptotically near horizon
	float safeDist = max(nearestDist, nearestRs * 1.01f);
	float timeDilation = sqrt(max(0.001f, 1.f - nearestRs / safeDist));

	position += velocity * timeDilation;

	trail.push_back(position);
	if ((int)trail.size() > maxTrail) trail.erase(trail.begin());

	return false;
}

void Mover::emitSparks(ofVec2f absPos) {
	int count = (type == DUST) ? 6 : (type == ASTEROID) ? 10 : 16;

	for (int i = 0; i < count; i++) {
		Spark s;
		s.pos  = absPos;

		float ang = ofRandom(TWO_PI);
		s.vel  = ofVec2f(cos(ang), sin(ang)) * ofRandom(1.5f, 5.f);
		s.life = 1.f;

		switch (type) {
			case DUST:     s.col = ofColor(255, 140,  40, 220); break;
			case ASTEROID: s.col = ofColor(200, 200, 220, 220); break;
			case STAR:     s.col = ofColor(255, 240, 160, 255); break;
			case HOTSTAR:  s.col = ofColor(160, 210, 255, 255); break;
		}

		sparks.push_back(s);
	}
}

void Mover::updateSparks() {
	for (auto& s : sparks) {
		s.pos  += s.vel;
		s.vel  *= 0.92f;
		s.life -= 0.045f;
	}

	sparks.erase(remove_if(sparks.begin(), sparks.end(),
		[](const Spark& s) { return s.life <= 0.f; }),
		sparks.end());
}

void Mover::display() {
	ofFill();

	// Absorption sparks
	for (auto& s : sparks) {
		ofColor c = s.col;
		c.a = (int)(s.life * s.life * 220.f);
		ofSetColor(c);
		ofDrawCircle(s.pos.x, s.pos.y, 1.5f + s.life * 2.f);
	}

	if (opacity <= 0.f) return;

	// Trails
	for (int i = 1; i < (int)trail.size(); i++) {
		float t = (float)i / (float)trail.size();
		float a = t * opacity;

		switch (type) {
			case DUST:     ofSetColor(255, 140,  30, (int)(a * 130)); break;
			case ASTEROID: ofSetColor(180, 180, 200, (int)(a * 170)); break;
			case STAR:     ofSetColor(255, 220, 120, (int)(a * 210)); break;
			case HOTSTAR:  ofSetColor(160, 210, 255, (int)(a * 230)); break;
		}

		ofSetLineWidth(0.5f + t * 1.3f);
		ofDrawLine(trail[i - 1].x, trail[i - 1].y, trail[i].x, trail[i].y);
	}

	// Viewer at screen center for Doppler-ish color shift
	ofVec2f viewerPos(ofGetWidth() * 0.5f, ofGetHeight() * 0.5f);
	ofVec2f toViewer = (viewerPos - position).getNormalized();

	float vRadial = velocity.dot(toViewer) / 18.f;
	vRadial = ofClamp(vRadial, -1.f, 1.f);

	float dopplerR = vRadial * 70.f;
	float dopplerB = -vRadial * 70.f;

	float sz = 2.5f;

	switch (type) {
		case DUST:
			ofSetColor(ofClamp(255 + dopplerR, 0.f, 255.f),
					   ofClamp(160 - abs(dopplerR) * 0.5f, 0.f, 255.f),
					   ofClamp(50 + dopplerB, 0.f, 255.f),
					   opacity * 210);
			sz = 2.2f;
			break;

		case ASTEROID:
			ofSetColor(ofClamp(200 + dopplerR, 0.f, 255.f),
					   200,
					   ofClamp(220 + dopplerB, 0.f, 255.f),
					   opacity * 240);
			sz = 3.f;
			break;

		case STAR:
			ofSetColor(255, 240, ofClamp(160 + dopplerB * 2.f, 0.f, 255.f), opacity * 70);
			ofDrawCircle(position.x, position.y, 7.f);

			ofSetColor(ofClamp(255 + dopplerR, 0.f, 255.f),
					   255,
					   ofClamp(200 + dopplerB, 0.f, 255.f),
					   opacity * 255);
			sz = 2.8f;
			break;

		case HOTSTAR:
			ofSetColor(ofClamp(180 + dopplerR, 0.f, 255.f),
					   220,
					   ofClamp(255 + dopplerB, 0.f, 255.f),
					   opacity * 70);
			ofDrawCircle(position.x, position.y, 8.f);

			ofSetColor(ofClamp(220 + dopplerR, 0.f, 255.f),
					   240,
					   ofClamp(255 + dopplerB, 0.f, 255.f),
					   opacity * 255);
			sz = 2.8f;
			break;
	}

	// Tidal stretch: elongate toward nearest BH
	ofVec2f radial = primaryBHPos - position;
	float distBH = radial.length();

	if (distBH > 0.001f) {
		radial.normalize();
	}

	float tidal = ofClamp(40.f / max(distBH, 1.f), 0.f, 2.5f);
	float angleDeg = atan2(radial.y, radial.x) * RAD_TO_DEG;

	ofPushMatrix();
	ofTranslate(position.x, position.y);
	ofRotateDeg(angleDeg);
	ofDrawEllipse(0, 0, sz * (1.f + tidal), sz / (1.f + tidal * 0.4f));
	ofPopMatrix();
}
