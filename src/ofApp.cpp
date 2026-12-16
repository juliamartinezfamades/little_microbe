#include "ofApp.h"
#include "ColonyShader.h"
#include "Colors.h"

void ofApp::setup() {
    ofSetFrameRate(60);
    ofSetWindowTitle("Little Microbe");
    ofSetCircleResolution(64);
    titleFont.load(OF_TTF_SANS, 26);
    textFont.load(OF_TTF_SANS, 11);
    setupBackground();

    shader.setupShaderFromSource(GL_VERTEX_SHADER, colonyVertexShader);
    shader.setupShaderFromSource(GL_FRAGMENT_SHADER, colonyFragmentShader);
    shader.linkProgram();

    ecosystem.setup();
    handControl.setup();
    sound.setup();
}

void ofApp::setupBackground() {
    background.setMode(OF_PRIMITIVE_TRIANGLE_FAN);
    background.addVertex({0, 0, 0});
    background.addVertex({Ecosystem::WIDTH, 0, 0});
    background.addVertex({Ecosystem::WIDTH, Ecosystem::HEIGHT, 0});
    background.addVertex({0, Ecosystem::HEIGHT, 0});
    background.addColor(ofColor(50, 43, 54));
    background.addColor(ofColor(62, 60, 64));
    background.addColor(ofColor(70, 66, 64));
    background.addColor(ofColor(58, 52, 56));
}

void ofApp::update() {
    handControl.update();
    updateGesture();

    float dt = std::min(ofGetLastFrameTime(), 0.05);
    ecosystem.update(dt, gesture, handPos);
    sound.update(ecosystem);
}

void ofApp::updateGesture() {
    if(keyGesture != Gesture::None) {
        gesture = keyGesture;
        handPos.x = ofGetMouseX() * (Ecosystem::WIDTH / (float)ofGetWidth());
        handPos.y = ofGetMouseY() * (Ecosystem::HEIGHT / (float)ofGetHeight());
    }
    else {
        gesture = handControl.gesture;
        handPos = handControl.pos;
    }
}

void ofApp::draw() {
    ofPushMatrix();
    ofScale(ofGetWidth() / (float)Ecosystem::WIDTH, ofGetHeight() / (float)Ecosystem::HEIGHT);
    ofSetColor(255);
    background.draw();
    drawColonies();

    ofNoFill();
    ofSetLineWidth(3);
    drawGestureRings();
    drawNewbornRings();
    drawSelection();
    ofSetLineWidth(1);
    ofFill();

    drawBanner();
    if(showInfo) drawEvolution();
    ofPopMatrix();

    if(showInfo) handControl.drawCamera();

    if(saveImage) {
        ofSaveScreen("microbe-" + ofGetTimestampString() + ".png");
        saveImage = false;
    }
}

void ofApp::drawColonies() {
    std::vector<const Colony *> sorted;
    for(const Colony & c : ecosystem.colonies) {
        if(c.id != ecosystem.heldId) sorted.push_back(&c);
    }
    std::sort(sorted.begin(), sorted.end(), [](const Colony * a, const Colony * b) {
        return a->radius > b->radius;
    });
    for(const Colony * c : sorted) drawColony(*c);

    Colony * held = ecosystem.find(ecosystem.heldId);
    if(held) drawColony(*held);
}

void ofApp::drawColony(const Colony & c) {
    ofPushMatrix();
    ofTranslate(c.pos.x, c.pos.y);
    drawBalls(c.balls, c.radius, c.reach, getColor(c.species, c.shownColor), c.seed);
    for(const Ball & f : c.food) {
        Ball centered = f;
        centered.offset = {0, 0};
        ofPushMatrix();
        ofTranslate(f.offset.x, f.offset.y);
        drawBalls({centered}, f.radius, f.radius, getColor(f.species, f.color), c.seed + f.color * 100);
        ofPopMatrix();
    }
    ofPopMatrix();
}

void ofApp::drawBalls(const std::vector<Ball> & balls, float radius, float reach, glm::vec3 color, float seed) {
    std::vector<glm::vec3> data;
    for(const Ball & b : balls) {
        data.push_back(glm::vec3(b.offset.x, b.offset.y, b.radius));
    }
    glm::vec3 rim = glm::mix(color, glm::vec3(0.99, 0.95, 0.88), 0.55f);

    shader.begin();
    shader.setUniform3fv("balls", &data[0].x, data.size());
    shader.setUniform1i("total", data.size());
    shader.setUniform3f("color", color);
    shader.setUniform3f("rim", rim);
    shader.setUniform1f("radius", radius);
    shader.setUniform1f("seed", seed);
    float side = reach * 1.3 + 15;
    ofDrawRectangle(-side, -side, side * 2, side * 2);
    shader.end();
}

void ofApp::drawGestureRings() {
    if(gesture == Gesture::None || gesture == Gesture::Move) return;

    for(int i = 0; i < 4; ++i) {
        float step = fmod(ofGetElapsedTimef() * 0.8 + i / 4.0, 1.0);
        if(gesture == Gesture::Attract) step = 1 - step;
        float alpha = 200 * (1 - step);
        if(gesture == Gesture::Reproduce) ofSetColor(190, 235, 140, alpha);
        else ofSetColor(255, alpha);
        ofDrawCircle(handPos, 15 + step * 130);
    }
}

void ofApp::drawNewbornRings() {
    for(const Colony & c : ecosystem.colonies) {
        if(c.age > 1.5) continue;
        ofSetColor(getOfColor(c.species, c.color, 255 * (1 - c.age / 1.5)));
        ofDrawCircle(c.pos, c.reach + 6 + c.age * 25);
    }
}

void ofApp::drawSelection() {
    if(gesture != Gesture::Move) return;

    Colony * held = ecosystem.find(ecosystem.heldId);
    Colony * touched = ecosystem.find(ecosystem.touchedId);
    if(held) {
        ofSetColor(255);
        ofDrawCircle(held->pos, held->radius + 14);
        if(held->flash > 0) {
            ofSetColor(getOfColor(held->species, 0.4, 255 * held->flash));
            ofDrawCircle(held->pos, held->radius + 14 + (1 - held->flash) * 60);
        }

        ofSetColor(getOfColor(held->species, 0.4, 200));
        float wave = 4 * sin(ofGetElapsedTimef() * 5);
        for(const Colony & c : ecosystem.colonies) {
            if(c.species != held->species || c.id == held->id) continue;
            ofDrawCircle(c.pos, c.radius + 10 + wave);
        }
    }
    else if(touched) {
        float timeLeft = 1 - ofClamp(ecosystem.touchTime / ecosystem.SELECT_TIME, 0, 1);
        ofSetColor(255);
        ofDrawCircle(touched->pos, touched->radius + 14 + timeLeft * 30);
    }

    ofFill();
    ofSetColor(20, 16, 22);
    ofDrawCircle(handPos, 9);
    ofSetColor(255);
    ofDrawCircle(handPos, 6);
}

void ofApp::drawBanner() {
    std::string title = handControl.hand.detected ? "HAND FOUND" : "SHOW YOUR HAND";
    std::string text = "fist: attract     open hand: disperse     thumb + index: reproduce     one finger: move";
    ofColor color(255, 255, 255, 170);

    if(gesture == Gesture::Attract) {
        title = "ATTRACTION";
        text = "the colonies come to your hand and join";
        color = ofColor(250, 215, 90);
    }
    if(gesture == Gesture::Disperse) {
        title = "DISPERSION";
        text = "the colonies run away and break into pieces";
        color = ofColor(245, 150, 170);
    }
    if(gesture == Gesture::Reproduce) {
        title = "REPRODUCTION";
        text = "the colonies have many babies with mutations";
        color = ofColor(170, 220, 130);
    }
    if(gesture == Gesture::Move) {
        title = "ONE FINGER";
        text = "put your finger on an organism to select it";
        color = ofColor(255);
    }
    Colony * held = ecosystem.find(ecosystem.heldId);
    if(held) {
        std::string name = speciesNames[held->species];
        title = "MOVING " + ofToUpper(name);
        text = "join it with the other " + name + " ones to make it bigger";
        color = getOfColor(held->species, 0.4);
    }

    float w = 640, h = 82;
    float center = Ecosystem::WIDTH / 2;
    float x = center - w / 2;
    float y = 14;
    drawBox(x, y, w, h);
    ofSetColor(color);
    if(gesture != Gesture::None) ofDrawRectRounded(x, y, 10, h, 5);
    drawCentered(titleFont, title, center, y + 42);
    ofSetColor(255, 220);
    drawCentered(textFont, text, center, y + 68);
}

void ofApp::drawEvolution() {
    float w = 690, h = 136;
    float x = Ecosystem::WIDTH - w - 10;
    float y = Ecosystem::HEIGHT - h - 10;
    drawBox(x, y, w, h);

    ofSetColor(255, 220);
    textFont.drawString("EVOLUTION", x + 16, y + 22);
    const std::string geneNames[] = {"color", "speed", "size"};
    for(int gene = 0; gene < 3; ++gene) {
        drawCentered(textFont, geneNames[gene], x + 245 + gene * 140, y + 22);
    }

    for(int s = 0; s < SPECIES; ++s) {
        const Stats & stats = ecosystem.stats[s];
        bool isDominant = s == ecosystem.dominant;
        float row = y + 46 + s * 25;

        ofSetColor(getOfColor(s, stats.avgColor));
        ofDrawCircle(x + 26, row - 5, isDominant ? 9 : 6);
        ofSetColor(255, 220);
        textFont.drawString(speciesNames[s], x + 42, row);
        textFont.drawString("gen " + ofToString((int)stats.avgGeneration), x + 100, row);
        for(int gene = 0; gene < 3; ++gene) {
            drawGene(x + 185 + gene * 140, row - 5, 120, s, gene);
        }
        if(isDominant) textFont.drawString("1st", x + w - 36, row);
    }

    std::string help = "1 reproduce   2 attract   3 disperse   mouse move   r restart   m mute   h hide   s save";
    std::string handText = "   hand " + ofToString((int)(handControl.score * 100)) + "%";
    ofSetColor(255, 130);
    textFont.drawString(help + handText, x + 16, y + h - 10);
}

void ofApp::drawGene(float x, float y, float w, int species, int gene) {
    if(gene == 0) {
        for(int i = 0; i < 32; ++i) {
            ofSetColor(getOfColor(species, i / 31.0));
            ofDrawRectangle(x + i * w / 32, y - 5, w / 32 + 0.5, 10);
        }
    }
    else {
        ofSetColor(255, 45);
        ofDrawRectangle(x, y - 5, w, 10);
    }
    ofSetColor(255, 200);
    ofDrawRectangle(x + w / 2 - 1, y - 10, 2, 20);

    for(const Colony & c : ecosystem.colonies) {
        if(c.species != species) continue;
        float dotX = x + getGenePosition(c, gene) * w;
        ofSetColor(20, 16, 22);
        ofDrawCircle(dotX, y, 6);
        ofSetColor(getOfColor(species, c.color));
        ofDrawCircle(dotX, y, 4.5);
    }
}

float ofApp::getGenePosition(const Colony & c, int gene) {
    float position = c.color;
    if(gene == 1) position = 0.5 + log(c.speed / 40) / (2 * log(3));
    if(gene == 2) position = 0.5 + log(c.size) / (2 * log(2.5));
    return ofClamp(position, 0, 1);
}

void ofApp::drawBox(float x, float y, float w, float h) {
    ofSetColor(20, 16, 22, 190);
    ofDrawRectRounded(x, y, w, h, 14);
}

void ofApp::drawCentered(const ofTrueTypeFont & font, const std::string & text, float x, float y) {
    font.drawString(text, x - font.stringWidth(text) / 2, y);
}

void ofApp::exit() {
    sound.close();
}

void ofApp::keyPressed(int key) {
    switch(key) {
        case '1': keyGesture = Gesture::Reproduce; break;
        case '2': keyGesture = Gesture::Attract; break;
        case '3': keyGesture = Gesture::Disperse; break;
        case 'r': ecosystem.setup(); break;
        case 'm': sound.mute = !sound.mute; break;
        case 'h': showInfo = !showInfo; break;
        case 's': saveImage = true; break;
    }
}

void ofApp::keyReleased(int key) {
    if(key == '1' || key == '2' || key == '3') keyGesture = Gesture::None;
}

void ofApp::mousePressed(int x, int y, int button) {
    keyGesture = Gesture::Move;
}

void ofApp::mouseReleased(int x, int y, int button) {
    keyGesture = Gesture::None;
}
