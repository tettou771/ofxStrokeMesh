#pragma once

#include "ofMain.h"
#include "ofxStrokeMesh.h"

class ofApp : public ofBaseApp {
public:
    void setup();
    void update();
    void draw();
    void keyPressed(int key);

    // 複数のストロークをテスト
    ofxStrokeMesh strokeLine;      // 直線
    ofxStrokeMesh strokeCurve;     // 曲線
    ofxStrokeMesh strokePolygon;   // ポリゴン（閉じた形状）
    ofxStrokeMesh strokeStar;      // 星型

    int currentCapType;
    int currentJoinType;
    float strokeWidth;
};
