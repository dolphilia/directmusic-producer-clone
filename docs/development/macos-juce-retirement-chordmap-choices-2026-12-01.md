# ChordMap Map Detailsの候補欄

段階2の1bで、Map Detailsのページ、Graph Node、Chord Palette、SubChord Layer、Connection／SignPostの共用欄、Connection Destination、Cadenceを `ClassicComboPaint` と `ClassicChoicePopup` に接続した。欄と候補一覧の図形・組版は固定Reskiaが生成し、AppKitの専用ビューに提示する。ページ、節点、SignPostが切り替わると一覧を閉じて候補を作り直す。項目の識別子と接続先の変更は既存のフォームと編集履歴が受け取る。JUCEのホスト、ChordMapの親メニュー、グラフ、表セルは台帳の別の行で追う。[実装](../../apps/desktop/src/editors/ChordMapEditor.cpp) · [残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md#juce描画退役の依存追跡段階0)

| 対象 | SHA-256 |
| --- | --- |
| 比較用arm64実行ファイル | `3a26813ca7e1f7fa54f8eee97b01cfd87978cf829364e5c969ca35a4fece9a9f` |
| 比較用ZIP | `01579c0b3231bd60ec0a287b0c498d97636b9f02d5e354d03ff63d2c1a834dc6` |
| 初回実装のarm64実行ファイル | `fb1d3a9b8487f1b2374b7b0b660ac77025551eff0a7879cf4894258ff473e51c` |
| 一覧の高さを調整したarm64実行ファイル | `ae4133b466f40879b723ecff7de6abf75bec96f91bdd64cd9c9f8c5e0bf156f6` |
| 一覧の高さを調整したZIP | `89087c3b0b30e3a0e122d9162b7c747cfa550ff82f036893bf8e1099e407a3e2` |
| Connection Destinationの日本語文字幅を調整したarm64実行ファイル | `e0e6d7c3ce6c98fcdcb51b058cd3c2a5655ea43e1499d2ec8f94c1ecf975a7c9` |
| Connection Destinationの日本語文字幅を調整したZIP | `bc55a78d92dfd9dcf5ecddb2550b57ca6e2e8c948b4cfb293b4d5a414e6b5f0c` |
| 固定Reskia動的ライブラリ | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Path Study.pro` | `38994adb36f3e0b99da755bf5d81f49ab831b7452df8e66d8cc9ad625fcd42eb` |
| `EditMap.cdp` | `a32143fc657d703e944b5533f44a83af3e9a6292fbe6ab2423ae015127d2859a` |

標準ReleaseからZIPを作成し、新規ディレクトリへ展開してarm64とアドホック署名を確認した。全160 CTestが成功した。`ClassicComboPaint` と `ClassicChoicePopup_mac` のオブジェクトのコンパイル依存にJUCEヘッダーは0件だった。初回実装で実行したReskia無効の比較構成は全159 CTestが成功した。今回の高さ調整はChordMapの標準Release側の7欄に限る。[展開候補、署名、CTestと依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/chordmap-detail-choices-aligned/>) · [初回実装の比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-chordmap-detail-choices-native-ctest.log>)

## 通常操作と診断PNG

展開実行ファイルを `--open`、`--ui-settings`、`--monitor-probe` で起動した。`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` は通常比較で `1` とした。フォームの比較は音声機器を開かない試験用ライブラリを使った。ChordMapからの生成と実機再演奏はグラフ本体の段階3の試験に引き継ぐ。[実行手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-chordmap-detail-choices.py>) · [先行候補の実機出力とWAV](macos-reskia-chordmap-integration-2026-11-29.md#変更した接続からの生成と別起動)

英語1280 pt・2×で、旧・新候補ごとに `Path Study.pro` を別の作業コピーから起動した。Treeで `EditMap.cdp` を展開し、子の `EditMap` を開いた。ChordMapメニューのMap Detailsからページ一覧を開き、Connectionsを指した状態でEscを押してMapを保持した。続けてChord Paletteを取り消し、ChordページをReturnで開き、Graph Node、SubChord Layer、SignPost、Cadence、ConnectionとConnection Destinationを操作した。両候補の欄と一覧の矩形、候補名とAX行のクリック領域は採取した12一覧で一致した。ページ一覧の行高は23 pt、PaletteとGraph Nodeは24 pt、他の欄は22 pt、Cadenceは23 ptだった。ページ一覧の見た目は161,840画素中2,311画素、Palette一覧は273,760画素中8,429画素に差があり、記録した差分矩形は文字の範囲に収まった。[比較用候補の画面とAX](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-operate-old-en2/>) · [新候補の画面とAX](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-operate-new-en2/>) · [欄と一覧の画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-detail-pixels-en2.txt>)

両候補で `1 BM` の接続先を `2 DM` からEndへ変え、ApplyとSave Fileを実行した。`EditMap.cdp` だけが変わり、保存した入力一式は新旧で全バイト一致した。Undoで元のCDPのハッシュに戻り、Redoで `d160b5d8db0b38062aaf723c73f771a1552922a579b831c0bb64303839178c1e` の保存値に戻った。別プロセスでProjectを開いてTree、Map Details、ConnectionsからEndを確認し、Chord Path and Signpostsに戻った。起動引数、倍率、入力設定、前後の一覧、保存前後のハッシュ、別起動のAXを各試行に記録した。

`--snapshot-chordmap-choices` で、通常起動中に開いたページ一覧の診断PNGを採取した。画面と同じ2×の161,840画素中、157画素に最大RGB差1があった。PNGのSHA-256は `e6800637952840ea18e8139d1937ff9373806b12e3489ba0dfc3df0870672851`。描画ログは一覧を所有窓の専用Reskia NSViewとして記録した。Esc後のAXフォーカスは、ページ、Palette、SubChord Layer、Cadence、Connectionで両候補とも元の欄に戻った。[診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-operate-new-en2/diagnostic.png>) · [矩形・画素差・フォーカス](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-comparison-en2.json>)

日本語900 pt・1×でも12一覧の矩形と5欄のEsc後のAXフォーカスが一致した。狭幅ではPaletteを独立AppKitパネルで提示し、左の欄から開いてEscで戻った。ページ一覧の画素差は40,460画素中1,142画素だった。同じ接続先「終了」の保存値とUndo／Redo、別起動は英語2×のファイルと全バイト一致した。[旧候補の日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-operate-old-ja1-full/>) · [新候補の日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-operate-new-ja1-full/>) · [矩形・画素差・フォーカス](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-comparison-ja1-full.json>)

英語1280 pt・1×でも12一覧と別起動後のページ一覧の矩形が一致した。ページ一覧の画素差は40,460画素中1,142画素、Paletteは68,440画素中3,701画素だった。保存・Undo／Redo・別起動のハッシュとEsc後のフォーカスを比較した。[英語1×の矩形・画素差・フォーカス](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-comparison-en1.json>)

日本語900 pt・2×でも、ページ一覧は旧・新とも `596,172,340,119` ptで、161,840画素中2,311画素に差があった。8試行すべてで既存の同じ操作から入力、編集後、Undo後、Redo後、別起動のファイル一式が一致した。[日本語2×の矩形・画素差・フォーカス](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-comparison-ja2.json>)

候補 `e0e6d7c3…` と比較用候補で英語2×の空のCadenceを開いた。`(no choices)` の矩形は両方 `976,753,113,27` ptで、12,204画素中626画素に差があった。無効行をクリックしてEscで閉じ、空の値と素材一式を保持した。新候補のAXも候補を無効と報告した。[旧候補の空一覧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-empty-old-en2-verified/>) · [新候補の空一覧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-empty-new-en2-verified/>)

ページ一覧のConnectionsの文字幅は英語2×・日本語2×で新旧120 pxだった。日本語表示の接続先一覧で「終了」の文字幅は旧40 px、新34 pxだったため、Connection Destinationの閉じた欄と一覧の日本語文字を12.9 ptに調整した。変更範囲は当該欄の日本語組版。展開候補 `e0e6d7c3…` では「終了」の文字幅が閉じた欄・一覧ともに1×で19 px、2×で40 pxとなり、旧候補に一致した。日本語900 pt・1×／2×で、12一覧と別起動後の一覧の矩形、Esc後のフォーカス、編集・Undo／Redo・保存・別起動を再試験し、比較用候補とファイル一式が全バイト一致した。標準Releaseで160 CTestが成功した。[調整前の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-caption-ink.json>) · [調整後の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-japanese-adjusted-caption-ink.json>) · [日本語1×の再試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-comparison-ja1-width.json>) · [日本語2×の再試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-comparison-ja2-width.json>) · [展開候補とビルド](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/chordmap-detail-choices-japanese/>)

## 初回と倍率変更時の復旧

候補 `ae4133b4…` の英語1280 pt・2×で `PRODUCER_COMBO_SURFACE_FAILURE=initial` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE=initial` を指定した。欄と一覧の初回失敗でAppKitが状態を表示し、ページ一覧の「Choices unavailable」を画面で採取した。ホストの既定設定では両方を `resize` にし、ページ一覧を開いたまま同一画面を2×→1×→2×に変更した。ログで欄・一覧の前フレーム保持を確認し、往復前後は161,840画素中66画素に最大RGB差2があった。両試行とも復旧後に接続先の確定、Undo／Redo、保存、別起動を行い、通常操作とファイル一式が一致した。[初回の画面と復旧後の保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-failure-initial-en2/>) · [倍率変更の画面、ログと復旧後の保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/chordmap-details-failure-resize-en2/>)

Map Detailsの7欄を受け入れた。標準Releaseの欄と候補一覧は直接Reskiaで描き、AppKitから提示する。フォームと編集コマンドを接続するJUCEホストと、Reskia無効構成の `juce::ComboBox` は段階6の削除対象として引き継ぐ。倍率の異なる物理ディスプレイ間での移動は統合試験で再確認する。
