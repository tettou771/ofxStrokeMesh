#include "ofApp.h"

void ofApp::setup() {
    ofSetFrameRate(60);
    ofBackground(30);

    currentCapType = 0;
    currentJoinType = 0;
    strokeWidth = 20.0f;

    // ----------------------------------------------------------
    // 1. 直線（折れ線）
    // ----------------------------------------------------------
    strokeLine.addVertex(100, 150);
    strokeLine.addVertex(200, 100);
    strokeLine.addVertex(300, 150);
    strokeLine.addVertex(400, 100);
    strokeLine.setWidth(strokeWidth);
    strokeLine.setColor(ofColor::fromHsb(0, 200, 255));
    strokeLine.update();

    // ----------------------------------------------------------
    // 2. 曲線（ofPolylineのベジェ）
    // ----------------------------------------------------------
    ofPolyline curve;
    curve.addVertex(100, 350);
    curve.bezierTo(200, 250, 300, 450, 400, 350);
    curve = curve.getResampledBySpacing(10); // スムーズに

    strokeCurve.setShape(curve);
    strokeCurve.setWidth(strokeWidth);
    strokeCurve.setColor(ofColor::fromHsb(60, 200, 255));
    strokeCurve.update();

    // ----------------------------------------------------------
    // 3. 閉じた三角形
    // ----------------------------------------------------------
    ofPolyline triangle;
    triangle.addVertex(600, 100);
    triangle.addVertex(750, 200);
    triangle.addVertex(550, 200);
    triangle.setClosed(true);

    strokePolygon.setShape(triangle);
    strokePolygon.setWidth(strokeWidth);
    strokePolygon.setColor(ofColor::fromHsb(120, 200, 255));
    strokePolygon.update();

    // ----------------------------------------------------------
    // 4. 星型
    // ----------------------------------------------------------
    ofPolyline star;
    float cx = 650, cy = 400;
    float outerR = 100, innerR = 40;
    int points = 5;
    for (int i = 0; i < points * 2; i++) {
        float angle = ofDegToRad(i * 180.0f / points - 90);
        float r = (i % 2 == 0) ? outerR : innerR;
        star.addVertex(cx + cos(angle) * r, cy + sin(angle) * r);
    }
    star.setClosed(true);

    strokeStar.setShape(star);
    strokeStar.setWidth(strokeWidth);
    strokeStar.setColor(ofColor::fromHsb(200, 200, 255));
    strokeStar.update();
}

void ofApp::update() {
    // インタラクティブに変更があれば更新
}

void ofApp::draw() {
    // ストロークを描画
    strokeLine.draw();
    strokeCurve.draw();
    strokePolygon.draw();
    strokeStar.draw();

    // 情報表示
    ofSetColor(255);
    string capNames[] = {"BUTT", "ROUND", "SQUARE"};
    string joinNames[] = {"MITER", "ROUND", "BEVEL"};

    stringstream ss;
    ss << "ofxStrokeMesh Example" << endl;
    ss << "----------------------" << endl;
    ss << "Cap Type (C): " << capNames[currentCapType] << endl;
    ss << "Join Type (J): " << joinNames[currentJoinType] << endl;
    ss << "Width (UP/DOWN): " << strokeWidth << endl;
    ss << endl;
    ss << "Press C to cycle cap types" << endl;
    ss << "Press J to cycle join types" << endl;
    ss << "Press UP/DOWN to change width" << endl;

    ofDrawBitmapString(ss.str(), 20, ofGetHeight() - 150);
}

void ofApp::keyPressed(int key) {
    bool needsUpdate = false;

    if (key == 'c' || key == 'C') {
        currentCapType = (currentCapType + 1) % 3;
        ofxStrokeMesh::CapType cap = (ofxStrokeMesh::CapType)currentCapType;
        strokeLine.setCapType(cap);
        strokeCurve.setCapType(cap);
        strokePolygon.setCapType(cap);
        strokeStar.setCapType(cap);
        needsUpdate = true;
    }

    if (key == 'j' || key == 'J') {
        currentJoinType = (currentJoinType + 1) % 3;
        ofxStrokeMesh::JoinType join = (ofxStrokeMesh::JoinType)currentJoinType;
        strokeLine.setJoinType(join);
        strokeCurve.setJoinType(join);
        strokePolygon.setJoinType(join);
        strokeStar.setJoinType(join);
        needsUpdate = true;
    }

    if (key == OF_KEY_UP) {
        strokeWidth += 5;
        strokeLine.setWidth(strokeWidth);
        strokeCurve.setWidth(strokeWidth);
        strokePolygon.setWidth(strokeWidth);
        strokeStar.setWidth(strokeWidth);
        needsUpdate = true;
    }

    if (key == OF_KEY_DOWN) {
        strokeWidth = max(1.0f, strokeWidth - 5);
        strokeLine.setWidth(strokeWidth);
        strokeCurve.setWidth(strokeWidth);
        strokePolygon.setWidth(strokeWidth);
        strokeStar.setWidth(strokeWidth);
        needsUpdate = true;
    }

    if (needsUpdate) {
        strokeLine.update();
        strokeCurve.update();
        strokePolygon.update();
        strokeStar.update();
    }
}
