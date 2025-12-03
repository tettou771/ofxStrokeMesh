#include "ofxStrokeMesh.h"

// ----------------------------------------------------------
// コンストラクタ
// ----------------------------------------------------------

ofxStrokeMesh::ofxStrokeMesh() {
    strokeWidth = 2.0f;
    strokeColor = ofColor::white;
    capType = CAP_BUTT;
    joinType = JOIN_MITER;
    miterLimit = 10.0f;
    bClosed = false;
    bDirty = true;

    polylines.push_back(ofPolyline());
}

ofxStrokeMesh::ofxStrokeMesh(const ofPath& path) : ofxStrokeMesh() {
    setShape(path);
}

ofxStrokeMesh::ofxStrokeMesh(const ofPolyline& polyline) : ofxStrokeMesh() {
    setShape(polyline);
}

// ----------------------------------------------------------
// 設定 (Settings)
// ----------------------------------------------------------

void ofxStrokeMesh::setWidth(float width) {
    strokeWidth = width;
    bDirty = true;
}

void ofxStrokeMesh::setColor(ofColor color) {
    strokeColor = color;
    bDirty = true;
}

void ofxStrokeMesh::setCapType(CapType type) {
    capType = type;
    bDirty = true;
}

void ofxStrokeMesh::setJoinType(JoinType type) {
    joinType = type;
    bDirty = true;
}

void ofxStrokeMesh::setMiterLimit(float limit) {
    miterLimit = limit;
    bDirty = true;
}

// ----------------------------------------------------------
// データ入力 (Input)
// ----------------------------------------------------------

void ofxStrokeMesh::addVertex(float x, float y, float z) {
    addVertex(glm::vec3(x, y, z));
}

void ofxStrokeMesh::addVertex(glm::vec3 p) {
    if (polylines.empty()) {
        polylines.push_back(ofPolyline());
    }
    polylines[0].addVertex(p);
    bDirty = true;
}

void ofxStrokeMesh::setShape(const ofPath& path) {
    polylines = path.getOutline();
    if (!polylines.empty()) {
        bClosed = polylines[0].isClosed();
    }
    bDirty = true;
}

void ofxStrokeMesh::setShape(const ofPolyline& polyline) {
    polylines.clear();
    polylines.push_back(polyline);
    bClosed = polyline.isClosed();
    bDirty = true;
}

void ofxStrokeMesh::setClosed(bool closed) {
    bClosed = closed;
    bDirty = true;
}

// ----------------------------------------------------------
// 更新と描画 (Core)
// ----------------------------------------------------------

void ofxStrokeMesh::update() {
    if (!bDirty) return;

    mesh.clear();
    mesh.setMode(OF_PRIMITIVE_TRIANGLES);

    for (auto& pl : polylines) {
        if (pl.size() < 2) continue;

        if (bClosed && !pl.isClosed()) {
            pl.setClosed(true);
        }

        appendStrokeToMesh(pl, mesh);
    }

    bDirty = false;
}

void ofxStrokeMesh::draw() {
    mesh.draw();
}

// ----------------------------------------------------------
// アクセス (Accessors)
// ----------------------------------------------------------

ofMesh& ofxStrokeMesh::getMesh() {
    return mesh;
}

vector<ofPolyline>& ofxStrokeMesh::getPolylines() {
    return polylines;
}

// ----------------------------------------------------------
// 内部ヘルパー関数
// ----------------------------------------------------------

glm::vec3 ofxStrokeMesh::getNormal(glm::vec3 p1, glm::vec3 p2) {
    glm::vec3 dir = glm::normalize(p2 - p1);
    return glm::vec3(-dir.y, dir.x, 0.0f);
}

// 三角形を追加するヘルパー
static void addTriangle(ofMesh& mesh, glm::vec3 a, glm::vec3 b, glm::vec3 c, ofColor color) {
    mesh.addVertex(a);
    mesh.addColor(color);
    mesh.addVertex(b);
    mesh.addColor(color);
    mesh.addVertex(c);
    mesh.addColor(color);
}

// ----------------------------------------------------------
// メインのストローク生成ロジック
// ----------------------------------------------------------

void ofxStrokeMesh::appendStrokeToMesh(const ofPolyline& pl, ofMesh& targetMesh) {
    const auto& verts = pl.getVertices();
    int numVerts = verts.size();
    if (numVerts < 2) return;

    float halfWidth = strokeWidth * 0.5f;
    bool isClosed = pl.isClosed();
    int numSegments = isClosed ? numVerts : numVerts - 1;

    // BEVEL/ROUNDの場合：各セグメントを独立して描画
    if (joinType == JOIN_BEVEL || joinType == JOIN_ROUND) {
        // 各セグメントを独立して描画
        for (int seg = 0; seg < numSegments; seg++) {
            int i0 = seg;
            int i1 = (seg + 1) % numVerts;

            glm::vec3 p0 = verts[i0];
            glm::vec3 p1 = verts[i1];
            glm::vec3 n = getNormal(p0, p1);

            glm::vec3 left0 = p0 + n * halfWidth;
            glm::vec3 right0 = p0 - n * halfWidth;
            glm::vec3 left1 = p1 + n * halfWidth;
            glm::vec3 right1 = p1 - n * halfWidth;

            addTriangle(targetMesh, left0, right0, left1, strokeColor);
            addTriangle(targetMesh, right0, right1, left1, strokeColor);
        }

        // 角の処理（隙間を埋める）
        for (int i = 0; i < numVerts; i++) {
            bool isEndpoint = !isClosed && (i == 0 || i == numVerts - 1);
            if (isEndpoint) continue;

            int prevSeg = (i - 1 + numVerts) % numVerts;
            int currSeg = i;
            if (!isClosed && currSeg >= numSegments) continue;

            glm::vec3 prev = verts[(i - 1 + numVerts) % numVerts];
            glm::vec3 curr = verts[i];
            glm::vec3 next = verts[(i + 1) % numVerts];

            glm::vec3 n1 = getNormal(prev, curr);
            glm::vec3 n2 = getNormal(curr, next);

            // 曲がる方向を判定
            glm::vec3 d1 = glm::normalize(curr - prev);
            glm::vec3 d2 = glm::normalize(next - curr);
            float cross = d1.x * d2.y - d1.y * d2.x;

            if (abs(cross) < 0.0001f) continue;

            // Y軸が下向きの座標系では、正のcrossは右回り
            bool turnsLeft = cross < 0;

            // 内側の隙間を埋める三角形
            glm::vec3 innerP1, innerP2;
            if (turnsLeft) {
                innerP1 = curr - n1 * halfWidth;
                innerP2 = curr - n2 * halfWidth;
            } else {
                innerP1 = curr + n1 * halfWidth;
                innerP2 = curr + n2 * halfWidth;
            }
            addTriangle(targetMesh, curr, innerP1, innerP2, strokeColor);

            // 外側の処理
            glm::vec3 outerP1 = turnsLeft ? (curr + n1 * halfWidth) : (curr - n1 * halfWidth);
            glm::vec3 outerP2 = turnsLeft ? (curr + n2 * halfWidth) : (curr - n2 * halfWidth);

            if (joinType == JOIN_BEVEL) {
                addTriangle(targetMesh, curr, outerP1, outerP2, strokeColor);
            }
            else if (joinType == JOIN_ROUND) {
                // 外側の角を円弧で丸める
                int segments = max(8, (int)(strokeWidth));

                // outerP1とouterP2の角度を計算（currを中心として）
                glm::vec3 dir1 = glm::normalize(outerP1 - curr);
                glm::vec3 dir2 = glm::normalize(outerP2 - curr);
                float angle1 = atan2(dir1.y, dir1.x);
                float angle2 = atan2(dir2.y, dir2.x);

                // 角度差を計算
                float deltaAngle = angle2 - angle1;

                // 正規化（-PI〜PIの範囲に）
                while (deltaAngle > PI) deltaAngle -= 2 * PI;
                while (deltaAngle < -PI) deltaAngle += 2 * PI;

                // 外側に膨らむ方向の円弧を選ぶ（短い方の円弧を使う）
                // 角度差がPI以下なら短い方、それ以上なら長い方になる
                // 常に短い方を選ぶために、-PI〜PIに正規化済み

                // 扇形を描画
                for (int j = 0; j < segments; j++) {
                    float t1 = (float)j / segments;
                    float t2 = (float)(j + 1) / segments;
                    float a1 = angle1 + deltaAngle * t1;
                    float a2 = angle1 + deltaAngle * t2;

                    glm::vec3 pt1 = curr + glm::vec3(cos(a1), sin(a1), 0) * halfWidth;
                    glm::vec3 pt2 = curr + glm::vec3(cos(a2), sin(a2), 0) * halfWidth;

                    addTriangle(targetMesh, curr, pt1, pt2, strokeColor);
                }
            }
        }
    }
    else {
        // MITER: 従来の方式（頂点ごとに法線計算）
        vector<glm::vec3> leftPoints;
        vector<glm::vec3> rightPoints;
        leftPoints.reserve(numVerts);
        rightPoints.reserve(numVerts);

        for (int i = 0; i < numVerts; i++) {
            glm::vec3 curr = verts[i];
            glm::vec3 leftPt, rightPt;

            int prevIdx = (i == 0) ? (isClosed ? numVerts - 1 : 0) : i - 1;
            int nextIdx = (i == numVerts - 1) ? (isClosed ? 0 : numVerts - 1) : i + 1;

            glm::vec3 prev = verts[prevIdx];
            glm::vec3 next = verts[nextIdx];

            if (!isClosed && i == 0) {
                glm::vec3 normal = getNormal(curr, next);
                leftPt = curr + normal * halfWidth;
                rightPt = curr - normal * halfWidth;
            }
            else if (!isClosed && i == numVerts - 1) {
                glm::vec3 normal = getNormal(prev, curr);
                leftPt = curr + normal * halfWidth;
                rightPt = curr - normal * halfWidth;
            }
            else {
                glm::vec3 n1 = getNormal(prev, curr);
                glm::vec3 n2 = getNormal(curr, next);
                glm::vec3 avgNormal = glm::normalize(n1 + n2);

                glm::vec3 d1 = glm::normalize(curr - prev);
                glm::vec3 d2 = glm::normalize(next - curr);
                float cross = d1.x * d2.y - d1.y * d2.x;
                bool turnsLeft = cross > 0;

                float dot = glm::dot(n1, avgNormal);
                if (dot < 0.001f) dot = 0.001f;
                float miterLength = 1.0f / dot;

                if (miterLength <= miterLimit) {
                    glm::vec3 miterNormal = avgNormal * miterLength;
                    if (turnsLeft) {
                        leftPt = curr + miterNormal * halfWidth;
                        rightPt = curr - avgNormal * halfWidth;
                    } else {
                        leftPt = curr + avgNormal * halfWidth;
                        rightPt = curr - miterNormal * halfWidth;
                    }
                } else {
                    // miter limitを超えた場合は平均法線
                    leftPt = curr + avgNormal * halfWidth;
                    rightPt = curr - avgNormal * halfWidth;
                }
            }

            leftPoints.push_back(leftPt);
            rightPoints.push_back(rightPt);
        }

        // メインのストローク
        for (int i = 0; i < numVerts - 1; i++) {
            addTriangle(targetMesh, leftPoints[i], rightPoints[i], leftPoints[i + 1], strokeColor);
            addTriangle(targetMesh, rightPoints[i], rightPoints[i + 1], leftPoints[i + 1], strokeColor);
        }

        if (isClosed && numVerts >= 2) {
            int last = numVerts - 1;
            addTriangle(targetMesh, leftPoints[last], rightPoints[last], leftPoints[0], strokeColor);
            addTriangle(targetMesh, rightPoints[last], rightPoints[0], leftPoints[0], strokeColor);
        }
    }

    // ----------------------------------------------------------
    // Cap処理（開いた線の端）
    // ----------------------------------------------------------
    if (!isClosed) {
        glm::vec3 startDir = glm::normalize(verts[1] - verts[0]);
        glm::vec3 startNormal = getNormal(verts[0], verts[1]);

        if (capType == CAP_SQUARE) {
            glm::vec3 left = verts[0] + startNormal * halfWidth;
            glm::vec3 right = verts[0] - startNormal * halfWidth;
            glm::vec3 extLeft = left - startDir * halfWidth;
            glm::vec3 extRight = right - startDir * halfWidth;
            addTriangle(targetMesh, left, extLeft, extRight, strokeColor);
            addTriangle(targetMesh, left, extRight, right, strokeColor);
        }
        else if (capType == CAP_ROUND) {
            int segments = max(8, (int)(strokeWidth * 2));
            for (int j = 0; j < segments; j++) {
                float a1 = PI * (float)j / segments;
                float a2 = PI * (float)(j + 1) / segments;

                glm::vec3 pt1 = verts[0] - startNormal * cos(a1) * halfWidth - startDir * sin(a1) * halfWidth;
                glm::vec3 pt2 = verts[0] - startNormal * cos(a2) * halfWidth - startDir * sin(a2) * halfWidth;

                addTriangle(targetMesh, verts[0], pt1, pt2, strokeColor);
            }
        }

        // 終点
        int last = numVerts - 1;
        glm::vec3 endDir = glm::normalize(verts[last] - verts[last - 1]);
        glm::vec3 endNormal = getNormal(verts[last - 1], verts[last]);

        if (capType == CAP_SQUARE) {
            glm::vec3 left = verts[last] + endNormal * halfWidth;
            glm::vec3 right = verts[last] - endNormal * halfWidth;
            glm::vec3 extLeft = left + endDir * halfWidth;
            glm::vec3 extRight = right + endDir * halfWidth;
            addTriangle(targetMesh, left, right, extRight, strokeColor);
            addTriangle(targetMesh, left, extRight, extLeft, strokeColor);
        }
        else if (capType == CAP_ROUND) {
            int segments = max(8, (int)(strokeWidth * 2));
            for (int j = 0; j < segments; j++) {
                float a1 = PI * (float)j / segments;
                float a2 = PI * (float)(j + 1) / segments;

                glm::vec3 pt1 = verts[last] + endNormal * cos(a1) * halfWidth + endDir * sin(a1) * halfWidth;
                glm::vec3 pt2 = verts[last] + endNormal * cos(a2) * halfWidth + endDir * sin(a2) * halfWidth;

                addTriangle(targetMesh, verts[last], pt1, pt2, strokeColor);
            }
        }
    }
}
