# ChordMapのSignpost表とMap Detailsの描画退役

2026-12-02（日本時間）。Signpost表の背景、行、セル、Cadenceとグループの選択、`<new>` 行、文書背景、仕切り、Map Detailsのラベルと操作部を専用Reskia面に移した。Map Detailsでは既存の `StyleForm` の配置を使い、ChordMapの入力欄をAppKitで提示する。項目の選択、検証、編集中のフォーカスと保存は既存の文書と窓に接続した。Wave Trackと共用するAppKit入力の仲介を `PeerTextInput` として切り出した。[ChordMapの実装](../../apps/desktop/src/editors/ChordMapEditor.cpp) · [共用入力](../../apps/desktop/src/appearance/PeerTextInput.cpp) · [フォーム](../../apps/desktop/src/editors/StyleEditor.cpp)

## 候補と固定素材

先行候補はarm64 `025689af0ee853fb56ae2be5a1d7944a0143411de795872aa318eccfd536f933`。受入候補は `a62cbda1e75a30ce154c782e121b249f68ca545ae17048ac843b1b03ccf5b9cc`、署名ZIPは `e21bbcbe5c5f41559e747273d2ee7710c4d92fd50cc880701062a050494ea1c8`。外部作業ディスクで標準と互換をビルドし、それぞれ160件と159件のCTestが通過した。新規ディレクトリに展開したアドホック署名と固定版Reskiaのハッシュを照合した。[ハッシュ](../../local/juce-retirement-dec01/chordmap-details-candidate.wNo2Me/sha256) · [標準CTest](../../local/juce-retirement-dec01/chordmap-details-candidate.wNo2Me/release-ctest.log) · [互換CTest](../../local/juce-retirement-dec01/chordmap-details-candidate.wNo2Me/compat-ctest.log)

`Path Study.pro` のTreeから `EditMap.cdp` の子文書を開いた。Signpost表はChord Path and Signposts、フォームはChordmapメニューからMap Details、Chord Properties、Connections、Signpostsで比較した。入力一式は試行ごとに複製した。[素材のハッシュ](../../local/juce-retirement-dec01/chordmap-graph-retirement-proof.YPp6IT/materials.sha256) · [試験手順](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/acceptance-full.py)

## 編集と保存

Signpost表のGroup Fを切り替えて保存し、Undo／Redoで入力と変更後を再現した。`<new>` から追加すると3件目を表示し、その後Signpostsページを開いた。Map Detailsの名前欄ではEscで入力を戻し、TabでKey Rootへ移動し、Returnで改名を確定した。Add Cadenceが選択節点の和音をコピーし、Delete Cadenceが有効になった。改名とCadence追加はそれぞれUndo／Redoし、別起動で名前とCadenceを確認した。4種類の保存CDPは先行候補と全バイト一致した。[独立RIFFの照合](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/riff.json) · [Tabの移動先](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/final-details-en2/tab-focus.txt) · [別起動のCadence](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/final-form-reopen/cadence-reopened.ax)

| 編集 | 保存値 |
| --- | --- |
| `1BM` のGroup Fを追加 | `spsh` のグループ値1→33。 |
| `<new>` からSignpostを追加 | グループ指定のない `spst` を追加。 |
| 名前を `EditMap Proof` に変更 | `perh` の名前を変更。参照GUIDと後続の値は保持。 |
| 選択節点からCadenceを追加 | `cade/chrd` を追加し、SubChord表の添字44、45、46、47を使用。 |

## 表示と入力の比較

英語1280 pt・2×でSignpost表の選択と新規行、Map・Connections・Signpostsのラベル、値、操作部を比較した。AXのラベル、値、有効・無効、座標が一致した。入力欄のAX役割は旧 `AXTextArea` からAppKitの `AXTextField` に変わるため、比較時に揃えた。文字の形とラベルの背景境界には画素差がある。[表のAXと画素](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/final-signposts-pixels.txt) · [フォームのAXと画素](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/final-details-pixels.txt)

英語1280 pt・1×と日本語900 pt・1×／2×で4ページを比較した。日本語の狭幅表示では、フォームの下端から外れたLevels欄をAppKitがAXから外す。760 ptでフォームを縦スクロールすると、上端から外れた2欄をAXから外し、境界にかかる2欄の高さを可視部分の23 ptに制限した。末尾のLevelsは可視範囲で値1を読めた。[英語1×](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/final-en1-pixels.txt) · [日本語1×](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/final-ja1-pixels.txt) · [日本語2×](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/final-ja2-pixels.txt) · [スクロールとAXクリップ](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/final-scroll-pixels.txt)

Paletteページは英語2×で比較し、和声鍵盤、入力値、範囲と操作部のAX 69項目が一致した。[Paletteページの比較](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/final-palette-page-pixels.txt)

診断PNGと同じ初期状態の実画面は、表とフォームの比較範囲で最大RGB差1階調だった。表・文書面・フォーム面は初回失敗時に状態を表示し、倍率変更の失敗時に直前のフレームを保持した。2×に戻した後もページの切替と値の読取りができた。標準の直接描画と互換のJUCE描画はリンク済みシンボルでも確認した。[Signpostの診断](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/diag-path-pixels.txt) · [フォームの診断](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/diag-details-pixels.txt) · [復旧ログ](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/fault-surfaces.txt) · [バイナリ経路](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/binary-routes.txt)

## 音声の回帰

生成済みの `PathProbe.sgp` とDLSを含む `Path Study.pro` にCadenceを追加したCDPを置き、別起動した。0〜18,432 tickの48 kHz・16 bitステレオWAVは576,000フレームで、先行候補と全バイト一致した。短い実機プローブでは48 kHzのCore Audio callbackでDLSの発音とStopを確認し、2回の停止後のピークは0だった。音響録音・聴取と物理ディスプレイ間の倍率変更は最終統合試験に引き継ぐ。[範囲WAV](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/audio-final/report.json) · [Core Audio](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/audio-final/final/core-audio.json)

前段のChordMapで横・縦スクロールと狭幅、Map Detailsへの切替を再試験し、スクロール位置が先行候補と一致した。共用AppKit入力を使うWave TrackのTabとVariation Mode、浮動Wave PropertiesのClock Timeの確定・取消しを再試験し、両SGPが先行候補と全バイト一致した。受入証拠844ファイルと標準候補132ファイルをCT2000X8へ複製し、全ファイルのSHA-256と展開アプリの署名を照合した。[ChordMapのスクロール回帰](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/graph-regression/path-positions.txt) · [Waveの再試験とハッシュ](../../local/juce-retirement-dec01/chordmap-signpost-retirement-proof.Sqh3KU/shared-wave.sha256) · [保管台帳](../../local/external-storage/juce-retirement-chordmap-details-2026-12-02.tsv)

## 次の比較基準

段階3の文書固有面をStyle Designerへ進める。`Style Designer Study.pro` の `Heartland Study.stp` を開き、Patternsの16件とMotifsの4件の行、Chord Rhythm、範囲とEmbellishment、Treeと一覧の選択を照合する。`Bandless Study.stp` を使って空のBandと狭幅を確認する。ChordMapのコンテキストメニューと互換構成は、共通ポップアップと最終退役に引き継ぐ。[Style Designerの先行試験](reconstruction-gui-style-designer-2026-11-12.md) · [Style Bandsの先行退役](macos-juce-retirement-style-bands-2026-11-30.md)

## 2026-12-06の独立Map Detailsの入力

独立文書の7つの選択欄、操作ボタン、フォームのテキスト欄をAppKitの入力とAXに接続した。フォーカス順にはフォームで可視の入力欄を含め、狭い窓では表示領域で欄を切り詰める。英語2×・日本語1×で名前欄からKey RootへのTab、名前のEscとReturn、Cadence追加、Undo／Redoと英語の別起動を確認した。共有方式でも名前とCadenceを再試験した。狭いフォームでは縦矢印で0→16→0 pt、ホイールで73 ptまで進み、Levels欄が見えた。[フォーム入力と別起動](../../local/juce-retirement-dec01/appkit-native-chordmap-details-input-proof.GwG1iJ/) · [狭いフォーム](../../local/juce-retirement-dec01/appkit-native-chordmap-details-input-proof.GwG1iJ/native-narrow-form-en2/form-positions.json)

日英でページ、Paletteと節点、SubChord、SignPostとCadence、Connectionと接続先の一覧を操作した。接続先をEndにした保存CDPは先行と同じ `d160b5d8db0b38062aaf723c73f771a1552922a579b831c0bb64303839178c1e`。別起動、名前変更とCadence追加の保存、一覧の初回障害から復旧した後の保存も照合した。英語で比較したフォームと一覧の17領域は画素が一致し、初回障害を再現した試行で採取した候補一覧の診断PNGは先行の `e6800637952840ea18e8139d1937ff9373806b12e3489ba0dfc3df0870672851` と同じだった。[保存と画素](../../local/juce-retirement-dec01/appkit-native-chordmap-details-input-proof.GwG1iJ/details-comparison.log) · [初回の状態](../../local/juce-retirement-dec01/appkit-native-chordmap-details-input-proof.GwG1iJ/native-initial-en2/initial-status.png) · [診断PNG](../../local/juce-retirement-dec01/appkit-native-chordmap-details-input-proof.GwG1iJ/native-initial-en2/diagnostic.png)

署名・展開済みarm64実行ファイルは `56351061ee84419fba6a852893e8b66be782b3f353e1967f908baad39d566326`、ZIPは `5987d50fcd24a1fc380645b557ed3f0d6776e0b895006dda975bcb83088447d3`。標準160件、比較159件のCTestが通過した。描画専用143オブジェクトのJUCEヘッダー参照とアプリ側74オブジェクトの旧描画への直接参照は各0件だった。リンクには `juce_graphics` 18入力、`juce_gui_basics` 5入力が残る。48 kHzのCore Audio callbackでDLS再演奏と停止後のピーク0を確認し、576,000フレームの範囲WAVは先行と全バイト一致した。CT2000X8で候補268ファイルと検証資料1,044ファイルのハッシュ、署名を照合した。和声鍵盤と独立文書の埋め込みpeerを引き継ぐ。[候補と監査](../../local/juce-retirement-dec01/appkit-native-chordmap-details-input-signed.BAbpSe/) · [音声](../../local/juce-retirement-dec01/appkit-native-chordmap-details-input-proof.GwG1iJ/audio-final/report.json) · [保管台帳](../../local/external-storage/juce-retirement-native-chordmap-details-input-2026-12-06.tsv)
