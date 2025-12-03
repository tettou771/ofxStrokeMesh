# Role
あなたはopenFrameworks (C++) のエキスパート開発者です。
幾何学計算（Computational Geometry）とOpenGLのメッシュ生成に精通しています。

# Project Goal
新しいopenFrameworksのアドオン `ofxStrokeMesh` を実装してください。
このアドオンは、`ofPolyline` や `ofPath` のデータを受け取り、指定された太さ(width)・端の形状(Cap)・角の形状(Join)に基づいて、描画用の `ofMesh` (Triangle Strip) を生成するものです。
NanoVGのような外部ライブラリを使わず、oF標準機能だけで実装します（Native Implementation）。

# Header File (ofxStrokeMesh.h)
以下のヘッダファイルに対応する `ofxStrokeMesh.cpp` を実装してください。

```cpp
#pragma once
#include "ofMain.h"

class ofxStrokeMesh {
public:
    enum CapType { CAP_BUTT, CAP_ROUND, CAP_SQUARE };
    enum JoinType { JOIN_MITER, JOIN_ROUND, JOIN_BEVEL };

    ofxStrokeMesh();
    ofxStrokeMesh(const ofPath& path);
    ofxStrokeMesh(const ofPolyline& polyline);

    void setWidth(float width);
    void setColor(ofColor color);
    void setCapType(CapType type);
    void setJoinType(JoinType type);
    void setMiterLimit(float limit);

    void addVertex(float x, float y, float z = 0);
    void addVertex(glm::vec3 p);
    void setShape(const ofPath& path);
    void setShape(const ofPolyline& polyline);
    void setClosed(bool closed);

    void update();
    void draw();

    ofMesh& getMesh();
    vector<ofPolyline>& getPolylines();

private:
    vector<ofPolyline> polylines;
    ofMesh mesh;
    float strokeWidth;
    ofColor strokeColor;
    CapType capType;
    JoinType joinType;
    float miterLimit;
    bool bClosed;
    bool bDirty;

    void appendStrokeToMesh(const ofPolyline& pl, ofMesh& targetMesh);
    glm::vec3 getNormal(glm::vec3 p1, glm::vec3 p2);
};
````

# Implementation Details (実装詳細)

実装において、以下のアルゴリズム要件を厳守してください。

1.  **General Logic (全体構造):**

      * `setShape` や `setWidth` などが呼ばれたら `bDirty = true` にする。
      * `update()` 内で `bDirty` が true の場合のみメッシュ再生成を行う。
      * `ofPath` が渡された場合は、`path.getOutline()` を使用して `vector<ofPolyline>` を取得し、それらすべてに対してメッシュ生成を行う。

2.  **Mesh Generation (appendStrokeToMesh):**

      * `ofMesh` のモードは `OF_PRIMITIVE_TRIANGLE_STRIP` を使用する。
      * 各Polylineの頂点をループし、進行方向に対する「2D法線ベクトル」を計算する。
      * 計算された法線方向に `width * 0.5` だけ頂点をオフセットさせ、左右の頂点を生成する。

3.  **Join Logic (角の処理):**

      * **Miter Join:** 2つの線分の法線の「平均ベクトル」を計算し、`1.0 / sin(angle/2)` で長さを補正して外側の頂点を決定する。
          * ただし、補正値が `miterLimit` を超える場合は、Bevel Join に切り替える（飛び出し防止）。
      * **Round Join:** 角の外側に対して、円弧状になるように複数の頂点を追加する（Triangle Stripの構造を壊さないように注意、縮退三角形を使うなど工夫すること）。
      * **Bevel Join:** 角を直線で切り落とす。

4.  **Cap Logic (端の処理):**

      * **Butt:** 何もしない（頂点の位置で終わる）。
      * **Square:** 進行方向に `width * 0.5` だけメッシュを延長する。
      * **Round:** 始点と終点に半円状のメッシュを追加する。

5.  **Color:**

      * メッシュ生成時に `mesh.setColor()` ですべての頂点に `strokeColor` を適用する。

# Output

  * `ofxStrokeMesh.cpp` の完全なソースコードを出力してください。
  * コードには重要なロジック部分に簡潔なコメント（英語または日本語）を入れてください。

<!-- end list -->

```

