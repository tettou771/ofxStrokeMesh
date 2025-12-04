#pragma once
#include "ofMain.h"

class ofxStrokeMesh {
public:
    // Processing / NanoVG ライクなスタイル定義
    enum CapType {
        CAP_BUTT,   // バット（標準：スパッと切る）
        CAP_ROUND,  // 丸（半円）
        CAP_SQUARE  // 四角（太さの分だけ伸ばす）
    };

    enum JoinType {
        JOIN_MITER, // マイター（鋭角に尖らせる）
        JOIN_ROUND, // 丸（角を丸める）
        JOIN_BEVEL  // ベベル（角を平らに落とす）
    };

    // ----------------------------------------------------------
    // コンストラクタ
    // ----------------------------------------------------------
    
    // 1. 引数なし（自分で addVertex していく、または後で setShape する場合）
    ofxStrokeMesh();

    // 2. ofPath を渡すパターン（文字やSVGデータなど）
    // ofPathは複数の輪郭（contours）を持つことがあるため便利です
    ofxStrokeMesh(const ofPath& path);

    // 3. ofPolyline を渡すパターン（単純な一本線）
    ofxStrokeMesh(const ofPolyline& polyline);


    // ----------------------------------------------------------
    // 設定 (Settings)
    // ----------------------------------------------------------
    void setWidth(float width);
    void setColor(ofColor color);
    
    // 端と角のスタイル
    void setCapType(CapType type);
    void setJoinType(JoinType type);
    
    // Miter Join の時に、どこまで尖るのを許容するか（デフォルト: 10.0くらい）
    void setMiterLimit(float limit);


    // ----------------------------------------------------------
    // データ入力 (Input)
    // ----------------------------------------------------------
    
    // 頂点を1つずつ追加する（ofPolylineライクな使い方）
    void addVertex(float x, float y, float z = 0);
    void addVertex(glm::vec3 p);

    // 頂点と太さを同時に追加（可変幅ストローク用）
    void addVertexWithWidth(float x, float y, float width);
    void addVertexWithWidth(glm::vec3 p, float width);

    // 太さの配列を直接設定
    void setWidths(const vector<float>& widths);
    
    // 既存の形状をセットして上書きする
    void setShape(const ofPath& path);
    void setShape(const ofPolyline& polyline);
    
    // 閉じた形状にするかどうか
    void setClosed(bool closed);


    // ----------------------------------------------------------
    // 更新と描画 (Core)
    // ----------------------------------------------------------
    
    // 設定に基づきメッシュを再計算する
    // ※形状や太さを変えたらこれを呼ぶ必要があります
    void update();

    // メッシュを描画する
    void draw();


    // ----------------------------------------------------------
    // アクセス (Accessors)
    // ----------------------------------------------------------
    
    // 生成されたメッシュを直接取得（VBOに入れたり加工したり用）
    ofMesh& getMesh();
    
    // 元のラインデータを取得（ofPath由来の場合は複数のPolylineになるためvectorで返す）
    vector<ofPolyline>& getPolylines();


private:
    // 内部データ
    vector<ofPolyline> polylines; // 描画元のラインデータ（複数本に対応）
    vector<float> widths;         // 頂点ごとの太さ（可変幅用）
    ofMesh mesh;                  // 生成後のメッシュ

    // スタイル設定値
    float strokeWidth;            // デフォルトの太さ（widthsが空の場合に使用）
    ofColor strokeColor;
    CapType capType;
    JoinType joinType;
    float miterLimit;
    bool bClosed;
    
    // ダーティフラグ（変更があったか？ updateでチェックするため）
    bool bDirty;

    // 内部ロジック：1本のPolylineをメッシュに追加する
    void appendStrokeToMesh(const ofPolyline& pl, ofMesh& targetMesh, const vector<float>& vertWidths);
    
    // 幾何計算ヘルパー
    glm::vec3 getNormal(glm::vec3 p1, glm::vec3 p2);
};
