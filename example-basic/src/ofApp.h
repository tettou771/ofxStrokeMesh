#pragma once

#include "ofMain.h"
#include "ofxStrokeMesh.h"

class ofApp : public ofBaseApp {
public:
    void setup();
    void update();
    void draw();
    void keyPressed(int key);

    vector<ofxStrokeMesh> strokes;        // 開いた形状（3x3グリッド）
    vector<ofxStrokeMesh> closedStrokes;  // 閉じた形状（星型）
    ofxStrokeMesh variableStroke;          // 可変幅ストローク

    float strokeWidth;
};
