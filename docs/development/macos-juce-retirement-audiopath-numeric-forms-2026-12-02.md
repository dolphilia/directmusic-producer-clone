# AudioPath DesignerのPort・Route・Bufferフォーム

段階2。Add Port、Port Properties、Add PChannel Route、Route Properties、Buffer Propertiesを共用 `TextChoiceContent` に接続した。Reskiaの専用ビューが本文・ラベル・枠・ボタンを描き、AppKitが文字入力、フォーカスとAXを扱う。PChannel範囲・Buffer番号の解析、VolumeとPanの検証、標準Bufferの変換は既存のAudioPath編集を通る。標準ReleaseのAudioPath Designerから旧フォームを除き、比較構成に残した。[フォームと既存の編集処理](../../apps/desktop/src/editors/AudioPathEditor.cpp) · [共用ビュー](../../apps/desktop/src/appearance/TextChoiceContent_mac.mm)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `8af42a7c32afecc01f1159db13e3715dc18a7e42dc336e066d97b341e7e9ae7c` |
| 比較用ZIP | `0bbec9f2965fab147c8f859099142c6547896f196ce27585e34f5d6d3d8b555a` |
| 展開済みarm64実行ファイル | `b8575e4d9d7e1ff88d3ff1112a215af3c3cc33b5105ebfcfcad78652c1dd50d4` |
| アドホック署名済みZIP | `b7e499b6be7260e8112e5bb43c41098fcb80b290107485ea0d766713becb6925` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Path Designer Proof.pro` | `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69` |
| `Path Study.aup` | `8f48daa52030adbe46fecdf7e220e1659a89758fbe5452407f015d99ef4874a7` |
| `Send Arrangement.sgp` | `355b7dcdbf74a69bf0445330d39c5f5cd44f27e80147591e88bbd9d613be66e2` |

ZIPを空の場所に展開し、arm64と `codesign --verify --deep --strict` を確認した。フォームとAppKitボタンのコンパイル依存とフォームの未解決シンボルにJUCE参照はなかった。標準バンドルの実行ファイルに旧 `AudioPathEditor::Dialog` と `AudioPathEditor::show` のシンボルが無いことを確認した。標準ReleaseのCTest全160件、比較構成の全159件が通過した。[署名、依存とシンボル](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-candidate/) · [標準ReleaseのCTest](../../local/juce-retirement-dec01/audiopath-numeric-forms-release-ctest.log) · [比較構成のCTest](../../local/juce-retirement-dec01/audiopath-numeric-forms-compat-ctest.log)

## 表示と操作

`Path Designer Proof.pro` の作業コピーを開き、Treeの `Path Study.aup` の先頭Mix Groupから編集した。Port PropertiesはMix Groupセルのコンテキストメニュー、他はAudioPath Designerのボタンから開いた。英語1280 pt・2×では5フォーム全てで先行と窓位置・寸法が一致した。Portの2フォームは350×234 pt、Routeの2フォームは499×284 pt、User DefinedのBuffer Propertiesは350×259 ptだった。画面全体の画素差はAdd Portが327,600画素中20,148、Port Propertiesが20,354、Add Routeが566,864画素中40,165、Route Propertiesが40,146、Buffer Propertiesが362,600画素中23,178だった。欄とボタンの矩形を保ち、文字の輪郭と枠、Applyのフォーカス表示に差が出た。[英語2×の先行候補](../../local/juce-retirement-dec01/audiopath-numeric-forms-reference/) · [英語2×の新候補](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-full/)

日本語900 pt・1×でも先行と窓位置・寸法が一致した。Portは350×235 pt、Add PChannel Routeは382×299 pt、Route Propertiesは367×299 pt、Buffer Propertiesは350×259 pt。日本語のRoute説明は両候補で2行となり、折返し位置に差があった。英語1280 pt・1×と日本語900 pt・2×も含め、Apply、Cancel、入力欄の順のTabと逆方向の移動、Escでの取消しを照合した。AppKitは入力欄とボタンのAX矩形を描画矩形の各辺より1 pt広く報告する。[日本語1×の先行候補](../../local/juce-retirement-dec01/audiopath-numeric-forms-baseline-ja1/) · [日本語1×の新候補](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-ja1/) · [英語1×](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-en1/) · [日本語2×](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-ja2/)

## 編集と保存

開始49・8 PChannelsのPortを追加し、先頭Routeを1〜12とBuffer順 `2, 1` に編集した。空のBuffersを確定して切断した後、Undoで接続を復元した。先頭Portの範囲は1〜14に変更し、13〜14にBuffer 1の経路を追加した。Buffer 1のVolumeを−600、Panを−2500に設定した。重複Buffer、既存経路を含まないPort範囲、範囲外のPanでは警告が出て、直前の保存ハッシュを保持した。両候補が保存した各AUPは全バイト一致し、独立RIFF照合でPortの `pcfh`、Routeの `pchh` とGUID順、切断時の宛先数0、Bufferの `dsbd` の符号付き値を確認した。履歴と別起動後に、順序とレベルを再表示した。[保存値の独立照合](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-summary.json)

標準Bufferの変換は `Bus Routing Proof.pro`（`c012f4c53dcebf9d97d979c7019aba7baab1d06b17cf88f930b793777f9fd41b`）と `Bus Study.aup`（`50f80ac1294316403181fb3188e678be37f31de4cd42f886d2304a3e8e049bf1`）で比較した。350×289 ptのフォームで変換の案内を本文と同じ黒い文字で表示した。Volume −850とPan 2100を保存するとUser Definedに変わり、独立RIFF照合で生成Buffer GUIDの3箇所を揃えるとAUPが全バイト一致した。Undoで標準、Redoと別起動でUser Definedとレベルを復元した。Environmental Reverbでは両欄を読み取り専用で表示し、入力と削除を試した後にApplyで無変更保存した。[先行候補の変換](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-conversion-reference/) · [新候補の変換と読み取り専用欄](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-conversion-standard/)

## 診断と復旧

`--snapshot-project-choice` の診断PNGを英語2×の実画面と比較した。Portは327,600画素中270、Routeは566,864画素中627、Bufferは362,600画素中450に差があり、最大RGB差はいずれも1だった。`PRODUCER_AUDIOPATH_ROUTE_SURFACE_FAILURE=initial` でRoute Propertiesの初回描画を失敗させ、AppKitの状態表示と復旧後の編集を確認した。`PRODUCER_AUDIOPATH_BUFFER_LEVELS_SURFACE_FAILURE=resize` で同じ画面を2×→1×→2×と往復したときは、前のReskiaフレームを保持した。往復後のBuffer Propertiesは362,600画素が一致した。両試行で復旧後の保存とUndo／Redoを確認した。[Port診断](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-diagnostic-port/) · [Route診断](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-diagnostic-route/) · [Buffer診断](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-diagnostic-buffer/) · [初回失敗](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-initial-route/) · [倍率往復](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-resize-buffer/)

共用フォームを使うEffect PropertiesでFileOutputとWaves Reverbの表示、読み取り専用欄、Tab、Escを再試験し、取消しとUndo後にProjectの全ファイルが入力時のハッシュと一致した。[Effect Propertiesの回帰試験](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-effect-regression/)

## Core Audioと範囲WAV

両候補で最後に保存したAUPをPrimaryの `Send Arrangement.sgp` に組み込み、SGP内のAUPを照合した。0〜3,072 tickの48 kHz・16-bitステレオWAVは96,000フレームで、両候補の全バイトが一致した。SHA-256は `7b430a13a34ce81ff883a85c3400a5292000cfab97f1339b615996707691a85b`。MacBook Proのスピーカーを出力としたCore Audioでは初回と別起動後にDLS発音72,000フレーム、ピーク0.067477449774742を採取した。2秒で自然終了し、終端ピーク、ルーティング欠落、描画期限超過、外部コールバック欠落は0だった。物理画面間の移動と音響録音・聴取は統合試験で確認する。[先行候補のCore AudioとWAV](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-audio-reference/) · [新候補のCore AudioとWAV](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-audio/) · [独立照合](../../local/juce-retirement-dec01/audiopath-numeric-forms-final-summary.json)
