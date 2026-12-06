# Helpとプラグインの単一選択一覧

標準のHelp索引・検索とPlug-in Instrumentsの割当から `juce::ListBox` を外した。共用の一覧は表示範囲に応じて行を配置し、単一選択、キー、スクロール、AXを扱う。行は既存のReskia面で描く。プラグインの割当・汎用エディターとNote Colourのキャプションを共用の表示ラベルに移した。比較構成は従来の一覧を使う。[単一選択一覧](../../apps/desktop/src/appearance/NativeSelectionList.h)

arm64署名済み実行ファイルは `8e2c2ba6ef757f03d2197cb6608dcabe6d621cb1b48f2660f36774d1c3802635`、ZIPは `8b6213ee320f17117964d70a0d4a9d7f9933424b252cc93a73f00c109652b728`。標準160件、比較159件のCTestが通過した。標準の製品オブジェクトで `ListBox` を直接生成する翻訳単位は9から7、`Label` は16から12へ減り、一覧を収める `Viewport` は11から12へ増えた。標準リンクは `juce_graphics` 18入力、`juce_gui_basics` 5入力。描画専用59オブジェクトのJUCEヘッダー参照は0件。[署名候補と監査](../../local/juce-retirement-dec01/appkit-single-selection-lists-signed.EVJXri/) · [試験資料](../../local/juce-retirement-dec01/appkit-single-selection-lists-proof.6kUuCU/)

## 署名済み展開候補で確認した操作

- `Six Eight.sgp` からHelpを開いた。英語1280 pt・2×で、索引の初期表示・先頭・末尾・絞り込みと、検索の初期表示・絞り込み・再選択・空結果の8状態を先行候補 `afc0d194…` と比較した。各状態のAXダンプは一致した。各切り出し365,712画素の差は7画素、最大3階調だった。HomeとEndで索引の両端へ移動し、項目から本文を開き、印刷を取り消して文書へ戻った。日本語900 pt・1×で索引と検索の日本語入力、変換の確定・取消し、貼り付け、履歴の戻る操作、印刷取消しを確認した。[Helpの実行記録](../../local/juce-retirement-dec01/appkit-single-selection-lists-proof.6kUuCU/help/)
- `Rack comparison.pro` で署名済みVST3プローブをPChannelに割り当てた。英語2×で割当一覧と汎用エディターのAXは先行と一致した。汎用エディターの4状態は各261,936画素のうち2,800～3,413画素に差があり、最大5階調だった。パラメーターの編集と既定値へのダブルクリック、保存と別起動を確認した。両候補の保存済みPRO・SGPは一致し、範囲WAVのSHA-256は `b231dbf6475eca845acab9765fa21733f9879ee3d5cc01e35a36713a68d322c5`。候補は48 kHzのCore Audioコールバックでピーク0.5、非ゼロ56,718フレーム、モニターおよびルーティング欠落0件だった。日本語1×ではBypassを1から0へ変更し、別起動、Core AudioとWAVを確認した。[プラグインの実行記録](../../local/juce-retirement-dec01/appkit-single-selection-lists-proof.6kUuCU/plugin/)
- Note ColourのRGBを編集し、取消し後と別起動後の色を確認した。保存した `ColorStudy.sgp` は先行と同じ `ef1e4cf6943022eb0e589225e48370a001692e0d64a90805c752e2bbce4a3ad4`。[Note Colourの記録](../../local/juce-retirement-dec01/appkit-single-selection-lists-proof.6kUuCU/colour/)

候補265ファイルと試験資料495ファイルをCT2000X8に保管し、ハッシュと展開候補の署名を確認した。複数選択、ドラッグ、同期スクロールを持つ一覧と表は、各操作に合わせて移行する。共用の部品配置、スクロールバーと埋め込みpeerのJUCE依存を追跡する。[保管台帳](../../local/external-storage/juce-retirement-single-selection-lists-2026-12-04.tsv)
