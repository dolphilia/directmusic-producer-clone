# DirectMusic Producer近似版の参照基準

作成：2026-11-10／更新：2026-11-12（日本時間）。[macOS先行再構築計画](../plans/directmusic-producer-macos-reconstruction-plan.md)と[原版GUIへの近似計画](../plans/macos-original-gui-refinement-plan.md)の入力資料。

## 現在参照できるもの

原版の基準となる版は、既存の観測記録にあるDirectMusic Producer 5.3.0.900とする。`legacy/windows/src/`は、その原版のソースではなく、このリポジトリで作られた再構築実装である。

コミット `e48dba8d07ba373fe14b3741fbc44f5b54025c6b` から、Windowsローカルでの原版GUI調査、過去の原版撮影、同梱Helpの掲載図を参照できる。調査索引・ケース記録のMarkdown 34件と画像457点がある。調査用コピーの実行条件と撮影の来歴は、各ケースの記録で確認する。[原版GUI調査](../../legacy/windows/docs/analysis/original-gui/README.md)

続く `4eb821833a48bb37c34deb042c9e6c895f0d994c` は追加の実操作・保存・発音の記録を含む。2コミットを合わせた調査索引・ケース記録102件と画像2,702点は、[原版GUIの資料台帳](../plans/macos-original-gui-source-register.md)から工程別に辿れる。

原版の実行ファイル、CHM全体、Windowsローカルの `work/original-gui/` にある撮影原本・ログ・保存試料はこのコミットの収録範囲外。手元にある文書と画像を参照し、元の試料が使えない場合は同じ状態・値を再現する合成入力を用意する。

DirectMusic Producer 5.3.0.900の目次と索引から辿れる記事は、[原版Helpのトピック台帳](original-help-topics.tsv)で参照先とmacOS版の記事の対応を管理する。[抽出条件と照合結果](../development/macos-help-01-2026-11-28.md)

現在の資料とコードを出発点にし、足りない寸法・描画・操作は推定して実装できる。追加資料の入手やWindows環境を、Mac版の着手条件にはしない。

## 根拠の区分

| 区分 | 意味 | 実装での扱い |
| --- | --- | --- |
| **O：原版観測** | 原版操作の前後、スクリーンショット、保存結果を記した記録 | 観測した版、操作、状態の範囲で仕様の根拠にする |
| **D：形式・静的資料** | RIFF構造、公開SDKに関する記録、Helpの図・記述、保存済み入力 | 画面の構成やデータの意味を設計に使い、操作・発音はMacで検証する |
| **L：再構築実装** | 現在のC++、試験、解析ツール | 再利用の候補。原版そのものの仕様とは扱わず、独自追加や未完了箇所を識別する |
| **I：推定・Mac向け補完** | 資料不足、OS差、生成・DSPの代替に対する設計判断 | 選んだ挙動と理由を残して進める。後で部分的に修正できる境界に閉じ込める |

根拠区分と進捗状態は別に管理する。例えば「Oの記述を基に実装し、Macで検証した」が成立しても、「Macで原版との一致を動的に検証した」とは表示しない。

複数の記述が食い違う場合は、対象版・入力・条件が明確な原版観測を優先し、実装の都合だけで原版仕様を決めない。解決しない差はIとして仮決定して進める。

## 最初に参照する資料

| 基準ID | 対象・出典 | 区分と読み取れること | 制約・注意 |
| --- | --- | --- | --- |
| B01 | [原版参照先の記録](../../legacy/windows/docs/analysis/original-reference-2026-10-10.md) | O／D：対象版、ヘルプ・画像の過去の取得・観測範囲 | 原版の実行ファイルとCHM全体はコミット外。掲載画像はB13 |
| B02 | [UI契約](../../legacy/windows/docs/analysis/ui-compatibility.md)、[UI台帳](../../legacy/windows/docs/analysis/ui-compatibility.json) | O／L：UI01〜UI14の機能群と表示・操作の論点 | 旧40責務や原版同時比較の完了条件は、そのままMacへ移さない |
| B03 | [Frame menu](../../legacy/windows/docs/analysis/ui-frame-menu-2026-11-09.md)、[frame_toolbar.cpp](../../legacy/windows/src/producer/frame_toolbar.cpp) | O／L：先頭メニュー、ツールバーの順序、primary／Current Tempo等 | 原版の全メニューは観測済みではない。ソース内の診断用入口を原版のものと混同しない |
| B04 | [文書ワークスペース](../../legacy/windows/docs/analysis/ui-document-workspace-2026-10-09.md)、[Project Tree](../../legacy/windows/src/producer/project_tree.cpp) | O／L：Main内の文書窓、Treeのdouble-click、Window／Tile／Cascade等 | Macの内部文書窓はJUCEで再構成する |
| B05 | [原版Sequence比較](../../legacy/windows/docs/analysis/ui-sequence-original-2026-11-10.md) | O：strip順、Part表示、鍵盤scroll、Note Properties、Band子窓等 | 過去の保存・画面の限定比較。音声や全画面の一致ではない |
| B06 | [Segment Timeline](../../legacy/windows/src/producer/segment_timeline_window.cpp)、[Properties](../../legacy/windows/src/producer/properties_window.cpp) | L：編集コマンド、画面部品、プロパティ更新、選択の実装候補 | Win32処理を除去し、原版との差が記録された箇所は修正する |
| B07 | [Transportキー](../../legacy/windows/docs/analysis/ui-transport-keyboard-2026-10-10.md)、[再生契約](../../legacy/windows/docs/analysis/playback-contract.md) | O／D／L：Space、先頭再生、停止、再開、時刻の意味 | 旧WASAPI録音やAPI成功を今回の音声受入へ転用しない |
| B08 | [JAZP契約](../../legacy/windows/docs/analysis/jazp-contract.md)、[Framework](../../legacy/windows/src/producer/framework.cpp)、[RIFF](../../legacy/windows/src/producer/riff.cpp) | D／L：`.pro`と文書参照、未知metadata保持、保存・履歴 | 独自DMPJや新JSONと原版JAZPを区別する |
| B09 | [Style契約](../../legacy/windows/docs/analysis/style-contract.md)、[Style実装](../../legacy/windows/src/producer/style.cpp)、[生成接続](../../legacy/windows/src/producer/chord_composition.cpp) | D／L：Pattern、Part、Variation、Band、ChordMapの接続 | 実際の生成をWindows Composerへ委ねた箇所はMacで代替が必要 |
| B10 | [DLS](../../legacy/windows/src/producer/dls.cpp)、[Band](../../legacy/windows/src/producer/band.cpp)、[Wave文書](../../legacy/windows/docs/analysis/wave-document-contract.md) | D／L：楽器、Region、PCM、loop、割当・保存 | JUCEを導入するだけでDLS全仕様が演奏可能になるわけではない |
| B11 | [機能対応表](../../legacy/windows/docs/analysis/feature-map.csv)、[文書factory](../../legacy/windows/src/producer/components.cpp) | D／L：文書・track・補助機能の抜けを確認する索引 | 行数や旧成功件数を新製品の達成率にしない |
| B12 | [Script](../../legacy/windows/docs/analysis/script-document-contract.md)、[Container](../../legacy/windows/docs/analysis/container-contract.md)、[ToolGraph](../../legacy/windows/docs/analysis/tool-graph-contract.md)、[AudioPath](../../legacy/windows/docs/analysis/audio-path-contract.md) | D／L：残りのオーサリング機能と非移植の実行経路 | Active Scripting、COM tool、DMO等はOS非依存の対応範囲を決める |
| B13 | [原版GUI調査索引](../../legacy/windows/docs/analysis/original-gui/README.md) · [掲載画像](../../legacy/windows/docs/analysis/original-gui/figures/) | O／D：新規作成、画面切替、Timeline編集、保存・復元、専用画面の入口 | 原版を操作した画像とHelp図をケースごとに区別する。[Mac版の実施と受入](../plans/original-gui-fidelity-plan.md) |

## 最初から計画へ反映する差分

- 原版Sequence比較の記述では、stripはTempo→Time Sig→Sequence→Bandsの順。再構築版の当時の順とは異なる。表示順と保存上のtrack順を区別して近づける。
- 原版の鍵盤scrollは1操作1半音と記録され、当時の再構築版の12半音とは異なる。Partの縦zoomと表示範囲も再現対象にする。
- Note Propertiesの「Belongs to Beat」を、物理的な発音位置と混同しない。logical timeとoffsetを保って編集する。
- Band子窓のSegment所有者を含むタイトルや、pan／volumeの配置は、コードだけでなく観測記録を基準にする。
- Frame menuで原版と比較した範囲は先頭4メニュー等に限られる。再構築版にあるRecording／Pattern等の上位メニューを、確認なしに原版由来と分類しない。
- Transportキーは、原版Helpの要約では停止中のSpaceがcurrent cursorからPlay、再生中は即時Stop。文字入力欄のSpaceを再生コマンドで奪わない。

出典はB03・B05・B07。未観測の細部はIとして選択する。

## 現在存在する小さな入力

以下は旧試験用の保存入力であり、今回原版から取得したものではない。形式先頭とSHA-256だけをMac上で確認した。原版での再生・編集や、全参照の解決を確認した状態ではない。

| 入力 | サイズ・RIFF形式 | SHA-256 |
| --- | --- | --- |
| [Q1DlsOracle.pro](../../legacy/windows/Q1DlsOracle/Q1DlsOracle.pro) | 372 bytes、JAZP | `4c1e15c44452bef58d37efd4976b4e3969c46e78c17178b4abbf9f2da295aa43` |
| [Song.sgp](../../legacy/windows/Q1DlsOracle/Song.sgp) | 1,412 bytes、DMSG | `55f15b7c97a81959267bb2823cbc779b7012a3594083fc4fd6f19abbce521201` |
| [Tone.dlp](../../legacy/windows/Q1DlsOracle/Tone.dlp) | 2,348 bytes、DLS | `337dbfc3d83fb30c5d6da62fbc9f4cb9c67009f6da932b5fd32caa24d00c53fe` |

実装時は原本を変更せず、小さな作業コピーと独立した合成fixtureを作る。旧Windowsのパスが含まれる場合は元の文字列を保持し、Mac上の参照解決を別の対応情報で行う。原本内の不明なパスやバイトを推測で書き換えない。

## R0で追加する仕様記録

画面・操作・文書・再生の対象ごとに、基準ID、出典の節／関数、採る仕様、根拠区分、未確定事項、Mac向けの差、対応する試験・画面状態を記載する。画面寸法、色、行高等の数値は、観測値と設計値を区別する。

推定の選択理由は開発文書に残し、通常の制作画面へ毎回「推定」と表示する必要はない。ファイルを演奏できない、未対応データを保持したまま開く、といった制作結果に影響する制限はユーザーへ明示する。
