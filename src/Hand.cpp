#include "Hand.h"

glm::vec3 Hand::getPoint(int index) {
    int i = index * 3;
    return glm::vec3(positions[i], positions[i + 1], positions[i + 2]);
}

void Hand::drawLines() {
    ofNoFill();
    ofSetColor(255);
    ofSetLineWidth(5);
    for(int finger = 0; finger < 5; ++finger) {
        ofBeginShape();
        ofVertex(getPoint(0));
        for(int joint = 1; joint <= 4; ++joint) ofVertex(getPoint(finger * 4 + joint));
        ofEndShape();
    }
    ofSetLineWidth(1);
}
