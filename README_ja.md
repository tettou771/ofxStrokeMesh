# ofxStrokeMesh

ofPolyline/ofPath から三角形メッシュのストロークを生成する openFrameworks アドオン。

![example](example-basic/bin/data/stroke_debug.png)

## 特徴

- ポリラインから任意の太さの三角形メッシュを生成
- Cap タイプ: BUTT, ROUND, SQUARE
- Join タイプ: MITER, ROUND, BEVEL
- ofPolyline, ofPath, 手動頂点入力に対応
- 閉じた形状に対応

## 使い方

```cpp
#include "ofxStrokeMesh.h"

// 基本的な使い方
ofxStrokeMesh stroke;
stroke.addVertex(100, 100);
stroke.addVertex(200, 150);
stroke.addVertex(300, 100);
stroke.setWidth(10);
stroke.setColor(ofColor::red);
stroke.setCapType(ofxStrokeMesh::CAP_ROUND);
stroke.setJoinType(ofxStrokeMesh::JOIN_ROUND);
stroke.update();
stroke.draw();

// ofPolyline から
ofPolyline line;
line.addVertex(0, 0);
line.addVertex(100, 50);
line.addVertex(200, 0);

ofxStrokeMesh stroke(line);
stroke.setWidth(5);
stroke.update();
stroke.draw();

// ofPath から（テキストのアウトラインなど）
ofPath path;
// ... path を設定 ...
ofxStrokeMesh stroke(path);
stroke.update();
stroke.draw();

// 可変幅ストローク
ofxStrokeMesh brush;
brush.addVertexWithWidth(100, 100, 5.0f);   // 細い
brush.addVertexWithWidth(200, 150, 30.0f);  // 太い
brush.addVertexWithWidth(300, 100, 10.0f);  // 中くらい
brush.setCapType(ofxStrokeMesh::CAP_ROUND);
brush.setJoinType(ofxStrokeMesh::JOIN_ROUND);
brush.update();
brush.draw();
```

## API

### Cap タイプ
- `CAP_BUTT` - 端を直角に切る（デフォルト）
- `CAP_ROUND` - 端を半円で丸める
- `CAP_SQUARE` - 端を直角に、太さの半分だけ伸ばす

### Join タイプ
- `JOIN_MITER` - 角を鋭く尖らせる（デフォルト）
- `JOIN_ROUND` - 角を丸める
- `JOIN_BEVEL` - 角を平らに落とす

### メソッド

```cpp
// 設定
void setWidth(float width);
void setColor(ofColor color);
void setCapType(CapType type);
void setJoinType(JoinType type);
void setMiterLimit(float limit);

// 入力
void addVertex(float x, float y, float z = 0);
void addVertexWithWidth(float x, float y, float width);  // 可変幅
void setWidths(const vector<float>& widths);             // 太さ配列を設定
void setShape(const ofPath& path);
void setShape(const ofPolyline& polyline);
void setClosed(bool closed);

// コア
void update();  // 設定変更後に呼ぶ
void draw();

// アクセス
ofMesh& getMesh();
vector<ofPolyline>& getPolylines();
```

## 動作環境

- openFrameworks 0.12.x

## ライセンス

MIT License
