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
    float w = Ecosystem::WIDTH, h = Ecosystem::HEIGHT;
    background.addVertices({{0, 0, 0}, {w, 0, 0}, {w, h, 0}, {0, h, 0}});
    background.addColors({ofColor(50, 43, 54), ofColor(62, 60, 64), ofColor(70, 66, 64), ofColor(58, 52, 56)});
}

void ofApp::update() {
    handControl.update();
    updateGesture();

    float dt = std::min(ofGetLastFrameTime(), 0.05);
    ecosystem.update(dt, gesture, handPos);
    sound.update(ecosystem);
    updateCalibration();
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
    drawCalibration();
    ofPopMatrix();

    if(showInfo) {
        handControl.drawCamera();
        drawHelp();
    }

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
        ofPushMatrix();
        ofTranslate(f.offset.x, f.offset.y);
        drawBalls({{{0, 0}, f.radius}}, f.radius, f.radius, getColor(f.species, f.color), c.seed + f.color * 100);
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
    std::string text = "fist: attract     open hand: disperse     OK sign: reproduce     one finger: move";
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
    float w = 300, h = 150, gap = 10;
    float x = Ecosystem::WIDTH - SPECIES * (w + gap);
    float y = Ecosystem::HEIGHT - h - gap;

    std::string caption = "HOW EACH SPECIES HAS CHANGED SINCE THE START  (white line = start)";
    drawBox(x, y - 34, textFont.stringWidth(caption) + 28, 26);
    ofSetColor(255, 210);
    textFont.drawString(caption, x + 14, y - 16);

    for(int s = 0; s < SPECIES; ++s) {
        drawSpeciesCard(s, x + s * (w + gap), y, w, h);
    }
}

void ofApp::drawSpeciesCard(int species, float x, float y, float w, float h) {
    const Stats & stats = ecosystem.stats[species];
    drawBox(x, y, w, h);
    if(species == ecosystem.dominant) {
        ofNoFill();
        ofSetLineWidth(2);
        ofSetColor(getOfColor(species, 0.4));
        ofDrawRectRounded(x, y, w, h, 14);
        ofSetLineWidth(1);
        ofFill();
    }

    ofSetColor(getOfColor(species, stats.avgColor));
    ofDrawCircle(x + 24, y + 24, 9);
    ofSetColor(255);
    std::string name = ofToUpper(speciesNames[species]);
    textFont.drawString(name, x + 42, y + 29);
    if(species == ecosystem.dominant) {
        ofSetColor(getOfColor(species, 0.4));
        textFont.drawString("is winning", x + 50 + textFont.stringWidth(name), y + 29);
    }
    std::string generation = "generation " + ofToString((int)stats.avgGeneration);
    ofSetColor(255, 150);
    textFont.drawString(generation, x + w - 14 - textFont.stringWidth(generation), y + 29);

    float row = y + 58;
    ofSetColor(255, 200);
    textFont.drawString("space", x + 14, row + 4);
    drawShare(species, x + 70, row, w - 84);

    const std::string geneNames[] = {"color", "speed", "size"};
    for(int gene = 0; gene < 3; ++gene) {
        row += 25;
        ofSetColor(255, 200);
        textFont.drawString(geneNames[gene], x + 14, row + 4);
        drawGene(species, gene, x + 70, row, 140);
        std::string change = describeChange(gene, gene == 0 ? stats.avgColor : gene == 1 ? stats.avgSpeed : stats.avgSize);
        ofSetColor(255, change == "same" ? 110 : 230);
        textFont.drawString(change, x + w - 14 - textFont.stringWidth(change), row + 4);
    }
}

void ofApp::drawShare(int species, float x, float y, float w) {
    float total = 0;
    for(const Stats & s : ecosystem.stats) total += s.cover;
    float share = total > 0 ? ecosystem.stats[species].cover / total : 0;
    std::string percent = ofToString((int)round(share * 100)) + "%";

    float barW = w - 46;
    ofSetColor(255, 40);
    ofDrawRectRounded(x, y - 5, barW, 10, 5);
    ofSetColor(getOfColor(species, 0.4));
    ofDrawRectRounded(x, y - 5, std::max(10.0f, barW * share), 10, 5);
    ofSetColor(255, 230);
    textFont.drawString(percent, x + w - textFont.stringWidth(percent), y + 4);
}

void ofApp::drawGene(int species, int gene, float x, float y, float w) {
    if(gene == 0) {
        for(int i = 0; i < 28; ++i) {
            ofSetColor(getOfColor(species, i / 27.0));
            ofDrawRectangle(x + i * w / 28, y - 3, w / 28 + 0.5, 6);
        }
    }
    else {
        ofSetColor(255, 40);
        ofDrawRectangle(x, y - 3, w, 6);
    }
    ofSetColor(255, 140);
    ofDrawRectangle(x + w / 2 - 1, y - 8, 2, 16);

    for(const Colony & c : ecosystem.colonies) {
        if(c.species != species) continue;
        float value = gene == 0 ? c.color : gene == 1 ? c.speed : c.size;
        ofSetColor(getOfColor(species, c.color, 120));
        ofDrawCircle(x + getGenePosition(gene, value) * w, y, 3);
    }

    const Stats & stats = ecosystem.stats[species];
    float average = gene == 0 ? stats.avgColor : gene == 1 ? stats.avgSpeed : stats.avgSize;
    float averageX = x + getGenePosition(gene, average) * w;
    ofSetColor(255);
    ofDrawCircle(averageX, y, 7);
    ofSetColor(getOfColor(species, stats.avgColor));
    ofDrawCircle(averageX, y, 5);
}

float ofApp::getGenePosition(int gene, float value) {
    float position = value;
    if(gene == 1) position = 0.5 + log(value / 40) / (2 * log(3));
    if(gene == 2) position = 0.5 + log(value) / (2 * log(2.5));
    return ofClamp(position, 0, 1);
}

std::string ofApp::describeChange(int gene, float value) {
    const std::string more[] = {"darker", "faster", "bigger"};
    const std::string less[] = {"lighter", "slower", "smaller"};
    float change = gene == 0 ? (value - 0.5f) * 2 : gene == 1 ? value / 40 - 1 : value - 1;
    if(change > 0.05) return more[gene];
    if(change < -0.05) return less[gene];
    return "same";
}

void ofApp::drawHelp() {
    std::vector<std::string> lines = {
        "KEYS",
        "1  reproduce     2  attract",
        "3  disperse      mouse  move",
        "r  restart   m  mute   h  hide   s  save",
        "",
        "CAMERA",
        "sees a hand: " + ofToString((int)(handControl.score * 100)) + "%  (needs 75%)"
    };
    if(handControl.hand.detected) {
        bool touching = handControl.thumbToIndex < 0.5;
        lines.push_back("open fingers: " + (handControl.openFingers.empty() ? "none" : handControl.openFingers));
        lines.push_back(std::string("thumb touches index: ") + (touching ? "yes" : "no"));
    }

    float w = 0;
    for(const std::string & line : lines) w = std::max(w, textFont.stringWidth(line));
    float h = lines.size() * 16 + 10;
    float x = 10, y = ofGetHeight() - 190 - h - 8;
    ofSetColor(20, 16, 22, 190);
    ofDrawRectRounded(x, y, w + 20, h, 10);
    for(std::size_t i = 0; i < lines.size(); ++i) {
        bool title = lines[i] == "KEYS" || lines[i] == "CAMERA";
        ofSetColor(255, title ? 220 : 160);
        textFont.drawString(lines[i], x + 10, y + 20 + i * 16);
    }
}

const std::string calibrationPoses[] = {"NO HAND", "ONE FINGER", "OK SIGN", "FIST", "OPEN HAND", "ONE FINGER", "OK SIGN"};
const int CALIBRATION_STEPS = 7;
const float CALIBRATION_READY = 3, CALIBRATION_HOLD = 6;

void ofApp::updateCalibration() {
    if(calibrationStart < 0) return;
    float time = ofGetElapsedTimef() - calibrationStart;
    int step = time / (CALIBRATION_READY + CALIBRATION_HOLD);
    if(step >= CALIBRATION_STEPS) {
        calibrationStart = -1;
        calibrationLog.close();
        return;
    }
    if(!calibrationLog.is_open()) calibrationLog.open(ofToDataPath("hand-calibration.csv"));
    bool holding = time - step * (CALIBRATION_READY + CALIBRATION_HOLD) > CALIBRATION_READY;
    if(!holding || !handControl.newHand) return;

    calibrationLog << step << "," << calibrationPoses[step] << "," << handControl.rawScore << "," << handControl.score << "," << handControl.hand.detected << "," << (int)handControl.gesture;
    for(float p : handControl.hand.positions) calibrationLog << "," << p;
    calibrationLog << "\n";
}

void ofApp::drawCalibration() {
    if(calibrationStart < 0) return;
    float time = ofGetElapsedTimef() - calibrationStart;
    int step = std::min((int)(time / (CALIBRATION_READY + CALIBRATION_HOLD)), CALIBRATION_STEPS - 1);
    float inStep = time - step * (CALIBRATION_READY + CALIBRATION_HOLD);
    bool holding = inStep > CALIBRATION_READY;
    std::string title = calibrationPoses[step];
    std::string text = holding ? "hold it still: " + ofToString((int)ceil(CALIBRATION_READY + CALIBRATION_HOLD - inStep)) + " s" : "get ready...";
    if(title == "NO HAND") text = "take your hand away from the camera" + (holding ? ": " + ofToString((int)ceil(CALIBRATION_READY + CALIBRATION_HOLD - inStep)) + " s" : "");

    float center = Ecosystem::WIDTH / 2;
    drawBox(center - 300, 250, 600, 150);
    ofSetColor(holding ? ofColor(170, 220, 130) : ofColor(255, 200));
    drawCentered(textFont, "CALIBRATION " + ofToString(step + 1) + " / " + ofToString(CALIBRATION_STEPS), center, 285);
    ofSetColor(255);
    drawCentered(titleFont, title, center, 335);
    ofSetColor(255, 220);
    drawCentered(textFont, text, center, 375);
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
        case 'c': calibrationStart = ofGetElapsedTimef(); break;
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
