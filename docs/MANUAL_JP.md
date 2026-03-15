# KINETIC FLUX — 操作マニュアル (JP)

3Dワイヤーフレーム空間を「シーケンサー」として使う、**物理駆動のグラニュラー・インストゥルメント**です。

**ステータス**: Prototype  
**ビルド**: AU / VST3 / Standalone（JUCE）  
**デザイン言語**: FIL（Technical / Minimalist / Dark-first）

> 読みやすさのため、このドキュメントは **ダークモード**での閲覧を推奨します。

---

## 0) クイックスタート

1. Standaloneを起動、またはDAWにプラグインを挿します。  
2. **DAWでは基本的に再生（Play）が必要**です（デフォルトでHost同期）。  
3. ボールが容器に衝突すると **Impact（衝突イベント）が発生 → グレインが発音**します。  
4. 音声ファイルをシーンへドラッグ&ドロップして、グラニュラーの素材を差し替えます。  
5. 右側タブから、動き／グラニュラー／クオンタイズ／FXを調整します。

---

## 1) これは何か

KINETIC FLUX は「動き」を音に変換します。

- **Impact（イベント）**: 容器への衝突がトリガーとなり、グレインのバーストを生成します。
- **Flow（連続値）**: 位置や速度が、パン／ピッチ／FXを連続的に変化させます。

3Dシーン自体がシーケンサーです。**一般的なステップグリッドUIはありません**。

---

## 2) UI構成（16:9）

**左（メインキャンバス）**: 3Dワイヤーフレーム + ボール（ここが“シーケンサー”）。  
**右（タブ）**:

- `Scene` — Motion Mode / Shape / Balls / Tempo / Cooldown
- `Granular` — グレイン密度／長さ／ピッチ／ジッター
- `Quantize` — グリッド／BPM／スウィング
- `Filter` / `Dist` / `Delay` / `Reverb` — エフェクト別ページ

---

## 3) シグナルフロー（音）

```text
[Physics 60 Hz]
  ├─ Impact events ──► [Granular Engine] ─► [Filter] ─► [Dist] ─► [Delay] ─► [Reverb] ─► OUT (stereo)
  └─ Flow values  ───────────────────────────────────────────────────────► (FX modulation / mapping)
```

補足:
- 現プロトタイプでは、グレインのトリガーは **容器への衝突**のみです（ボール同士の衝突は未使用）。
- FXは **グラニュラー後段**（出力全体）にかかります（グレイン単位ではありません）。

---

## 4) ドラッグ&ドロップ（サンプル読み込み）

シーンへ音声ファイルをドロップすると、素材サンプルを差し替えます。

- 対応（一般的）: `wav`, `aif/aiff`, `flac`, `ogg`, `mp3`, `m4a`, `caf`
- 最大読み込み長: **30秒**（超える場合は先頭から切り詰め）
- ヘッダ表示: `Sample: <name>`
- 未読み込み時は内蔵素材を使用（`Built-in`）

---

## 5) ボール → サウンド（デフォルト）

現在のボール状態が音へマッピングされます。

| モーション信号 | 範囲 | 反映先 |
| --- | --- | --- |
| **Position X** | -1…+1 | **Pan**（左右） |
| **Position Y** | -1…+1 | グレインの **サンプル位置**（0…1） |
| **Position Z** | -1…+1 | **ピッチ変化**（`Z->Pitch`で量を調整） |
| **Speed** | 0…1 | フィルターカットオフ（`Filter Enabled` かつ `Speed -> Cutoff` 使用時） |

FXのモジュレーション（各FXページで設定）:
- **Mod Source**: `Radius`, `Pos X`, `Pos Y`, `Pos Z`, `Speed`, `Proximity`

---

## 6) Scene（動き／物理）

### Motion Mode
- **Constant Speed**: 一定速度で反射し続けます（推奨デフォルト）。
- **Damped**: 重力＋減衰＋衝突（時間と共にエネルギーが減ります）。

### Container Shape
- `Box`, `Sphere`, `Tetrahedron`, `Octahedron`（ワイヤーフレーム）

### Sceneタブの主な操作
| 操作 | 内容 |
| --- | --- |
| `Balls` | 1…8 個 |
| `Tempo` | 物理ステップを倍率でスケール（上げるほど動きが速く、衝突も増えやすい） |
| `Cooldown` | 衝突の最短間隔（トリガー密度を抑える） |
| `Speed` | 巡航速度（Constant Speed時のみ） |
| `Gx/Gy/Gz`, `Restit.`, `Friction` | Damped時のみ |

---

## 7) Granular

タブ: `Granular`

| 操作 | 内容 |
| --- | --- |
| `Level (dB)` | 出力レベル |
| `Length (ms)` | グレイン長 |
| `Burst` | 衝突1回あたりのグレイン数 |
| `Pitch (st)` | ベースのピッチオフセット |
| `Pitch Jit (st)` | グレインごとのピッチばらつき |
| `Z->Pitch (st)` | Zがピッチに与える量 |
| `Pos Jit` | グレイン位置（素材内）ばらつき |

---

## 8) Quantize（クオンタイズ）

タブ: `Quantize`

- `Enable`: 衝突トリガーをグリッドへスナップ
- `Grid`: 1/4 … 1/32（トリプレット含む）
- `Mode`: `Forward` / `Nearest`
- `BPM`: Host/MIDI同期でない場合に使用
- `Swing`: トリプレット以外のグリッドで適用

---

## 9) FX（位置／動きで演奏する）

右タブはエフェクト別に分かれています。考え方は「**ボールの動きでFXを演奏する**」です。

### Filter
タブ: `Filter`

| 操作 | 内容 |
| --- | --- |
| `Enabled` | on/off |
| `Type` | Low-pass / High-pass |
| `Cutoff (Hz)` | ベースカットオフ |
| `Reso` | レゾナンス |
| `Min Hz`, `Max Hz` | Speed→Cutoff の変換レンジ |
| `Speed->` | 0=固定Cutoff / 1=完全に速度追従 |

### Distortion
タブ: `Dist`

| 操作 | 内容 |
| --- | --- |
| `Enabled` | on/off |
| `Drive (dB)` | ベースドライブ |
| `Pos->Db` | 追加ドライブ量（モジュレーション深さ） |
| `Source` | どのモーション信号で変調するか |
| `Mix` | dry/wet |

### Delay
タブ: `Delay`

| 操作 | 内容 |
| --- | --- |
| `Enabled` | on/off |
| `Time (ms)` | ベースディレイタイム |
| `Pos->Ms` | 追加タイム量（モジュレーション深さ） |
| `Source` | どのモーション信号で変調するか |
| `Fbk` | フィードバック |
| `Mix` | dry/wet |

補足:
- ディレイタイムは内部最大で約 **3秒**にクランプされます。

### Reverb
タブ: `Reverb`

| 操作 | 内容 |
| --- | --- |
| `Enabled` | on/off |
| `Mix` | ベースのウェット量 |
| `Pos->` | 追加ウェット量（モジュレーション深さ） |
| `Source` | どのモーション信号で変調するか |
| `Room` | ルームサイズ |
| `Damp` | 減衰 |
| `Width` | ステレオ幅 |

---

## 10) Standalone と Plug-in（重要）

### トランスポート／「音が出ない」場合
- **Plug-in（AU/VST3）**はデフォルトで **Host同期**: DAWで **Play** しないと動作しません。
- **Standalone**はデフォルトで **Internal**: 起動直後から動作します。

### OSC出力（Standaloneのみ）
Standaloneビルドは、テレメトリをUDPで `127.0.0.1:9000` に送信します。

- `/kineticflux/driver` args: `driverIndex`, `ballCount`, `posX`, `posY`, `posZ`, `speed`, `proximity`, `lastImpact`
- `/kineticflux/balls` args: `ballCount`, `driverIndex`, then per ball: `enabled`, `posX`, `posY`, `posZ`, `speed`

---

## 11) トラブルシューティング

| 症状 | 確認ポイント |
| --- | --- |
| DAWで音が出ない | DAWを再生（Play）；トラックがミュートでない；`Level (dB)` を上げる |
| トリガーが多すぎる | `Cooldown` を上げる；`Tempo` を下げる；`Burst` を減らす |
| 動きが少なく単調 | `Tempo` または `Speed` を上げる；`Balls` を増やす |
| FXが荒い／暴れる | `Drive` / `Fbk` / `Mix` を下げる；`Pos->...` の深さを下げる |

