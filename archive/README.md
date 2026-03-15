# Archive Policy

`archive/` は「削除前の退避先」であり、ビルド対象ではない。

## Archive するもの

- merge artifact (`*conflicted copy*`)
- 使っていない planning memo
- legacy snapshot
- 生成し直せる build output を手で退避したい場合の置き場

## Archive しないもの

- 現行ビルドで参照される本体コード
- `addons/` の正規実装
- `src/` のコア実装

## Current Rule

- `addons/` を正規系とする
- `src/oflike/addons` は当面 legacy compatibility として残す
- conflicted copies は `archive/conflicted/` へ移す
