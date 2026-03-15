# 自然言語→ポストエフェクト操作（Satin + Claude）設計資料（完全版）

作成日: 2026-01-01

このZIPは、**「自然言語入力でポストエフェクト（PostFX）の設定を調整する」**システムのための、以下をまとめた“設計一式”です。

- **AIの指示書**（Claudeに渡すプロンプト仕様／振る舞い規約）
- **人間向け説明資料**（アーキテクチャ、データ設計、運用ルール）
- **スキーマ**（Patch JSON Schema）
- **エフェクト・カタログ**（30個のPostFX定義・パラメータ）
- **テンプレート／例**（Claude API 요청テンプレ、例パッチ）

---

## この資料の前提（重要）

- 対象は **ポストエフェクトの設定調整のみ**です（生成・編集・シーン構築は対象外）
- PostFX は **チェーン順序固定**を前提（LLMに順序を触らせない）
- LLM（Claude）には **「差分パッチ（Patch）」だけ**を生成させ、最終適用はアプリ側が責任を持つ
- 返答フォーマット崩壊は、MCPではなく **Structured Outputs / スキーマ強制**で抑える（詳細は本文）

---

## フォルダ構成

- `01_AI_INSTRUCTIONS_FULL.md`  
  Claude（LLM）に渡す **完全版の指示書**。出力JSON、解釈ルール、禁止事項、例を含む。

- `02_HUMAN_DESIGN_SPEC_FULL.md`  
  開発・運用・作品制作チーム向けの **完全版設計資料**。

- `03_EFFECT_CATALOG.md`  
  30個のPostFXアイディアを、**ID/カテゴリ/説明/露出パラメータ**で整理。

- `schemas/patch.schema.json`  
  Claudeの出力（Patch）が従うべき **JSON Schema**。

- `schemas/effect_catalog.example.json`  
  エフェクトカタログの **機械可読版**（サンプル）。

- `prompts/`  
  Claude APIに渡す **system/userテンプレ**、およびメッセージ例。

- `examples/`  
  代表的な自然言語入力と、期待するPatch例。

- `implementation_notes/`  
  Satin側のレンダリング構成・PostFXチェーン・スムージング等の実装ノート。

---

## まず読む順番（おすすめ）

1. `02_HUMAN_DESIGN_SPEC_FULL.md`（全体像）
2. `03_EFFECT_CATALOG.md`（操作対象）
3. `01_AI_INSTRUCTIONS_FULL.md`（LLMの契約）
4. `schemas/patch.schema.json`（厳密な形）
5. `examples/`（期待する出力を把握）

---

## ライセンス／注意

この資料は“設計テンプレート”です。実装・作品要件に合わせて修正してください。
