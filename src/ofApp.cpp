#include "ofApp.h"
#include "ColonyShader.h"

void ofApp::setup() {
    ofSetFrameRate(60);
    ofSetWindowTitle("Little Microbe");

    ecosystem.setup();
    shader.setupShaderFromSource(GL_VERTEX_SHADER, colonyVertexShader);
    shader.setupShaderFromSource(GL_FRAGMENT_SHADER, colonyFragmentShader);
    shader.linkProgram();

    background.setMode(OF_PRIMITIVE_TRIANGLE_FAN);
    background.addVertex({0, 0, 0});
    background.addVertex({Ecosystem::WIDTH, 0, 0});
    background.addVertex({Ecosystem::WIDTH, Ecosystem::HEIGHT, 0});
    background.addVertex({0, Ecosystem::HEIGHT, 0});
    background.addColor(ofColor(66, 58, 64));
    background.addColor(ofColor(82, 88, 78));
    background.addColor(ofColor(88, 92, 76));
    background.addColor(ofColor(76, 76, 64));

    modelLoaded = model.load("model");
    if(modelLoaded) {
        model.setup({"input_1"}, {"Identity", "Identity_1", "Identity_2"});
        model.setIdleTime(16);
        model.startThread();
    }
    else {
        ofLogError("LittleMicrobe") << "hand model not found in bin/data/model";
    }
    camera.setup(640, 480);

    ofSoundStreamSettings settings;
    settings.setOutListener(this);
    settings.sampleRate = 44100;
    settings.numOutputChannels = 2;
    settings.numInputChannels = 0;
    settings.bufferSize = 512;
    soundStream.setup(settings);
}

void ofApp::update() {
    updateHand();

    Gesture current = gesture;
    glm::vec2 pos = handPos;
    if(keyGesture != Gesture::None) {
        current = keyGesture;
        pos = glm::vec2(ofGetMouseX(), ofGetMouseY());
    }

    float dt = std::min(ofGetLastFrameTime(), 0.05);
    pos.x *= Ecosystem::WIDTH / (float)ofGetWidth();
    pos.y *= Ecosystem::HEIGHT / (float)ofGetHeight();
    ecosystem.update(dt, current, pos);

    const float note[Ecosystem::SPECIES] = {110, 220, 330};
    for(int s = 0; s < Ecosystem::SPECIES; ++s) {
        targetVolume[s] = sqrt(std::min(1.0f, ecosystem.cover[s] * 3));
        targetPitch[s] = note[s] * ecosystem.avgSpeed[s] / 40;
        targetPulse[s] = ofMap(ecosystem.avgSize[s], 0.5, 2, 6, 0.5, true);
    }
}

void ofApp::updateHand() {
    camera.update();
    if(!modelLoaded) return;

    if(camera.isFrameNew()) {
        ofPixels pixels = camera.getPixels();
        pixels.resize(nnSize, nnSize);
        input = ofxTF2::pixelsToTensor(pixels);
        input = cppflow::cast(input, TF_UINT8, TF_FLOAT);
        input = cppflow::div(input, {255.0f});
        input = cppflow::expand_dims(input, 0);
        newInput = true;
    }
    if(newInput && model.readyForInput()) {
        model.update(input);
        newInput = false;
    }

    if(model.isOutputNew()) {
        auto outputs = model.getOutputs();
        std::vector<float> palm, landmark;
        ofxTF2::tensorToVector(outputs[0], hand.positions);
        ofxTF2::tensorToVector(outputs[1], landmark);
        ofxTF2::tensorToVector(outputs[2], palm);
        hand.palm = palm[0];
        hand.landmark = landmark[0];
        hand.detected = hand.palm >= 0.01 && hand.landmark >= 0.25;

        Gesture seen = Gesture::None;
        if(hand.detected) {
            seen = detectGesture();
            glm::vec3 center = hand.getPointAtIndex(9);
            handPos.x = (1 - center.x / nnSize) * ofGetWidth();
            handPos.y = center.y / nnSize * ofGetHeight();
        }

        timesSeen = (seen == lastSeen) ? timesSeen + 1 : 1;
        lastSeen = seen;
        if(timesSeen >= 4) gesture = seen;
    }
}

Gesture ofApp::detectGesture() {
    auto distance = [this](int a, int b) {
        glm::vec3 pa = hand.getPointAtIndex(a);
        glm::vec3 pb = hand.getPointAtIndex(b);
        return glm::distance(glm::vec2(pa.x, pa.y), glm::vec2(pb.x, pb.y));
    };

    bool index = distance(0, 8) > 1.1 * distance(0, 6);
    bool middle = distance(0, 12) > 1.1 * distance(0, 10);
    bool ring = distance(0, 16) > 1.1 * distance(0, 14);
    bool pinky = distance(0, 20) > 1.1 * distance(0, 18);
    int open = index + middle + ring + pinky;

    float palmLength = distance(0, 9);
    bool pinch = distance(4, 8) < 0.35 * palmLength;

    if(pinch && middle && ring) return Gesture::Reproduce;
    if(open == 4) return Gesture::Disperse;
    if(open == 0) return Gesture::Attract;
    return Gesture::None;
}

void ofApp::draw() {
    std::vector<const Colony *> sorted;
    for(const Colony & c : ecosystem.colonies) sorted.push_back(&c);
    std::sort(sorted.begin(), sorted.end(), [](const Colony * a, const Colony * b) {
        return a->radius > b->radius;
    });

    ofPushMatrix();
    ofScale(ofGetWidth() / (float)Ecosystem::WIDTH, ofGetHeight() / (float)Ecosystem::HEIGHT);
    ofSetColor(255);
    background.draw();
    for(const Colony * c : sorted) drawColony(*c);
    ofPopMatrix();

    Gesture current = (keyGesture != Gesture::None) ? keyGesture : gesture;
    if(current == Gesture::Attract || current == Gesture::Disperse) {
        glm::vec2 pos = (keyGesture != Gesture::None) ? glm::vec2(ofGetMouseX(), ofGetMouseY()) : handPos;
        ofNoFill();
        ofSetColor(255, 120);
        ofDrawCircle(pos.x, pos.y, 30 + 8 * sin(ofGetElapsedTimef() * 6));
        ofFill();
    }

    if(!showInfo) return;

    if(camera.isInitialized()) {
        float w = 240, h = 180;
        ofPushMatrix();
            ofTranslate(w + 10, ofGetHeight() - h - 10);
            ofScale(-1, 1);
            ofSetColor(255);
            camera.draw(0, 0, w, h);
            if(hand.detected) {
                ofScale(w / nnSize, h / nnSize);
                hand.drawLines();
            }
        ofPopMatrix();
        ofFill();
    }

    const std::string gestureNames[] = {"-", "REPRODUCE", "ATTRACT", "DISPERSE"};
    const std::string speciesNames[] = {"cream ", "yellow", "orange"};
    std::string text = "gesture: " + gestureNames[(int)current] + "   fps: " + ofToString((int)ofGetFrameRate()) + "\n\n";
    for(int s = 0; s < Ecosystem::SPECIES; ++s) {
        text += speciesNames[s] + "  colonies " + ofToString(ecosystem.count[s], 0, 2, ' ');
        text += "  cover " + ofToString(ecosystem.cover[s] * 100, 0, 2, ' ') + "%";
        text += "  speed " + ofToString(ecosystem.avgSpeed[s], 0, 2, ' ');
        text += "  size " + ofToString(ecosystem.avgSize[s], 2);
        text += (s == ecosystem.dominant ? "  dominant\n" : "\n");
    }
    text += "\nopen hand: disperse   fist: attract   thumb + index: reproduce\n";
    text += "keys: 1 reproduce  2 attract  3 disperse  r restart  m mute  h hide  s save image";
    ofSetColor(255);
    ofDrawBitmapStringHighlight(text, 20, 30);
}

void ofApp::drawColony(const Colony & c) {
    ofPushMatrix();
    ofTranslate(c.pos.x, c.pos.y);
    drawBalls(c.balls, c.radius, c.reach, c.color, c.seed);
    for(const Ball & f : c.food) {
        ofPushMatrix();
        ofTranslate(f.offset.x, f.offset.y);
        Ball inside = f;
        inside.offset = {0, 0};
        drawBalls({inside}, f.radius, f.radius, f.color, c.seed + f.color * 100);
        ofPopMatrix();
    }
    ofPopMatrix();
}

void ofApp::drawBalls(const std::vector<Ball> & balls, float radius, float reach, float color, float seed) {
    std::vector<glm::vec3> data;
    for(const Ball & b : balls) {
        data.push_back(glm::vec3(b.offset.x, b.offset.y, b.radius));
    }
    glm::vec3 body = getColor(color);
    glm::vec3 rim = glm::mix(body, glm::vec3(0.99, 0.95, 0.86), 0.72f);

    float side = reach * 1.3 + 15;
    shader.begin();
    shader.setUniform3fv("balls", &data[0].x, data.size());
    shader.setUniform1i("total", data.size());
    shader.setUniform3f("color", body);
    shader.setUniform3f("rim", rim);
    shader.setUniform1f("radius", radius);
    shader.setUniform1f("seed", seed);
    ofDrawRectangle(-side, -side, side * 2, side * 2);
    shader.end();
}

glm::vec3 ofApp::getColor(float color) {
    glm::vec3 cream(0.99, 0.93, 0.82);
    glm::vec3 yellow(0.96, 0.79, 0.10);
    glm::vec3 orange(0.93, 0.44, 0.22);
    if(color < 0.5) return glm::mix(cream, yellow, ofMap(color, 0.05, 0.5, 0, 1, true));
    return glm::mix(yellow, orange, ofMap(color, 0.5, 0.95, 0, 1, true));
}

void ofApp::audioOut(ofSoundBuffer & buffer) {
    float rate = buffer.getSampleRate();
    for(std::size_t i = 0; i < buffer.getNumFrames(); ++i) {
        float mix = 0;
        for(int s = 0; s < Ecosystem::SPECIES; ++s) {
            float wantedVolume = mute ? 0.0f : targetVolume[s].load();
            volume[s] += (wantedVolume - volume[s]) * 0.0005f;
            pitch[s] += (targetPitch[s] - pitch[s]) * 0.0005f;

            phase[s] = fmod(phase[s] + pitch[s] / rate, 1.0f);
            pulsePhase[s] = fmod(pulsePhase[s] + targetPulse[s] / rate, 1.0f);

            float wave = sin(phase[s] * TWO_PI);
            if(s == 1) wave = 4 * fabs(phase[s] - 0.5f) - 1;
            if(s == 2) wave = 0.5f * tanh(4 * sin(phase[s] * TWO_PI));

            float pulse = 0.7f + 0.3f * sin(pulsePhase[s] * TWO_PI);
            mix += wave * volume[s] * pulse;
        }
        mix *= 0.15f;
        for(std::size_t c = 0; c < buffer.getNumChannels(); ++c) {
            buffer[i * buffer.getNumChannels() + c] = mix;
        }
    }
}

void ofApp::exit() {
    soundStream.close();
}

void ofApp::keyPressed(int key) {
    switch(key) {
        case '1': keyGesture = Gesture::Reproduce; break;
        case '2': keyGesture = Gesture::Attract; break;
        case '3': keyGesture = Gesture::Disperse; break;
        case 'r': ecosystem.setup(); break;
        case 'm': mute = !mute; break;
        case 'h': showInfo = !showInfo; break;
        case 's': ofSaveScreen("microbe-" + ofGetTimestampString() + ".png"); break;
    }
}

void ofApp::keyReleased(int key) {
    if(key == '1' || key == '2' || key == '3') keyGesture = Gesture::None;
}
