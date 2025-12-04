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

void ofxStrokeMesh::addVertexWithWidth(float x, float y, float width) {
    addVertexWithWidth(glm::vec3(x, y, 0), width);
}

void ofxStrokeMesh::addVertexWithWidth(glm::vec3 p, float width) {
    if (polylines.empty()) {
        polylines.push_back(ofPolyline());
    }
    polylines[0].addVertex(p);
    widths.push_back(width);
    bDirty = true;
}

void ofxStrokeMesh::setWidths(const vector<float>& w) {
    widths = w;
    bDirty = true;
}

void ofxStrokeMesh::setShape(const ofPath& path) {
    polylines = path.getOutline();
    widths.clear();  // 可変幅をリセット
    if (!polylines.empty()) {
        bClosed = polylines[0].isClosed();
    }
    bDirty = true;
}

void ofxStrokeMesh::setShape(const ofPolyline& polyline) {
    polylines.clear();
    polylines.push_back(polyline);
    widths.clear();  // 可変幅をリセット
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

    // 頂点ごとの太さを準備（指定がなければデフォルト値で埋める）
    vector<float> vertWidths;
    int totalVerts = 0;
    for (auto& pl : polylines) {
        totalVerts += pl.size();
    }

    if (widths.empty()) {
        // 可変幅が指定されていない場合はデフォルト値
        vertWidths.resize(totalVerts, strokeWidth);
    } else if (widths.size() < totalVerts) {
        // 足りない分はデフォルト値で埋める
        vertWidths = widths;
        vertWidths.resize(totalVerts, strokeWidth);
    } else {
        vertWidths = widths;
    }

    int widthOffset = 0;
    for (auto& pl : polylines) {
        if (pl.size() < 2) continue;

        if (bClosed && !pl.isClosed()) {
            pl.setClosed(true);
        }

        // このポリラインに対応する太さの部分を抽出
        vector<float> plWidths(vertWidths.begin() + widthOffset,
                               vertWidths.begin() + widthOffset + pl.size());
        appendStrokeToMesh(pl, mesh, plWidths);
        widthOffset += pl.size();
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
// メインのストローク生成ロジック（可変幅対応）
// ----------------------------------------------------------

void ofxStrokeMesh::appendStrokeToMesh(const ofPolyline& pl, ofMesh& targetMesh, const vector<float>& vertWidths) {
    const auto& verts = pl.getVertices();
    int numVerts = verts.size();
    if (numVerts < 2) return;

    bool isClosed = pl.isClosed();
    int numSegments = isClosed ? numVerts : numVerts - 1;

    // 頂点ごとのhalfWidthを取得するラムダ
    auto getHalfWidth = [&](int idx) -> float {
        if (idx < 0) idx += numVerts;
        idx = idx % numVerts;
        return vertWidths[idx] * 0.5f;
    };

    // BEVEL/ROUNDの場合：各セグメントを独立して描画
    if (joinType == JOIN_BEVEL || joinType == JOIN_ROUND) {
        // 各セグメントを独立して描画
        for (int seg = 0; seg < numSegments; seg++) {
            int i0 = seg;
            int i1 = (seg + 1) % numVerts;

            glm::vec3 p0 = verts[i0];
            glm::vec3 p1 = verts[i1];
            glm::vec3 n = getNormal(p0, p1);

            float hw0 = getHalfWidth(i0);
            float hw1 = getHalfWidth(i1);

            glm::vec3 left0 = p0 + n * hw0;
            glm::vec3 right0 = p0 - n * hw0;
            glm::vec3 left1 = p1 + n * hw1;
            glm::vec3 right1 = p1 - n * hw1;

            addTriangle(targetMesh, left0, right0, left1, strokeColor);
            addTriangle(targetMesh, right0, right1, left1, strokeColor);
        }

        // 角の処理（隙間を埋める）
        for (int i = 0; i < numVerts; i++) {
            bool isEndpoint = !isClosed && (i == 0 || i == numVerts - 1);
            if (isEndpoint) continue;

            int currSeg = i;
            if (!isClosed && currSeg >= numSegments) continue;

            glm::vec3 prev = verts[(i - 1 + numVerts) % numVerts];
            glm::vec3 curr = verts[i];
            glm::vec3 next = verts[(i + 1) % numVerts];

            glm::vec3 n1 = getNormal(prev, curr);
            glm::vec3 n2 = getNormal(curr, next);

            float hw = getHalfWidth(i);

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
                innerP1 = curr - n1 * hw;
                innerP2 = curr - n2 * hw;
            } else {
                innerP1 = curr + n1 * hw;
                innerP2 = curr + n2 * hw;
            }
            addTriangle(targetMesh, curr, innerP1, innerP2, strokeColor);

            // 外側の処理
            glm::vec3 outerP1 = turnsLeft ? (curr + n1 * hw) : (curr - n1 * hw);
            glm::vec3 outerP2 = turnsLeft ? (curr + n2 * hw) : (curr - n2 * hw);

            if (joinType == JOIN_BEVEL) {
                addTriangle(targetMesh, curr, outerP1, outerP2, strokeColor);
            }
            else if (joinType == JOIN_ROUND) {
                // 外側の角を円弧で丸める
                int segments = max(8, (int)(hw * 2));

                glm::vec3 dir1 = glm::normalize(outerP1 - curr);
                glm::vec3 dir2 = glm::normalize(outerP2 - curr);
                float angle1 = atan2(dir1.y, dir1.x);
                float angle2 = atan2(dir2.y, dir2.x);

                float deltaAngle = angle2 - angle1;
                while (deltaAngle > PI) deltaAngle -= 2 * PI;
                while (deltaAngle < -PI) deltaAngle += 2 * PI;

                for (int j = 0; j < segments; j++) {
                    float t1 = (float)j / segments;
                    float t2 = (float)(j + 1) / segments;
                    float a1 = angle1 + deltaAngle * t1;
                    float a2 = angle1 + deltaAngle * t2;

                    glm::vec3 pt1 = curr + glm::vec3(cos(a1), sin(a1), 0) * hw;
                    glm::vec3 pt2 = curr + glm::vec3(cos(a2), sin(a2), 0) * hw;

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

            float hw = getHalfWidth(i);

            int prevIdx = (i == 0) ? (isClosed ? numVerts - 1 : 0) : i - 1;
            int nextIdx = (i == numVerts - 1) ? (isClosed ? 0 : numVerts - 1) : i + 1;

            glm::vec3 prev = verts[prevIdx];
            glm::vec3 next = verts[nextIdx];

            if (!isClosed && i == 0) {
                glm::vec3 normal = getNormal(curr, next);
                leftPt = curr + normal * hw;
                rightPt = curr - normal * hw;
            }
            else if (!isClosed && i == numVerts - 1) {
                glm::vec3 normal = getNormal(prev, curr);
                leftPt = curr + normal * hw;
                rightPt = curr - normal * hw;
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
                        leftPt = curr + miterNormal * hw;
                        rightPt = curr - avgNormal * hw;
                    } else {
                        leftPt = curr + avgNormal * hw;
                        rightPt = curr - miterNormal * hw;
                    }
                } else {
                    leftPt = curr + avgNormal * hw;
                    rightPt = curr - avgNormal * hw;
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
        float startHW = getHalfWidth(0);
        glm::vec3 startDir = glm::normalize(verts[1] - verts[0]);
        glm::vec3 startNormal = getNormal(verts[0], verts[1]);

        if (capType == CAP_SQUARE) {
            glm::vec3 left = verts[0] + startNormal * startHW;
            glm::vec3 right = verts[0] - startNormal * startHW;
            glm::vec3 extLeft = left - startDir * startHW;
            glm::vec3 extRight = right - startDir * startHW;
            addTriangle(targetMesh, left, extLeft, extRight, strokeColor);
            addTriangle(targetMesh, left, extRight, right, strokeColor);
        }
        else if (capType == CAP_ROUND) {
            int segments = max(8, (int)(startHW * 4));
            for (int j = 0; j < segments; j++) {
                float a1 = PI * (float)j / segments;
                float a2 = PI * (float)(j + 1) / segments;

                glm::vec3 pt1 = verts[0] - startNormal * cos(a1) * startHW - startDir * sin(a1) * startHW;
                glm::vec3 pt2 = verts[0] - startNormal * cos(a2) * startHW - startDir * sin(a2) * startHW;

                addTriangle(targetMesh, verts[0], pt1, pt2, strokeColor);
            }
        }

        // 終点
        int last = numVerts - 1;
        float endHW = getHalfWidth(last);
        glm::vec3 endDir = glm::normalize(verts[last] - verts[last - 1]);
        glm::vec3 endNormal = getNormal(verts[last - 1], verts[last]);

        if (capType == CAP_SQUARE) {
            glm::vec3 left = verts[last] + endNormal * endHW;
            glm::vec3 right = verts[last] - endNormal * endHW;
            glm::vec3 extLeft = left + endDir * endHW;
            glm::vec3 extRight = right + endDir * endHW;
            addTriangle(targetMesh, left, right, extRight, strokeColor);
            addTriangle(targetMesh, left, extRight, extLeft, strokeColor);
        }
        else if (capType == CAP_ROUND) {
            int segments = max(8, (int)(endHW * 4));
            for (int j = 0; j < segments; j++) {
                float a1 = PI * (float)j / segments;
                float a2 = PI * (float)(j + 1) / segments;

                glm::vec3 pt1 = verts[last] + endNormal * cos(a1) * endHW + endDir * sin(a1) * endHW;
                glm::vec3 pt2 = verts[last] + endNormal * cos(a2) * endHW + endDir * sin(a2) * endHW;

                addTriangle(targetMesh, verts[last], pt1, pt2, strokeColor);
            }
        }
    }
}
