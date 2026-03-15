# エフェクト・カタログ（30）

このカタログは、自然言語→Patch変換の**操作対象**を定義する。各エフェクトは必ず `mix (0..1)` を持ち、LLMが触れるパラメータはここに列挙されたものに限定する。

---

### tonemap — トーンマップ/露光  
**カテゴリ:** color / **特性:** 1pass
- 説明: 露光・ガンマ・トーンカーブでダイナミックレンジを整える（filmic寄り）。
- キーワード例: 露光, 明るさ, 暗く, シネマ, filmic, トーン, コントラスト, ガンマ
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0` — 0=無効, 1=完全適用
  - `exposure` (float) range [-2.0, 2.0] default `0.0` — 露光（stop相当の概念）。+で明るく。
  - `gamma` (float) range [0.5, 2.5] default `1.0` — 1=ニュートラル。
  - `contrast` (float) range [-1.0, 1.0] default `0.0` — 0=ニュートラル。+で強く。

### colorMap — カラーマップ/LUT/デュオトーン  
**カテゴリ:** color / **特性:** 1pass
- 説明: パレット変換（LUT/グラデーションマップ的）で世界観を一発変更。
- キーワード例: LUT, デュオトーン, パレット, 色替え, 世界観, ネオン, モノクロ, カラーグレード
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `palette` (enum) range {neutral, warm, cool, neon, mono, sunset, cyber} default `neutral` — 作品側で用意したパレットセット。
  - `strength` (float) range [0.0, 1.0] default `0.7`

### hslShift — HSLシフト/パレットサイクル  
**カテゴリ:** color / **特性:** 1pass
- 説明: 色相回転や彩度/輝度の揺らぎで色を泳がせる。
- キーワード例: 色相, 回転, サイクル, 彩度, 色を変える, 虹, カラフル, psychedelic
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `hue` (float) range [-1.0, 1.0] default `0.0` — -1..1を-180..180度相当として扱う想定。
  - `saturation` (float) range [-1.0, 1.0] default `0.0`
  - `cycleSpeed` (float) range [0.0, 2.0] default `0.0` — 0=静止。

### vignette — ビネット/周辺減光  
**カテゴリ:** lens / **特性:** 1pass
- 説明: 周辺を落として中心に視線を集める。
- キーワード例: 周辺, 中心, ビネット, 暗く, 集中, cinema
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `strength` (float) range [0.0, 1.0] default `0.4`
  - `radius` (float) range [0.0, 1.0] default `0.7`
  - `softness` (float) range [0.0, 1.0] default `0.6`

### chromaticAberration — 色収差/色ズレ  
**カテゴリ:** lens / **特性:** 1pass
- 説明: RGBを半径方向にずらしてレンズっぽさ/サイバー感を出す。
- キーワード例: 色収差, 色ずれ, RGB, レンズ, サイバー, にじみ
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `amount` (float) range [0.0, 1.0] default `0.3`
  - `radial` (float) range [0.0, 1.0] default `1.0`

### bloom — ブルーム/グロー  
**カテゴリ:** light / **特性:** multi
- 説明: 明部が滲む発光表現。ライブ/VJで定番。
- キーワード例: ブルーム, グロー, 発光, 光, 滲み, neon
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `threshold` (float) range [0.0, 1.0] default `0.7` — 低いほど広く光る。
  - `intensity` (float) range [0.0, 2.0] default `0.8`
  - `radius` (float) range [0.0, 1.0] default `0.4`

### godRays — ゴッドレイ/ライトシャフト  
**カテゴリ:** light / **特性:** multi
- 説明: 明るい部分から放射状の光条。ドラマチックな演出。
- キーワード例: 光条, ゴッドレイ, ray, 逆光, 宗教的, dramatic
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `intensity` (float) range [0.0, 2.0] default `0.6`
  - `decay` (float) range [0.0, 1.0] default `0.6`
  - `lightX` (float) range [0.0, 1.0] default `0.5`
  - `lightY` (float) range [0.0, 1.0] default `0.5`

### dof — 被写界深度/チルトシフト  
**カテゴリ:** lens / **特性:** multi, depth(optional)
- 説明: ピント面以外をボカす。深度が無い場合は擬似（画面中心基準など）で代替。
- キーワード例: ボケ, 被写界深度, DOF, チルト, ミニチュア, focus
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `focus` (float) range [0.0, 1.0] default `0.5`
  - `aperture` (float) range [0.0, 1.0] default `0.3`
  - `tilt` (float) range [-1.0, 1.0] default `0.0`

### motionBlur — モーションブラー/フレームブレンド  
**カテゴリ:** temporal / **特性:** multi, history
- 説明: 時間方向のブラー。速度感・残像。前フレームを使う場合あり。
- キーワード例: 残像, ブラー, motion, スピード, 流れる
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `shutter` (float) range [0.0, 1.0] default `0.4`
  - `samples` (int) range [2, 16] default `8`

### filmEmulation — フィルム質感（粒子/埃/傷/焼け）  
**カテゴリ:** stylize / **特性:** 1pass
- 説明: フィルム粒子・埃・傷・焼けを合成してローファイ感を作る。
- キーワード例: フィルム, grain, 埃, 傷, ローファイ, 古い
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `grain` (float) range [0.0, 1.0] default `0.3`
  - `scratch` (float) range [0.0, 1.0] default `0.1`
  - `burn` (float) range [0.0, 1.0] default `0.0`

### dithering — ディザリング（ブルーノイズ/ベイヤー）  
**カテゴリ:** stylize / **特性:** 1pass
- 説明: 階調をディザで表現し、8bitっぽさやザラつきを制御。
- キーワード例: ディザ, 8bit, ザラ, ノイズ, bayer, blue noise
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `strength` (float) range [0.0, 1.0] default `0.5`
  - `scale` (float) range [0.5, 8.0] default `2.0`
  - `pattern` (enum) range {blueNoise, bayer4, bayer8} default `blueNoise`

### posterize — ポスタライズ/減色  
**カテゴリ:** stylize / **特性:** 1pass
- 説明: 階調を段階化し、ポップ/アニメ調/ポスター調に。
- キーワード例: ポスタライズ, 減色, アニメ, ポップ, 階調
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `levels` (int) range [2, 32] default `8`
  - `dither` (float) range [0.0, 1.0] default `0.2`

### mosaic — モザイク/ピクセル化  
**カテゴリ:** stylize / **特性:** 1pass
- 説明: ブロック単位にサンプリングしてモザイク化。情報隠しやゲーム感。
- キーワード例: モザイク, ピクセル, ブロック, 粗く, ゲーム
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `cellSize` (float) range [1.0, 256.0] default `16.0` — ピクセル単位相当。
  - `shape` (enum) range {square, hex} default `square`

### crt — CRT（走査線/曲面/シャドウマスク）  
**カテゴリ:** retro / **特性:** 1pass
- 説明: ブラウン管の走査線・曲面歪み・マスクを再現。
- キーワード例: CRT, ブラウン管, 走査線, レトロ, scanline
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `scanline` (float) range [0.0, 1.0] default `0.5`
  - `curvature` (float) range [0.0, 1.0] default `0.3`
  - `maskStrength` (float) range [0.0, 1.0] default `0.4`

### vhs — VHS/アナログテープ  
**カテゴリ:** retro / **特性:** 1pass
- 説明: 色にじみ、横ブレ、ノイズ、ドロップアウトでVHS感。
- キーワード例: VHS, アナログ, テープ, ノイズ, 古い, にじみ
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `wobble` (float) range [0.0, 1.0] default `0.3`
  - `noise` (float) range [0.0, 1.0] default `0.3`
  - `dropout` (float) range [0.0, 1.0] default `0.1`

### rgbSplit — RGBスプリット/デジタルグリッチ  
**カテゴリ:** glitch / **特性:** 1pass
- 説明: RGBチャンネルをずらしてデジタル破綻感。
- キーワード例: グリッチ, RGB, スプリット, デジタル, 壊れ
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `amount` (float) range [0.0, 1.0] default `0.4`
  - `speed` (float) range [0.0, 2.0] default `0.8`

### syncTear — 水平ティア/同期ズレ  
**カテゴリ:** glitch / **特性:** 1pass
- 説明: ライン単位の水平ズレ。映像信号の同期外れのような崩れ。
- キーワード例: ティア, 水平, 同期, ズレ, 壊れ, scanline
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `tearCount` (int) range [0, 12] default `2`
  - `maxOffset` (float) range [0.0, 1.0] default `0.2`
  - `speed` (float) range [0.0, 2.0] default `1.0`

### compressionArtifacts — 圧縮アーティファクト（ブロック/リンギング）  
**カテゴリ:** glitch / **特性:** 1pass
- 説明: 動画圧縮/配信っぽいブロック崩れや輪郭のリンギング。
- キーワード例: 圧縮, ブロック, artifact, 配信, mp4, jpeg
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `blockSize` (float) range [4.0, 64.0] default `16.0`
  - `amount` (float) range [0.0, 1.0] default `0.4`

### datamosh — データモッシュ/時間溶け  
**カテゴリ:** temporal / **特性:** history
- 説明: 時間方向の崩壊・溶け。前フレーム依存。
- キーワード例: datamosh, モッシュ, 溶け, 時間, 崩壊, 残像
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `hold` (float) range [0.0, 1.0] default `0.2` — 高いほど前フレーム保持。
  - `decay` (float) range [0.0, 1.0] default `0.7`

### feedbackTrails — フィードバック残像/トレイル  
**カテゴリ:** temporal / **特性:** history
- 説明: 前フレームを加算/減衰しながらフィードバックして軌跡を作る。
- キーワード例: フィードバック, 残像, トレイル, 軌跡, ループ, VJ
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `feedback` (float) range [0.0, 0.99] default `0.85`
  - `zoom` (float) range [-0.05, 0.05] default `0.0`
  - `rotate` (float) range [-0.2, 0.2] default `0.0`

### pixelSorting — ピクセルソート  
**カテゴリ:** glitch / **特性:** multi
- 説明: 輝度等で画素を並べ替えるアート系崩し。
- キーワード例: ピクセルソート, 並べ替え, glitch art, ソート
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `threshold` (float) range [0.0, 1.0] default `0.6`
  - `direction` (enum) range {horizontal, vertical} default `horizontal`
  - `span` (float) range [0.0, 1.0] default `0.5`

### heatHaze — ヒートヘイズ/蜃気楼  
**カテゴリ:** distort / **特性:** 1pass
- 説明: 乱流ノイズで空気の揺らぎ（熱・水中）を表現。
- キーワード例: 揺らぎ, 熱, 蜃気楼, 水中, distortion, ゆらゆら
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `strength` (float) range [0.0, 1.0] default `0.3`
  - `scale` (float) range [0.1, 5.0] default `1.0`
  - `speed` (float) range [0.0, 2.0] default `0.6`

### shockwave — ショックウェーブ/波紋  
**カテゴリ:** distort / **特性:** event
- 説明: 中心から広がるリング状歪み。トリガー的演出に向く。
- キーワード例: 波紋, 衝撃波, ring, shock, ヒット, ドン
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `centerX` (float) range [0.0, 1.0] default `0.5`
  - `centerY` (float) range [0.0, 1.0] default `0.5`
  - `radius` (float) range [0.0, 1.5] default `0.0`
  - `amplitude` (float) range [0.0, 1.0] default `0.4`

### swirl — スワール/渦巻き  
**カテゴリ:** distort / **特性:** 1pass
- 説明: 中心に向かう渦巻き歪み。サイケ系。
- キーワード例: 渦, swirl, twirl, 吸い込む, 回転, psychedelic
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `centerX` (float) range [0.0, 1.0] default `0.5`
  - `centerY` (float) range [0.0, 1.0] default `0.5`
  - `strength` (float) range [-2.0, 2.0] default `0.5`
  - `falloff` (float) range [0.0, 2.0] default `1.0`

### kaleidoscope — カレイドスコープ/万華鏡  
**カテゴリ:** stylize / **特性:** 1pass
- 説明: ミラー対称で分割し、幾何学的な反復を作る。
- キーワード例: 万華鏡, kaleidoscope, ミラー, 対称, 幾何学, 反復
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `segments` (int) range [2, 24] default `6`
  - `rotation` (float) range [-3.1416, 3.1416] default `0.0`
  - `scale` (float) range [0.2, 3.0] default `1.0`

### displacement — ディスプレイスメント/座標変位  
**カテゴリ:** distort / **特性:** 1pass
- 説明: ノイズや外部マップでUVを変位し、万能な歪みを作る。
- キーワード例: 変位, displacement, 歪み, ノイズ, 流体, ゆがむ
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `amount` (float) range [0.0, 1.0] default `0.3`
  - `scale` (float) range [0.1, 10.0] default `1.0`
  - `speed` (float) range [0.0, 2.0] default `0.6`

### edgeOutline — 輪郭抽出/アウトライン  
**カテゴリ:** stylize / **特性:** 1pass
- 説明: エッジ検出で輪郭線を描く（線画/漫画/テックUI）。
- キーワード例: 輪郭, アウトライン, 線画, 漫画, edge, toon
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `edgeWidth` (float) range [0.5, 4.0] default `1.0`
  - `threshold` (float) range [0.0, 1.0] default `0.2`

### halftone — ハーフトーン/網点  
**カテゴリ:** stylize / **特性:** 1pass
- 説明: 網点・スクリーントーン風のドット化。
- キーワード例: 網点, ハーフトーン, comic, ドット, pop art
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `dotSize` (float) range [1.0, 64.0] default `8.0`
  - `angle` (float) range [0.0, 3.1416] default `0.3`
  - `contrast` (float) range [-1.0, 1.0] default `0.2`

### ascii — ASCII/グリフ化  
**カテゴリ:** stylize / **特性:** 1pass
- 説明: 画像を文字/記号で再構成する。
- キーワード例: ASCII, 文字, グリフ, ターミナル, 記号, code
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `cellSize` (float) range [4.0, 64.0] default `12.0`
  - `charset` (enum) range {basic, dense, blocks} default `dense`
  - `invert` (bool) range bool default `False`

### painterly — ペインタリー/油彩（Kuwahara系）  
**カテゴリ:** stylize / **特性:** multi
- 説明: 絵画風の塗り・筆致。写真を絵に寄せる。
- キーワード例: 油彩, 絵画, painterly, Kuwahara, 筆, アート
- 露出パラメータ:
  - `mix` (float) range [0.0, 1.0] default `0.0`
  - `radius` (float) range [1.0, 12.0] default `4.0`
  - `sharpness` (float) range [0.0, 1.0] default `0.4`