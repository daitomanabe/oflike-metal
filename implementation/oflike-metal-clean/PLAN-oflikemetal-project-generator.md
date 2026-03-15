# oflike-metal Project Generator 仕様書

**Version**: 1.0.0  
**参考**: openFrameworks projectGenerator

---

## 1. 現状のディレクトリ構造

```
oflike_metal/
├── src/
│   ├── core/                    # AppBase, Context
│   ├── render/metal/            # MetalRenderer
│   ├── oflike/                  # oF互換API
│   └── addons/                  # アドオン (oF と違い src 内)
│       ├── ofxOsc/
│       ├── ofxGui/
│       └── ofxSharp/
├── shaders/                     # Metal シェーダー
├── examples/                    # サンプルプロジェクト
│   ├── 01_basics/
│   ├── 02_graphics/
│   └── ...
├── third_party/                 # 外部ライブラリ
│   ├── tess2/
│   ├── oscpack/
│   ├── pugixml/
│   └── nanosvg/
├── apps/                        # ユーザープロジェクト (新規)
│   └── myApps/
│       └── MyProject/
├── templates/                   # プロジェクトテンプレート (新規)
└── projectGenerator             # 本ツール (新規)
```

---

## 2. プロジェクト生成

### 2.1 生成先

```
oflike_metal/
└── apps/
    └── myApps/
        └── MyProject/           ← ここに生成
            ├── MyProject.xcodeproj/
            ├── src/
            │   ├── main.cpp
            │   ├── ofApp.h
            │   └── ofApp.cpp
            ├── bin/
            │   └── data/
            └── addons.make
```

### 2.2 addons.make

```
ofxOsc
ofxGui
ofxSharp
```

---

## 3. パス解決

### 3.1 相対パス計算

プロジェクトから見た oflike_metal へのパス:

```
MyProject/ から見ると:
  ../../../src/oflike/        → oflike API
  ../../../src/addons/ofxOsc/ → アドオン
  ../../../third_party/       → サードパーティ
  ../../../shaders/           → シェーダー
```

### 3.2 Xcode ヘッダー検索パス

```
HEADER_SEARCH_PATHS = (
    "$(OFLIKE_PATH)/src",
    "$(OFLIKE_PATH)/src/oflike",
    "$(OFLIKE_PATH)/src/oflike/**",
    "$(OFLIKE_PATH)/src/core",
    "$(OFLIKE_PATH)/src/render",
    "$(OFLIKE_PATH)/third_party",
    "$(OFLIKE_PATH)/third_party/**",
    "$(OFLIKE_PATH)/src/addons/ofxOsc/src",
    "$(OFLIKE_PATH)/src/addons/ofxGui/src",
)
```

※ `OFLIKE_PATH` は相対パス `$(PROJECT_DIR)/../../..` または環境変数

---

## 4. アドオン構造

### 4.1 現状の配置

```
oflike_metal/
└── src/
    └── addons/
        └── ofxExample/
            ├── src/
            │   ├── ofxExample.h
            │   └── ofxExample.cpp
            ├── libs/                 # (あれば)
            └── addon_config.mk       # (あれば)
```

### 4.2 addon_config.mk (オプション)

```makefile
meta:
    ADDON_NAME = ofxExample
    ADDON_DESCRIPTION = Example addon

common:
    ADDON_INCLUDES = src
    ADDON_INCLUDES += libs/somelib/include

osx:
    ADDON_FRAMEWORKS = CoreML Metal
    ADDON_LDFLAGS = -framework CoreML
```

### 4.3 addon_config.mk が無い場合

デフォルト動作:
- `src/` 以下の全ソースを含める
- 追加フレームワークなし

---

## 5. テンプレート

### 5.1 配置

```
oflike_metal/
└── templates/
    └── default/
        ├── src/
        │   ├── main.cpp
        │   ├── ofApp.h
        │   └── ofApp.cpp
        └── .gitignore
```

### 5.2 main.cpp

```cpp
#include "ofMain.h"
#include "ofApp.h"

int main() {
    ofSetupMetal();
    ofRunApp(new ofApp());
}
```

### 5.3 ofApp.h

```cpp
#pragma once
#include "ofMain.h"

class ofApp : public ofBaseApp {
public:
    void setup() override;
    void update() override;
    void draw() override;
    
    void keyPressed(int key) override;
    void mousePressed(int x, int y, int button) override;
};
```

### 5.4 ofApp.cpp

```cpp
#include "ofApp.h"

void ofApp::setup() {
}

void ofApp::update() {
}

void ofApp::draw() {
    ofBackground(0);
    ofSetColor(255);
    ofDrawCircle(ofGetWidth()/2, ofGetHeight()/2, 100);
}

void ofApp::keyPressed(int key) {
}

void ofApp::mousePressed(int x, int y, int button) {
}
```

---

## 6. Xcode プロジェクト生成

### 6.1 ソース参照

**プロジェクト自身のソース** (コピー):
```
MyProject/src/main.cpp
MyProject/src/ofApp.h
MyProject/src/ofApp.cpp
```

**oflike-metal コア** (参照):
```
$(OFLIKE_PATH)/src/core/**
$(OFLIKE_PATH)/src/render/**
$(OFLIKE_PATH)/src/oflike/**
```

**アドオン** (参照):
```
$(OFLIKE_PATH)/src/addons/ofxOsc/src/**
$(OFLIKE_PATH)/src/addons/ofxGui/src/**
```

**サードパーティ** (参照):
```
$(OFLIKE_PATH)/third_party/oscpack/**
$(OFLIKE_PATH)/third_party/pugixml/**
```

### 6.2 シェーダー

```
$(OFLIKE_PATH)/shaders/*.metal
```

→ Compile Sources (Metal) に追加

### 6.3 リソース

```
MyProject/bin/data/
```

→ Copy Bundle Resources に追加

### 6.4 フレームワーク

必須:
```
Metal.framework
MetalKit.framework
Cocoa.framework
QuartzCore.framework
CoreFoundation.framework
IOKit.framework
```

アドオン依存 (addon_config.mk から):
```
CoreML.framework      (ofxSharp)
Accelerate.framework  (ofxSharp)
Network.framework     (ofxNetwork)
```

### 6.5 ビルド設定

```
MACOSX_DEPLOYMENT_TARGET = 13.0
CLANG_CXX_LANGUAGE_STANDARD = c++17
GCC_OPTIMIZATION_LEVEL = 0 (Debug) / fast (Release)
METAL_ENABLE_DEBUG_INFO = YES (Debug) / NO (Release)
```

---

## 7. CLI

### 7.1 使い方

```bash
# 新規プロジェクト作成
./projectGenerator MyProject

# アドオン指定
./projectGenerator MyProject -a ofxOsc,ofxGui,ofxSharp

# 出力先指定
./projectGenerator MyProject -o apps/experiments

# 既存プロジェクト更新 (addons.make を読んで再生成)
./projectGenerator -u apps/myApps/MyProject
```

### 7.2 オプション

```
引数:
  projectName          プロジェクト名

オプション:
  -o, --output <path>  出力先 (default: apps/myApps)
  -a, --addons <list>  アドオン (カンマ区切り)
  -u, --update         更新モード
  -p, --platform       osx / ios (default: osx)
  -h, --help           ヘルプ
```

---

## 8. 処理フロー

### 8.1 新規作成

```
1. 出力ディレクトリ作成
   apps/myApps/MyProject/
   apps/myApps/MyProject/src/
   apps/myApps/MyProject/bin/data/

2. テンプレートをコピー
   templates/default/src/* → MyProject/src/

3. addons.make 作成
   指定されたアドオン名を書き出し

4. アドオン情報収集
   各アドオンの:
   - ソースファイル一覧 (src/**/*.{h,cpp,mm})
   - addon_config.mk (あれば)

5. Xcode プロジェクト生成
   - project.pbxproj 作成
   - ソース参照追加
   - ヘッダーパス設定
   - フレームワークリンク

6. 完了メッセージ
```

### 8.2 更新

```
1. addons.make 読み込み
2. アドオン情報収集
3. Xcode プロジェクト再生成
   (src/ 内のユーザーコードは維持)
```

---

## 9. ファイル収集ルール

### 9.1 ソースファイル

```
拡張子: .h, .hpp, .cpp, .c, .mm, .m, .swift
```

### 9.2 除外パターン

```
.*              # 隠しファイル
build/          # ビルド出力
*.xcodeproj/    # Xcode プロジェクト
*.xcworkspace/
```

### 9.3 アドオンソース収集

```cpp
// 疑似コード
vector<string> getAddonSources(string addonName) {
    string addonPath = OFLIKE_PATH + "/src/addons/" + addonName;
    return glob(addonPath + "/src/**/*.{h,hpp,cpp,c,mm,m}");
}
```

---

## 10. 利用可能アドオン一覧

projectGenerator 起動時に `src/addons/` をスキャン:

```
Available addons:
  [core]
    ofxOsc
    ofxGui  
    ofxNetwork
    ofxXmlSettings
    ofxSvg
  
  [native]
    ofxSharp
    ofxNeuralEngine
    ofxMetalCompute
    ofxVideoToolbox
```

---

## 11. 出力例

```bash
$ ./projectGenerator MyGaussianApp -a ofxSharp,ofxOsc

Creating project: MyGaussianApp
Output: apps/myApps/MyGaussianApp

Copying template files...
  ✓ src/main.cpp
  ✓ src/ofApp.h
  ✓ src/ofApp.cpp

Creating addons.make...
  ✓ ofxSharp
  ✓ ofxOsc

Collecting addon sources...
  ofxSharp: 12 files
  ofxOsc: 8 files
  (dependency) ofxMetalCompute: 6 files

Generating Xcode project...
  ✓ MyGaussianApp.xcodeproj

Done! Open MyGaussianApp.xcodeproj in Xcode.
```

---

## 12. チェックリスト

### 基本
- [ ] テンプレートコピー
- [ ] addons.make 読み書き
- [ ] ソースファイル収集
- [ ] Xcode プロジェクト生成

### Xcode 設定
- [ ] ソース参照 (プロジェクト/コア/アドオン)
- [ ] ヘッダー検索パス
- [ ] フレームワークリンク
- [ ] シェーダーコンパイル
- [ ] リソースコピー

### addon_config.mk
- [ ] パース
- [ ] ADDON_FRAMEWORKS 処理
- [ ] ADDON_INCLUDES 処理
- [ ] ADDON_LDFLAGS 処理

### CLI
- [ ] 引数パース
- [ ] 新規作成モード
- [ ] 更新モード (-u)
- [ ] アドオン一覧表示