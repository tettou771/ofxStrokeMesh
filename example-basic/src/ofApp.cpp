#include "ofApp.h"

void ofApp::setup() {
    ofSetFrameRate(60);
    ofBackground(30);

    strokeWidth = 20.0f;

    // 3x3のグリッドで全組み合わせを表示
    // 行: Cap (BUTT, ROUND, SQUARE)
    // 列: Join (MITER, ROUND, BEVEL)

    // グリッドに合わせた配置
    float gridLeft = 80;
    float gridTop = 60;
    float colWidth = 200;
    float rowHeight = 170;
    float headerHeight = 25;
    float labelWidth = 70;

    for (int cap = 0; cap < 3; cap++) {
        for (int join = 0; join < 3; join++) {
            ofxStrokeMesh stroke;

            // 折れ線を作成（角が見えるように）
            float cx = gridLeft + labelWidth + join * colWidth + colWidth / 2;
            float cy = gridTop + headerHeight + cap * rowHeight + rowHeight / 2;

            stroke.addVertex(cx - 80, cy);
            stroke.addVertex(cx - 20, cy - 50);
            stroke.addVertex(cx + 20, cy + 50);
            stroke.addVertex(cx + 80, cy);

            stroke.setWidth(strokeWidth);
            stroke.setCapType((ofxStrokeMesh::CapType)cap);
            stroke.setJoinType((ofxStrokeMesh::JoinType)join);

            // 色分け
            int hue = (cap * 3 + join) * 25;
            stroke.setColor(ofColor::fromHsb(hue, 200, 255));

            stroke.update();
            strokes.push_back(stroke);
        }
    }

    // 閉じた形状も追加（星型）
    float starX = gridLeft + labelWidth + 3 * colWidth + colWidth / 2;
    for (int cap = 0; cap < 3; cap++) {
        ofxStrokeMesh stroke;

        ofPolyline star;
        float cy = gridTop + headerHeight + cap * rowHeight + rowHeight / 2;
        float outerR = 60, innerR = 25;
        int points = 5;
        for (int i = 0; i < points * 2; i++) {
            float angle = ofDegToRad(i * 180.0f / points - 90);
            float r = (i % 2 == 0) ? outerR : innerR;
            star.addVertex(starX + cos(angle) * r, cy + sin(angle) * r);
        }
        star.setClosed(true);

        stroke.setShape(star);
        stroke.setWidth(strokeWidth);
        stroke.setJoinType((ofxStrokeMesh::JoinType)cap);  // 行ごとにJoin変更
        stroke.setColor(ofColor::fromHsb(200 + cap * 20, 200, 255));
        stroke.update();

        closedStrokes.push_back(stroke);
    }

    // 可変幅ストロークのデモ（画面下部）
    variableStroke.addVertexWithWidth(100, 680, 5.0f);   // 細い
    variableStroke.addVertexWithWidth(250, 640, 30.0f);  // 太い
    variableStroke.addVertexWithWidth(400, 680, 10.0f);  // 中くらい
    variableStroke.addVertexWithWidth(550, 640, 40.0f);  // もっと太い
    variableStroke.addVertexWithWidth(700, 680, 5.0f);   // また細い
    variableStroke.addVertexWithWidth(850, 640, 25.0f);  // 太い
    variableStroke.setColor(ofColor::white);
    variableStroke.setCapType(ofxStrokeMesh::CAP_ROUND);
    variableStroke.setJoinType(ofxStrokeMesh::JOIN_ROUND);
    variableStroke.update();
}

void ofApp::update() {
}

void ofApp::draw() {
    float gridLeft = 80;
    float gridTop = 60;
    float colWidth = 200;
    float rowHeight = 170;
    float headerHeight = 25;
    float labelWidth = 70;

    // グリッド線を描画
    ofSetColor(50);
    // 縦線
    ofDrawLine(gridLeft, gridTop, gridLeft, gridTop + headerHeight + rowHeight * 3);
    ofDrawLine(gridLeft + labelWidth, gridTop, gridLeft + labelWidth, gridTop + headerHeight + rowHeight * 3);
    for (int j = 1; j <= 4; j++) {
        float x = gridLeft + labelWidth + j * colWidth;
        ofDrawLine(x, gridTop, x, gridTop + headerHeight + rowHeight * 3);
    }
    // 横線
    ofDrawLine(gridLeft, gridTop, gridLeft + labelWidth + colWidth * 4, gridTop);
    ofDrawLine(gridLeft, gridTop + headerHeight, gridLeft + labelWidth + colWidth * 4, gridTop + headerHeight);
    for (int c = 1; c <= 3; c++) {
        float y = gridTop + headerHeight + c * rowHeight;
        ofDrawLine(gridLeft, y, gridLeft + labelWidth + colWidth * 4, y);
    }

    // ヘッダー背景
    ofSetColor(40);
    ofDrawRectangle(gridLeft + 1, gridTop + 1, labelWidth + colWidth * 4 - 2, headerHeight - 1);
    ofDrawRectangle(gridLeft + 1, gridTop + headerHeight + 1, labelWidth - 1, rowHeight * 3 - 2);

    // 列ラベル (Join Type)
    ofSetColor(255);
    string joinNames[] = {"MITER", "ROUND", "BEVEL", "CLOSED"};
    for (int j = 0; j < 4; j++) {
        float x = gridLeft + labelWidth + j * colWidth + colWidth / 2 - 20;
        ofDrawBitmapString(joinNames[j], x, gridTop + 18);
    }

    // 行ラベル (Cap Type)
    string capNames[] = {"BUTT", "ROUND", "SQUARE"};
    for (int c = 0; c < 3; c++) {
        float y = gridTop + headerHeight + c * rowHeight + rowHeight / 2 + 5;
        ofDrawBitmapString(capNames[c], gridLeft + 8, y);
    }

    // 左上コーナーのラベル
    ofSetColor(120);
    ofDrawBitmapString("Cap", gridLeft + 15, gridTop + 22);
    ofDrawBitmapString("Join", gridLeft + 30, gridTop + 12);

    // ストロークを描画
    for (auto& s : strokes) {
        s.draw();
    }

    // 閉じた形状を描画
    for (auto& s : closedStrokes) {
        s.draw();
    }

    // 可変幅ストロークを描画
    variableStroke.draw();
    ofSetColor(150);
    ofDrawBitmapString("Variable Width Stroke", 400, 720);

    // 情報
    ofSetColor(255);
    ofDrawBitmapString("Width: " + ofToString(strokeWidth), 10, ofGetHeight() - 20);

}

void ofApp::keyPressed(int key) {
}
