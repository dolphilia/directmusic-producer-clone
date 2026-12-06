# Script PropertiesとChordmap参照の見出し

Script PropertiesのNameをAppKitに移し、Languageの見出しと読み込みフラグのチェックをReskiaに接続した。Chordmap参照の見出しも共用のReskia描画へ移した。Languageの即時反映と、空のChordmap一覧をEscで閉じる操作は既存の選択処理を使う。[Propertiesの実装](../../apps/desktop/src/editors/ProducerProperties.cpp)

先行は `2192b6ed…`。署名展開候補の実行ファイルは `ded8bc526e33b82ccda18d7eeffd9294ad784850dc77561fe45df47838e8d50b`、ZIPは `2e64e4a5516d7aa29ae25ccdcd93efccace8ededbd88b97ec610607766b55fa0`。標準160件と比較159件のCTestが通過した。保管先で候補253ファイルと試験資料363ファイルのハッシュ、展開アプリの署名を検証した。[保管台帳](../../local/external-storage/juce-retirement-script-chordmap-properties-2026-12-03.tsv)

- `LangTraceTest.pro` の `Script5.spp` で未確定の名前がディスクへ書かれないことを確認した。Returnで `Script UI Proof` を確定し、読み込みフラグ2件を外し、LanguageをVBScriptへ変更した。対象のScript文書から保存し、4回のUndo／Redoと別起動を日英で照合した。英語2×で診断PNG、日本語1×で見出し面の初回失敗と復旧を確認した。SPPのSHA-256は日英と先行で `72af6473a340f4e4e557de1bf8e549cef5c4803854e2106fbc7d1348f1c7f875`。独立RIFF検査で `schd` は3→0、`scla` はVBScript、`UNFO/UNAM` は新しい名前に変わった。
- 保存したProjectの別起動で `BGPredawn` を再生した。48 kHzのCore Audioで自然終了まで `TrackTrace` を物理3,840 tick・論理4,608 tickに1回実行し、通知 `SCRIPT TRACK TEST` を確認した。音声、Scriptエラー、配送欠落、処理期限超過、外部コールバック欠落、ルーティング欠落は各0件だった。0〜7,680 tickの無音WAVは先行と全バイト一致し、48 kHz・ステレオ16-bit・288,000フレーム、SHA-256 `2af484fce354d1fb7b8c63f29faf3ee48e0ca262d06ae49ba4f21479c0f1864a`。
- 候補0件の `Project2.pro` を英語2×で開き、`Segment1.sgp` のChordmap参照の見出しと空の一覧を確認した。Escで閉じた後の欄の値とディスク上の全素材を保持した。
