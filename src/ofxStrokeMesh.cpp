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

    // デフォルトで空のpolylineを1つ用意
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
    // polylines[0] に頂点を追加していく
    if (polylines.empty()) {
        polylines.push_back(ofPolyline());
    }
    polylines[0].addVertex(p);
    bDirty = true;
}

void ofxStrokeMesh::setShape(const ofPath& path) {
    // ofPathから輪郭を取得
    polylines = path.getOutline();
    // getOutline()で得られるpolylineがclosedかどうかで判断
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

        // 閉じるかどうかを反映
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

// 2点間の進行方向に対する2D法線ベクトル（左側を正とする）
glm::vec3 ofxStrokeMesh::getNormal(glm::vec3 p1, glm::vec3 p2) {
    glm::vec3 dir = glm::normalize(p2 - p1);
    // XY平面で90度回転（左側が正）
    return glm::vec3(-dir.y, dir.x, 0.0f);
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

    // 各頂点における左右オフセット点を格納
    vector<glm::vec3> leftPoints;
    vector<glm::vec3> rightPoints;
    leftPoints.reserve(numVerts);
    rightPoints.reserve(numVerts);

    // 各頂点での法線を計算
    for (int i = 0; i < numVerts; i++) {
        glm::vec3 curr = verts[i];
        glm::vec3 normal;

        // 前後のインデックスを計算
        int prevIdx = (i == 0) ? (isClosed ? numVerts - 1 : 0) : i - 1;
        int nextIdx = (i == numVerts - 1) ? (isClosed ? 0 : numVerts - 1) : i + 1;

        glm::vec3 prev = verts[prevIdx];
        glm::vec3 next = verts[nextIdx];

        // 端点の処理（開いた線の場合）
        if (!isClosed && i == 0) {
            // 始点：次の頂点への方向から法線を計算
            normal = getNormal(curr, next);
        }
        else if (!isClosed && i == numVerts - 1) {
            // 終点：前の頂点からの方向から法線を計算
            normal = getNormal(prev, curr);
        }
        else {
            // 中間点またはclosedの頂点：前後のセグメントの法線を平均
            glm::vec3 n1 = getNormal(prev, curr);
            glm::vec3 n2 = getNormal(curr, next);

            // 2つの法線の平均を取る
            glm::vec3 avgNormal = glm::normalize(n1 + n2);

            // miter計算：角度に基づいて長さを補正
            float dot = glm::dot(n1, avgNormal);
            if (dot < 0.001f) dot = 0.001f; // ゼロ除算防止

            float miterLength = 1.0f / dot;

            // miterLimitを超えたらbevelにフォールバック
            if (joinType == JOIN_MITER && miterLength > miterLimit) {
                // bevelとして処理（平均法線をそのまま使う）
                normal = avgNormal;
            }
            else if (joinType == JOIN_BEVEL) {
                // bevelも平均法線を使う（後でジオメトリ追加が必要な場合あり）
                normal = avgNormal;
            }
            else if (joinType == JOIN_ROUND) {
                // roundも基本は平均法線（後で追加頂点が必要）
                normal = avgNormal;
            }
            else {
                // miter: 補正された長さを適用
                normal = avgNormal * miterLength;
            }
        }

        leftPoints.push_back(curr + normal * halfWidth);
        rightPoints.push_back(curr - normal * halfWidth);
    }

    // ----------------------------------------------------------
    // Cap処理（始点）
    // ----------------------------------------------------------
    if (!isClosed) {
        glm::vec3 startDir = glm::normalize(verts[1] - verts[0]);

        if (capType == CAP_SQUARE) {
            // Square: 始点を進行方向と逆に半幅分延長
            leftPoints[0] -= startDir * halfWidth;
            rightPoints[0] -= startDir * halfWidth;
        }
        else if (capType == CAP_ROUND) {
            // Round: 半円を追加
            glm::vec3 center = verts[0];
            glm::vec3 normal = getNormal(verts[0], verts[1]);
            int segments = max(8, (int)(strokeWidth * 2));

            for (int j = 0; j < segments; j++) {
                float a1 = PI * (float)j / segments;
                float a2 = PI * (float)(j + 1) / segments;

                glm::vec3 pt1 = center - normal * cos(a1) * halfWidth - startDir * sin(a1) * halfWidth;
                glm::vec3 pt2 = center - normal * cos(a2) * halfWidth - startDir * sin(a2) * halfWidth;

                targetMesh.addVertex(center);
                targetMesh.addColor(strokeColor);
                targetMesh.addVertex(pt1);
                targetMesh.addColor(strokeColor);
                targetMesh.addVertex(pt2);
                targetMesh.addColor(strokeColor);
            }
        }
    }

    // ----------------------------------------------------------
    // メインのストローク部分（三角形ストリップ）
    // ----------------------------------------------------------
    for (int i = 0; i < numVerts - 1; i++) {
        // セグメントごとに2つの三角形を追加
        // 三角形1: left[i], right[i], left[i+1]
        targetMesh.addVertex(leftPoints[i]);
        targetMesh.addColor(strokeColor);
        targetMesh.addVertex(rightPoints[i]);
        targetMesh.addColor(strokeColor);
        targetMesh.addVertex(leftPoints[i + 1]);
        targetMesh.addColor(strokeColor);

        // 三角形2: right[i], right[i+1], left[i+1]
        targetMesh.addVertex(rightPoints[i]);
        targetMesh.addColor(strokeColor);
        targetMesh.addVertex(rightPoints[i + 1]);
        targetMesh.addColor(strokeColor);
        targetMesh.addVertex(leftPoints[i + 1]);
        targetMesh.addColor(strokeColor);
    }

    // 閉じた線の場合、最後と最初を接続
    if (isClosed && numVerts >= 2) {
        int last = numVerts - 1;

        targetMesh.addVertex(leftPoints[last]);
        targetMesh.addColor(strokeColor);
        targetMesh.addVertex(rightPoints[last]);
        targetMesh.addColor(strokeColor);
        targetMesh.addVertex(leftPoints[0]);
        targetMesh.addColor(strokeColor);

        targetMesh.addVertex(rightPoints[last]);
        targetMesh.addColor(strokeColor);
        targetMesh.addVertex(rightPoints[0]);
        targetMesh.addColor(strokeColor);
        targetMesh.addVertex(leftPoints[0]);
        targetMesh.addColor(strokeColor);
    }

    // ----------------------------------------------------------
    // Cap処理（終点）
    // ----------------------------------------------------------
    if (!isClosed) {
        int last = numVerts - 1;
        glm::vec3 endDir = glm::normalize(verts[last] - verts[last - 1]);

        if (capType == CAP_SQUARE) {
            // Square: 終点を進行方向に半幅分延長
            glm::vec3 endNormal = getNormal(verts[last - 1], verts[last]);
            glm::vec3 endLeft = verts[last] + endNormal * halfWidth;
            glm::vec3 endRight = verts[last] - endNormal * halfWidth;
            glm::vec3 extLeft = endLeft + endDir * halfWidth;
            glm::vec3 extRight = endRight + endDir * halfWidth;

            targetMesh.addVertex(endLeft);
            targetMesh.addColor(strokeColor);
            targetMesh.addVertex(endRight);
            targetMesh.addColor(strokeColor);
            targetMesh.addVertex(extRight);
            targetMesh.addColor(strokeColor);

            targetMesh.addVertex(endLeft);
            targetMesh.addColor(strokeColor);
            targetMesh.addVertex(extRight);
            targetMesh.addColor(strokeColor);
            targetMesh.addVertex(extLeft);
            targetMesh.addColor(strokeColor);
        }
        else if (capType == CAP_ROUND) {
            // Round: 半円を追加
            glm::vec3 center = verts[last];
            glm::vec3 normal = getNormal(verts[last - 1], verts[last]);
            int segments = max(8, (int)(strokeWidth * 2));

            for (int j = 0; j < segments; j++) {
                float a1 = PI * (float)j / segments;
                float a2 = PI * (float)(j + 1) / segments;

                glm::vec3 pt1 = center + normal * cos(a1) * halfWidth + endDir * sin(a1) * halfWidth;
                glm::vec3 pt2 = center + normal * cos(a2) * halfWidth + endDir * sin(a2) * halfWidth;

                targetMesh.addVertex(center);
                targetMesh.addColor(strokeColor);
                targetMesh.addVertex(pt1);
                targetMesh.addColor(strokeColor);
                targetMesh.addVertex(pt2);
                targetMesh.addColor(strokeColor);
            }
        }
    }

    // ----------------------------------------------------------
    // Join処理（ROUND/BEVELの場合、角に追加の三角形が必要）
    // ----------------------------------------------------------
    if (joinType == JOIN_ROUND || joinType == JOIN_BEVEL) {
        for (int i = 1; i < numVerts - 1; i++) {
            glm::vec3 prev = verts[i - 1];
            glm::vec3 curr = verts[i];
            glm::vec3 next = verts[i + 1];

            glm::vec3 n1 = getNormal(prev, curr);
            glm::vec3 n2 = getNormal(curr, next);

            // 外積でどちら側に曲がっているか判定
            glm::vec3 d1 = glm::normalize(curr - prev);
            glm::vec3 d2 = glm::normalize(next - curr);
            float cross = d1.x * d2.y - d1.y * d2.x;

            if (abs(cross) < 0.001f) continue; // ほぼ直線

            bool turnsLeft = cross > 0;

            if (joinType == JOIN_BEVEL) {
                // Bevel: 1つの三角形を追加
                glm::vec3 p1 = curr + (turnsLeft ? -n1 : n1) * halfWidth;
                glm::vec3 p2 = curr + (turnsLeft ? -n2 : n2) * halfWidth;

                targetMesh.addVertex(curr);
                targetMesh.addColor(strokeColor);
                targetMesh.addVertex(p1);
                targetMesh.addColor(strokeColor);
                targetMesh.addVertex(p2);
                targetMesh.addColor(strokeColor);
            }
            else if (joinType == JOIN_ROUND) {
                // Round: 扇形に複数の三角形を追加
                int segments = max(4, (int)(strokeWidth));

                // n1からn2への角度を計算
                float angle1 = atan2(n1.y, n1.x);
                float angle2 = atan2(n2.y, n2.x);
                float deltaAngle = angle2 - angle1;

                // 角度を正規化
                while (deltaAngle > PI) deltaAngle -= 2 * PI;
                while (deltaAngle < -PI) deltaAngle += 2 * PI;

                // 外側のみ扇形を描く
                if ((turnsLeft && deltaAngle < 0) || (!turnsLeft && deltaAngle > 0)) {
                    for (int j = 0; j < segments; j++) {
                        float t1 = (float)j / segments;
                        float t2 = (float)(j + 1) / segments;
                        float a1 = angle1 + deltaAngle * t1;
                        float a2 = angle1 + deltaAngle * t2;

                        glm::vec3 p1, p2;
                        if (turnsLeft) {
                            p1 = curr - glm::vec3(cos(a1), sin(a1), 0) * halfWidth;
                            p2 = curr - glm::vec3(cos(a2), sin(a2), 0) * halfWidth;
                        } else {
                            p1 = curr + glm::vec3(cos(a1), sin(a1), 0) * halfWidth;
                            p2 = curr + glm::vec3(cos(a2), sin(a2), 0) * halfWidth;
                        }

                        targetMesh.addVertex(curr);
                        targetMesh.addColor(strokeColor);
                        targetMesh.addVertex(p1);
                        targetMesh.addColor(strokeColor);
                        targetMesh.addVertex(p2);
                        targetMesh.addColor(strokeColor);
                    }
                }
            }
        }

        // Closedの場合、最初と最後の頂点の接続部分にもJoinが必要
        if (isClosed && numVerts >= 3) {
            // 最後の頂点でのJoin
            glm::vec3 prev = verts[numVerts - 2];
            glm::vec3 curr = verts[numVerts - 1];
            glm::vec3 next = verts[0];

            glm::vec3 n1 = getNormal(prev, curr);
            glm::vec3 n2 = getNormal(curr, next);

            glm::vec3 d1 = glm::normalize(curr - prev);
            glm::vec3 d2 = glm::normalize(next - curr);
            float cross = d1.x * d2.y - d1.y * d2.x;

            if (abs(cross) >= 0.001f) {
                bool turnsLeft = cross > 0;

                if (joinType == JOIN_BEVEL) {
                    glm::vec3 p1 = curr + (turnsLeft ? -n1 : n1) * halfWidth;
                    glm::vec3 p2 = curr + (turnsLeft ? -n2 : n2) * halfWidth;

                    targetMesh.addVertex(curr);
                    targetMesh.addColor(strokeColor);
                    targetMesh.addVertex(p1);
                    targetMesh.addColor(strokeColor);
                    targetMesh.addVertex(p2);
                    targetMesh.addColor(strokeColor);
                }
            }

            // 最初の頂点でのJoin
            prev = verts[numVerts - 1];
            curr = verts[0];
            next = verts[1];

            n1 = getNormal(prev, curr);
            n2 = getNormal(curr, next);

            d1 = glm::normalize(curr - prev);
            d2 = glm::normalize(next - curr);
            cross = d1.x * d2.y - d1.y * d2.x;

            if (abs(cross) >= 0.001f) {
                bool turnsLeft = cross > 0;

                if (joinType == JOIN_BEVEL) {
                    glm::vec3 p1 = curr + (turnsLeft ? -n1 : n1) * halfWidth;
                    glm::vec3 p2 = curr + (turnsLeft ? -n2 : n2) * halfWidth;

                    targetMesh.addVertex(curr);
                    targetMesh.addColor(strokeColor);
                    targetMesh.addVertex(p1);
                    targetMesh.addColor(strokeColor);
                    targetMesh.addVertex(p2);
                    targetMesh.addColor(strokeColor);
                }
            }
        }
    }
}
