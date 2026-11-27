# DirectMusic Producer CloneのRust版プロトタイプと再構築の進め方

2026-11-26 採用。最初に小さなmacOSアプリで、採用した技術基盤を実際の編集・再生・保存につなげる。成立を確認したら複数文書を扱う共通画面を作り、現行Mac版のソースと実機操作を主な比較基準として、機能を一連の操作ごとに移す。[Rust＋α技術基盤](rust-technology-foundation-2026-11-26.md)

## 1. 最初のプロトタイプ

現行アプリと並べて起動できる試作用の実行ターゲットを用意する。CargoからC ABIを通して、CMakeでビルドした既存の文書・編集履歴・保存・再生機能を呼ぶ。Rust側は描画、入力、選択やズームなどの画面状態を担当する。現在は音声機器とMIDIの組み込みが `PRODUCER_BUILD_DESKTOP` に連動しているため、Rust側の起動から既存の音声経路を使えるよう、GUIアプリと音声機能のビルド条件を分ける。[現行の依存方向](../architecture/repository-layout.md#依存方向) · [音声機能のビルド条件](../../modules/engine/CMakeLists.txt)

一つのProjectの作業コピーで、**開く → Timelineのノートを1音移動する → Undo／Redo → 再生・停止 → 保存 → 別起動で再読込**を通す。入力の第一候補は `EditPosition` とし、同じ操作を現行Mac版でも行って保存値と再読込結果を採る。DLS・Wave・CCを含む再生負荷の確認には、続いて `Stage` を使う。[WGUI-17-01の操作と演奏の照合](../development/wgui-17-01-2026-11-21.md)

| 項目 | 試す操作と比較する結果 |
| --- | --- |
| 描画と入力 | `vello_gpu`＋`wgpu`でTimelineと名前欄を描画し、`tiny-skia`＋`softbuffer`にも切り替える。Retinaと900／1280 pt幅で、スクロール・ズーム後の拍線、ノート位置、クリック・ドラッグの判定を確認する。 |
| 日本語IME | 名前欄で入力、候補表示、確定、取消しを試す。候補がキャレットに追従し、変換中のEnter・Space・EscがダイアログやTransportを誤って動かさないことを確かめる。文書への変更は変換確定時に反映する。 |
| 文書と保存 | 移動したノートのtickと長さ、Undo／Redoの結果、保存した文書と別起動後の状態を同じ入力・操作の現行Mac版と照合する。 |
| 再生中の負荷 | 初回は既存JUCEの音声I/Oで再生し、同じTimelineをGPU／CPUの両経路で操作する。フレーム時間、Core Audioコールバックの処理時間と処理期限超過、ドロップアウトを比較する。 |

CPALは早めに別の試行で確認する。JUCEで採った結果を基準に、同じ入力・再生処理・音声設定でデバイス層をCPALに替え、再生位置、MIDI時刻、機器の切替・復帰、書き出しを照合する。GUI移行の試験とI/O差し替えの比較は実施記録を分ける。[CPALとJUCEの分担](rust-technology-foundation-2026-11-26.md#必要に応じて組み込む技術)

大枠へ進む目安は、同じ試作で描画の切り替え、日本語入力、ノート編集・再生・保存・別起動での復元を確認でき、残る差を描画、入力、文書・保存、音声のどこで直すか判別できることとする。差が見つかった場合は、該当する処理を切り分けて同じ入力で再試験する。

## 2. 共通画面から機能を広げる

1. **複数文書を扱う大枠を作る。** メニュー、Project Tree、文書領域、Properties、Transportをつなぐ。2文書を開いて切り替え、前面の文書、編集対象、再生対象、フォーカスとショートカットが現行Mac版と同じ操作で対応するかを確認する。
2. **一連の操作ごとに実装する。** Segment／Sequenceの編集・再生・保存を先に通し、Band／DLS／Wave、Style／Pattern／Motifや参照を含む操作へ広げる。各機能で通常の入口、選択、確定・取消し、Undo／Redo、保存・別起動、再演奏や書き出しのうち該当する結果を照合する。
3. **現行の統合受入ケースにつなぐ。** 対応するWGUIとS1〜S6の記録から利用できる条件を引き継ぐ。画面上の状態、保存物、Core Audioコールバック、WAV／SMFを個別に記録し、実音の録音・聴取と物理MIDIも実施した範囲を明記する。[現行の受入計画](../plans/macos-windows-gui-followup-9ceedcdd-plan.md) · [統合受入の結果](../development/wgui-17-01-2026-11-21.md)

## 3. 比較基準と原版の参照

- **現行Mac版を主な比較基準にする。** 比較に使うRelease、対応するソースの版、実行ファイルのハッシュ、素材を含むProjectの作業コピー、開始状態と操作手順を結び付けて記録する。現行版の修正を採り入れるときは、該当ケースの比較基準を更新し、以前の証拠は採取時の版に結び付けて扱う。[既存の受入記録](../development/wgui-17-01-2026-11-21.md) · [外部ディスクの開発手順](../development/external-storage.md)
- **Rust版で一連の操作が通る段階から、疑問が残るケースを原版で確認する。** 既存の観測資料とCrossOverを先に参照し、挙動が判別しづらいケースはUTMのWindows XPでも観測する。原版の版、入力、操作前後、環境ごとの結果を記録する。UTMでは入力を一つずつ送り、画面への反映を確認してから次へ進む。[原版との照合基準](../reference/directmusic-producer-macos-baseline.md) · [CrossOverでの観測](../development/original-producer-macos-runtime-2026-11-22.md) · [UTMでの比較手順](../development/original-producer-utm-xp-2026-11-23.md#比較の進め方)

プロトタイプの実装順、JUCEとCPALの比較条件、判定方法は[プロトタイプ作成とCPAL検証の計画](../plans/rust-prototype-cpal-validation-plan.md)に記録する。

2026-11-26の判定では、EditPositionの編集・履歴・保存・別起動、描画切り替え、日本語IMEを確認し、複数文書の大枠へ進行可とした。次工程はJUCE出力で2文書の切替と操作対象の照合から始める。CPALは録音・聴取と計測を踏まえ、検証済みのmacOS環境で選択式の音声出力として組み込み可とした。外付け音声機器の物理的な切断・復帰と物理MIDIは、今回の判定対象から除外した。[採用判断](../decisions/0005-rust-multi-document-prototype.md) · [計画書の最終判定](../plans/rust-prototype-cpal-validation-plan.md#7-最終判定)
