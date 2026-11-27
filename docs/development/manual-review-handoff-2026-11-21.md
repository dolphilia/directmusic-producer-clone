# macOS版 DirectMusic Producerの手動確認と修正の引継ぎ

Windows追加調査 `9ceedcdd` の計画はWGUI-17-01で統合受入済み。ここからは実際に操作して気づいた点を記録し、再現できたものから一件ずつ修正する。[統合受入記録](wgui-17-01-2026-11-21.md)

## 次に使うビルド

**通常モードのPatternでCC行の高さを変更できるmacOS arm64 Release**。[Pattern CC Height Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-cc-height/Pattern CC Height Review.app>)

- 確認用アプリの実行ファイルのSHA-256は `9781bb95cced2c75918d8257adda4c6fd1f080b10b7349f6c76f7e05a508e95f`。
- 調査用 `Track Survey` の作業コピーにPBendとExpressionを追加し、PatternとCC行を展開した。各CC行の下端を上下にドラッグできる。[確認素材](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-cc-height/live/Producer Research/Producer Research.pro>) · [確認画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-cc-height/live/ready.png)

```sh
review_dir='/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-cc-height'
"$review_dir/Pattern CC Height Review.app/Contents/MacOS/DirectMusic Producer" \
  --ui-settings "$review_dir/live/View.settings" \
  --open "$review_dir/live/Producer Research/Producer Research.pro"
```

## PatternのCC行の高さ調整

通常モードで展開したPatternのCC行に、Sequenceと同じ上下リサイズカーソルとドラッグ操作を追加した。下端をつかんだ行だけが伸縮し、後続の行が追従する。高さはPatternの表示とコントローラーごとの設定に保存し、既存の設定では82 ptを初期値とする。

時間領域からPBendを82 → 126 pt、名前欄側からExpressionを82 → 54 ptに調整した。境界のカーソル、最小22 pt、CCの折りたたみからの復元と別プロセスでの復元を確認した。54 ptのExpression行に描いたカーブは開始97、終了31で保存され、既存のカーブ2本も残った。高さだけを変更した段階ではSGPのバイト列は一致した。Release CTestは158件成功した。[操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-cc-height/verification.log) · [ドラッグ中の画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-cc-height/verification/during.png) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-cc-height/ctest.log)

## Patternの楽器欄と縦ズーム

この項の検証に使った `Pattern Header Review.app` の実行ファイルのSHA-256は `e8a14970c1961fc05e2121578dff6a515aa5959692fc0b1994da1ecce8c70370`。[Pattern Header Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-piano-header/Pattern Header Review.app>) · [調査用Project](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-piano-header/live-survey/Producer Research/Producer Research.pro>) · [確認画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-piano-header/live-survey/ready.png)

添付したSequenceとCrossOverの画面を参照し、展開したPatternにSequenceと同じ楽器名ボタンと鍵盤アイコンを配置した。有効なBandのInstrumentがある場合は楽器名ボタンから音色を変更でき、未割り当ての場合は鍵盤アイコンから `Insert New Instrument` を使える。16 pt四方の縦ズームボタンと、幅16 ptのクラシックなピッチ用スクロールバーを同じ列に揃えた。通常の楽器の鍵盤にはオクターブを表示する。Variationの32ボタンは2段に配置する。

確認用SegmentでPatternのPChannel 1とSequenceのPChannel 3のボタンの座標を照合した。未割り当てから `Piano 1` の追加、カーソルを先のBandへ移したときの `Overdrive Gt.`、`Piano 2` への変更とUndoを確認した。スクロールの下矢印、ズーム上限の無効状態と縮小も操作した。Release CTestは158件成功した。[見出しの画面比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-piano-header/header-comparison.png) · [操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-piano-header/final-verification.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-piano-header/ctest.log)

## Patternの高さとVar Switch Pointの罫線

この項の検証に使った `Pattern Roll Height Review.app` の実行ファイルのSHA-256は `98a5aba37c7ee242d16a2bbcddb0b51c7a7e38724b88235263b7e25671c84e1c`。[Pattern Roll Height Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-roll-height/Pattern Roll Height Review.app>) · [確認素材](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-roll-height/live/Producer Research/Producer Research.pro>) · [確認画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-roll-height/live/ready.png)

添付のCrossOver画面を参照し、展開したPatternのピアノロール下端に、時間領域を横切る2 ptの黒線を追加した。名前欄のVar Switch PointとCCの間は黒線を外し、時間領域では2 ptの線を維持した。ピアノロールの下端を上下にドラッグすると、鍵盤とロールの高さがその場で変わる。高さはPatternの表示ごとにmacOSの表示設定へ保存する。

macOS arm64 Releaseで時間領域と鍵盤側のカーソル切り替えを確認し、高さを170 → 228 → 139 ptに調整した。折りたたみからの再展開と別プロセスで高さが復元した。二つのPatternを展開した素材では各高さを個別に変更できた。罫線を画素で確認し、Sequenceの区切りの高さ調整も再試験した。高さの変更前後で確認素材のSGPはバイト一致し、Release CTestは157件成功した。[画面比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-roll-height/border-comparison.png) · [画素の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-roll-height/pixels.log) · [操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-roll-height/verification.log) · [二つのPattern](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-roll-height/multiple.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/pattern-roll-height/ctest.log)

## SequenceのCC行の高さ調整

この項の検証に使った `CC Height Review.app` の実行ファイルのSHA-256は `90e0aae607d548be1220076546868bc4ff0e31f72b82c99fb0a2ccc4136b3c3a`。確認素材ではPBendとExpressionのCC行を展開した。[CC Height Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cc-height/CC Height Review.app>) · [確認素材](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cc-height/live/project/CC Height.pro>) · [確認画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cc-height/live/ready.png)

通常モードで、展開したCC行の下端に上下リサイズカーソルを設定した。ドラッグ中に対象のCC行のみが伸縮し、後続の行が追従する。行の高さはPart内のコントローラーごとに表示設定へ保存する。設定がない場合はSGP内の行高を使い、行高がなければ従来の82 ptを使う。[原版ファイルに保存された行高の測定](../../legacy/windows/docs/analysis/original-gui/seg-08-cc-drag-selection-height.md#保存値の高さだけを変えた対照)

macOS arm64 Releaseで、時間領域からPBendを82 → 126 pt、見出し側からExpressionを82 → 52 ptに調整した。連続するCC間の境界、最後のCC行の下端、カーソルの切り替え、最小22 pt、CCとSequenceの折りたたみと再展開、別プロセスでの復元を確認した。ピアノロールの仕切りも別に操作できた。ProjectとSGPは確認前後でバイト一致し、Release CTestは157件成功した。[操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cc-height/verification.log) · [ドラッグ中の画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cc-height/verification/during-bend-resize.png) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cc-height/ctest.log)

## Sequenceトラックの高さ調整

この項の検証に使った `Sequence Height Review.app` の実行ファイルのSHA-256は `bb6a988c5fb12afd2b6fa11beb0d4dc52e484e618a2040893fde8013c34f80d6`。[Sequence Height Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-track-height/Sequence Height Review.app>) · [確認素材](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-track-height/live/project/Sequence Height.pro>) · [確認画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-track-height/live/ready.png)

展開したSequenceとそのCC行の境界に、上下方向のリサイズカーソルとドラッグ操作を追加した。高さはPartごとの表示設定に保存する。鍵盤とピアノロールの領域が伸縮し、CC行の高さと音高のズームは維持する。

通常モードのmacOS arm64 Releaseで、境界の内外でカーソルが切り替わることを確認した。上段を61 pt広げ、鍵盤側から下段を39 pt縮めた。ドラッグ中に境界が追従し、別のPartの高さは変わらなかった。CCの展開前後、最小の48 pt、Sequenceの折りたたみと再展開、別プロセスでの復元を確認した。ProjectとSGPは元のバイト列と一致した。Release CTestは157件成功した。[カーソルの照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-track-height/hover.log) · [操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-track-height/verification.log) · [ドラッグ中の画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-track-height/verification/during-first-resize.png) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-track-height/ctest.log)

## Sequenceの音色ボタンの有効状態

この項の検証に使った `Sequence Instrument Review.app` の実行ファイルのSHA-256は `0d930517bfe5134f68fc83fc2feb9989e639ff67621504c342e49f5d1e3c588c`。確認素材ではPChannel 1の `Piano 1` とPChannel 2の `No Instrument` を表示した。[Sequence Instrument Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-instrument-state/Sequence Instrument Review.app>) · [確認素材](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-instrument-state/live/project/Instrument State.pro>) · [確認画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-instrument-state/live/ready.png)

原版資料で、最初のBandより手前では楽器欄が薄い表示になり、Bandの位置で `Piano 1` に切り替わることを照合した。通常モードでは、現在位置までに対象PChannelに適用される有効なInstrumentがあれば音色名を表示し、ボタンを有効にする。未割り当ての場合は `No Instrument` をグレー表示して無効にする。右の鍵盤アイコンからは `Insert New Instrument` を使える。[原版のBand前後の記録](../../legacy/windows/docs/analysis/original-gui/seg-09-band-editor.md#イベント選択時刻と親からの入口) · [原版の楽器メニュー](../../legacy/windows/docs/analysis/original-gui/seg-06-sequence-parts.md#楽器メニューから-band0-へ)

Release GUIで最初のBandより手前、Instrumentが無効なBand、PChannel 1の `Piano 1`、PChannel 2の `Organ 1` を順に照合し、カーソルを戻すとボタンが無効になることを確認した。右の鍵盤アイコンからInstrumentを有効にし、Undoで無効に戻ることとSGPのバイト一致も確認した。Release CTestは157件成功した。[操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-instrument-state/after.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-instrument-state/ctest.log)

## Verticalの見出し上の選択ボタン

この項の検証に使った `Vertical Selector Review.app` の実行ファイルのSHA-256は `c68de4445b24c59a9e97d53a3615c6e29b17df0f9ac8e48738b43feb7c8a4455`。確認素材では第1小節で停止し、Sequenceトラックの選択帯を表示した。[Vertical Selector Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-selector-strips/Vertical Selector Review.app>) · [確認素材](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-selector-strips/live/Vertical Playback/Vertical Playback.pro>) · [見出しの確認画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-selector-strips/live/header.png)

ルーラーとトラックの選択ボタンを、各列の見出しの上に6 ptの帯として置いた。ルーラー見出しとトラック名は各列の左から4 ptに揃えた。900 ptで帯を使うルーラー全範囲の選択と解除、複数トラックのドラッグ選択と解除、文字欄からのPart切り替え、横スクロール時の見出しと列の同期を確認した。1280 ptで列幅調整とノート・CC・Band・Wave・Triggerの統合編集を再試験した。Release CTestは157件成功した。[画素の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-selector-strips/pixels.log) · [統合操作](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-selector-strips/integration.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-selector-strips/ctest.log)

## Verticalの上端ヘッダー

この項の検証に使った `Vertical Header Review.app` の実行ファイルのSHA-256は `1b01d2a5bbc0ed27b1995f0c5479b88ef597b1b5616db0414623c3b18aca30ab`。[Vertical Header Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-top-headers/Vertical Header Review.app>)

ルーラーとトラックの見出しを上端の21 ptに移した。時間グリッド、ループ表示、ピアノ鍵盤、右の時間スクロールバーを21 pt下げた。900 ptでルーラーの表示切り替えと全範囲選択、複数トラックの選択、鍵盤試聴、横スクロール時の見出しと列の同期を確認した。1280 ptの統合Projectで列幅の変更、ノート・CC・Band・Wave・Triggerの編集、横型でのUndo／Redoと保存値の一致を確認した。Release CTestは157件成功した。[配置と選択の画素照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-top-headers/pixels.log) · [統合操作](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-top-headers/integration.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-top-headers/ctest.log)

## Verticalの下部スクロールバー

この項の検証に使った `Vertical Scrollbar Review.app` の実行ファイルのSHA-256は `f9177242cf77082dfcdfb284c9b9269b1fcf73c1782c7576e0f7d6262bea7538`。[Vertical Scrollbar Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-scrollbar/Vertical Scrollbar Review.app>)

下部の横スクロールバーをルーラーの下まで延ばし、左矢印をSegmentウィンドウの内側の左端に揃えた。900 ptで左右の矢印とつまみを操作し、トラック列が移動したこと、ルーラーの画素と時間軸の表示開始位置が操作前後で一致したことを確認した。Release CTestは157件成功した。[操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-scrollbar/narrow.log) · [画素の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-scrollbar/pixels.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-scrollbar/ctest.log)

## Verticalの鍵盤

この項の検証に使った `Vertical Keyboard Review.app` の実行ファイルのSHA-256は `faf86446a065628bc818a3a378d260532c4cbdb8c452d9d98d11184e41db05ae`。[Vertical Keyboard Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-piano-keyboard/Vertical Keyboard Review.app>)

白鍵が黒鍵の下へ広がる形にし、E–FとB–Cの境界をロールの音高列に揃えた。1280 ptの確認素材の両Partでは、C4からB4までの白鍵幅を17〜18 ptと確認した。C♯4本体とその下の左右をクリックして試聴し、続けて挿入したノートはMIDI 61／60／62だった。900 ptでも表示範囲の左右が黒鍵で切れる条件で、黒鍵本体とその下の左右を照合した。各試聴でCore Audio callbackに非ゼロ出力があった。Release CTestは157件成功した。[画素の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-piano-keyboard/pixels.log) · [通常幅での操作](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-piano-keyboard/after.log) · [端が切れる場合の操作](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-piano-keyboard/edge.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-piano-keyboard/ctest.log)

## Verticalのピアノロール背景

この項の検証に使った `Vertical Piano Roll Review.app` の実行ファイルのSHA-256は `b82a9b03417932a4fd87618a2ee0a423b62965f32877ccf41cd37e2ade8f35d3`。[Vertical Piano Roll Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-piano-roll-focus/Vertical Piano Roll Review.app>)

横型と同じPartのアクティブ判定を使う。白鍵に対応する帯はアクティブ時に左の淡黄色から右の白へ変化し、非アクティブ時は白で表示される。1280 ptでPChannel 1と2をロールとヘッダーから切り替え、Expression列やTempoへ移ったときの表示を画素で照合した。黒鍵に対応する帯、鍵盤、横型Timelineの比較領域は修正前と一致した。Release CTestは157件成功した。[画素の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-piano-roll-focus/pixels.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-piano-roll-focus/ctest.log)

## Verticalのルーラー背景

この項の検証に使った `Vertical Ruler Review.app` の実行ファイルのSHA-256は `555767465932c592b90e77654b40ac1e659163ae5d7996867a032ca275825c3b`。[Vertical Ruler Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-ruler-gradient/Vertical Ruler Review.app>)

Verticalのルーラーも左から右へグラデーションを描く。通常時のグレー、アクティブ時の淡い黄色、範囲選択の黒を画素で確認した。横型のルーラーを含む表示とVerticalのトラック部を比較し、画素が一致した。Release CTestは157件成功した。[画素の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-ruler-gradient/pixels.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-ruler-gradient/ctest.log)

## Verticalのトラック背景

この項の検証に使った `Vertical Gradients Review.app` の実行ファイルのSHA-256は `69233723ca3fc7e0e4f889b10482ace9e476723b8c31375b0a58935042e793f8`。[Vertical Gradients Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-track-gradients/Vertical Gradients Review.app>)

Verticalでは各列の左端から右端へグレーまたは淡い黄色から白へ変化する。1280 ptの画面でTempo、Time Sig、Expression、Bandsの左右を画素で確認した。Tempoを選択し、92 ptから128 ptに広げても同じ配色が列幅全体にかかった。横型のトラック表示と縦型のピアノロール・鍵盤は、比較した領域が修正前と画素単位で一致した。Release CTestは157件成功した。[画素の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-track-gradients/pixels.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-track-gradients/ctest.log)

## Verticalの再生方式

VSEG-08のmacOS arm64 Releaseを確認用に複製して再署名した `Vertical Segment Review.app` の実行ファイルのSHA-256は `3e833365b42b43b29bf20ea306e75d356083170ba6c43abd506fe43fcff2d893`。[Vertical Segment Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-segment/Vertical Segment Review.app>) · [VSEG-08の実施記録](macos-vertical-segment-08-2026-11-24.md)

`Vertical Playback` ではTransportの先頭再生ボタンと、Standard Toolbarの `Keyboard Follow`／`Page Turn` で両方式を比較できる。同じ演奏中に両方式を切り替え、ページが送られたこと、停止後にCore Audio callbackの出力peakが0になったことを確認した。WaveとSegment Triggerを含む追加の確認には `Vertical Integration` の作業コピーを使える。[操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-segment/verification.log) · [Vertical Integration.pro](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/vertical-segment/Vertical Integration/Vertical Integration.pro>)

## 未保存時の終了確認

この項で使った `Save Dialog Review.app` の実行ファイルのSHA-256は `24378cd45e4b5640aa36ea5495a9ce8bff0395b7dd5c495d9e3ee3d0054508ac`。Snap Notesにノートを追加して終了すると確認を再現できる。[Save Dialog Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/unsaved-exit-dialog/Save Dialog Review.app>) · [Snap Study.pro](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/unsaved-exit-dialog/review/Snap Study/Snap Study.pro>)

原版の添付画像とプロジェクト閉鎖の記録を照合した。未保存のファイルを個別に保存できるプロジェクトでは、終了時にもファイル名を示す5ボタンの確認を表示する。青いタイトルバーと立体枠、警告アイコン、Yes の既定フォーカスを採用した。1行の文言では添付画像と同じ466 × 115 ptで表示し、長い文言は折り返す。新規ファイルなどプロジェクト全体をまとめて保存する必要があるときは、同じ外観の3ボタンの確認でプロジェクトを対象にする。[原版の閉鎖確認](../../legacy/windows/docs/analysis/original-gui/seg-13-save-as-close.md#4-close-project-の確認と選択結果) · [原版と修正前後の比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/unsaved-exit-dialog/comparison.png)

1件と2件の未保存ファイルを使い、各ボタン、Return、Escape、右上の閉じるボタンを確認した。Yes の後で次の確認をキャンセルした場合は保存済みのファイルだけに変更が反映され、No All では2ファイルとも元のバイト列を保持した。Close Project の No All ではアプリを開いたままプロジェクトを閉じた。新規ファイルがある場合のプロジェクト単位の保存と、書き込み失敗後の再試行も確認した。Release CTestは157件成功した。[1件目の検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/unsaved-exit-dialog/release-single.log) · [2件目での取消し](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/unsaved-exit-dialog/release-yes-cancel.log) · [書き込み失敗と再試行](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/unsaved-exit-dialog/release-save-error.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/unsaved-exit-dialog/ctest.log)

## Sequenceの左右キーと挿入位置

この項の検証に使った `Sequence Cursor Review.app` の実行ファイルのSHA-256は `abdbcb7b00edd7119b5decb4c986fa9adb8858589add0821fc9119c02b611dae`。[Sequence Cursor Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cursor-keys/Sequence Cursor Review.app>)

既存資料のNone・Gridの観測に加え、CrossOverの原版5.3.0.900で4方式を同じ空セルから左右に操作した。Noneは1 tick、Gridは1細分、Beatは1拍、Barlineは1小節ずつ進む。赤い位置線が現在の区間の途中にあれば、同じ相対位置に移る。4/4→6/8の境目では、5,984 tickから右を1回押すと、Beatは6,448 tick、Barlineは8,328 tickに進み、左で5,984 tickに戻った。拍や小節の長さが変わる場合は、移動先で同じ割合を取る計算と一致した。[原版のNone・Grid調査](../../legacy/windows/docs/analysis/original-gui/seg-05-edit-position-insert.md#左右上下キー) · [CrossOverの4方式](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cursor-keys/crossover/results.log) · [拍子境界での観測](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cursor-keys/crossover/mixed-results.log)

macOSではピアノロールにフォーカスしたときの左右キーに、この移動を反映した。4/4の5,693 tickから右で5,694／5,885／6,461／8,765 tick、左で元の位置へ戻ることを4方式で確認した。移動後の赤い線と半透明の矩形を画素で照合し、Beatで右へ移動した後のInsertは開始6,144 tick・長さ767 tickを保存した。4/4→6/8では拍・小節の境界ちょうどからの往復も確認した。1拍を均等に割り切れない5細分の例では、6,336 tickから左で原版が6,260 tick、macOSが6,259 tickになった。macOSは格子描画とノート挿入に使う細分の境界を用いる。Release CTestは157件成功した。[画面比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cursor-keys/comparison.png) · [位置・画素・挿入後の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cursor-keys/verification.log) · [原版のGridの保存値](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cursor-keys/crossover/grid-ticks.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-cursor-keys/ctest.log)

## SequenceのSnapとノート挿入プレビュー

この項の検証に使った `Sequence Snap Review.app` の実行ファイルのSHA-256は `a4bf234a648d550cbd00117e60cb2d1e40510acb714916e92e33e2069b2aac53`。[Sequence Snap Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-snap-preview/Sequence Snap Review.app>) · [検証用Project](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-snap-preview/after/Snap Study/Snap Study.pro>)

添付画像と原版のSGP保存調査を照合した。停止中の半透明の矩形とノート挿入は、選択中のSequenceトラックの拍子マップから同じ開始と長さを求める。Noneは赤い位置線の直後に半グリッド分を描く。Grid、Beat、Barlineはカーソルを含む細分、拍、小節の先頭から描き、ノートは区間の長さより1 tick短く保存する。Snapをツールバーで確定した後もピアノロールに矩形を表示する。[原版の開始・長さとスクリーンショット](../../legacy/windows/docs/analysis/original-gui/seg-07-note-snap-viewport.md#4方式で同じ位置に-insert)

1100 pt幅の4/4で同じ5,693 tickをクリックし、None、Grid、Beat、Barlineのノートをそれぞれ5,693／96、5,568／191、5,376／767、3,072／3,071 tickの開始／長さで保存した。矩形の画素範囲と赤い位置線、ツールバーからの切り替え、Option＋Return、空セルのダブルクリック、Undoを確認した。別素材の6/8・5細分と、続く3/4でも、4方式の保存値を照合した。Release CTestは157件成功した。[修正前後の画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-snap-preview/comparison.png) · [画素と保存値の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-snap-preview/verification.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-snap-preview/ctest.log)

## ステータスバーの高さと文字

この項の検証に使った `Compact Status Review.app` の実行ファイルのSHA-256は `1669e6881d28f6eaedca3ec67a968db82ef318ca85c068bf41ceaf40e99151ab`。[Compact Status Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/compact-status-bar/Compact Status Review.app>) · [検証用Segment](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/compact-status-bar/after/Caption Extras/Caption Fill.sgp>)

添付の原版画面に合わせ、文字を15 ptから11 ptに、バー全体を26 ptから21 ptに縮めた。右側の欄は17 pt高の凹型の枠に揃え、欄の間に2 ptの余白を設けた。1000 pt幅のSegmentで編集位置を動かしたときの時刻、324 pt幅でのOffset、Waveでのズーム・形式とサンプル時刻を確認した。下辺に固定したStandard ToolbarはStatus Barを隠すと21 pt下がり、再表示で元の位置へ戻った。Release CTestは157件成功した。[修正前後の比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/compact-status-bar/comparison.png) · [検証結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/compact-status-bar/verification.log) · [最小幅](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/compact-status-bar/after-narrow/initial.png) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/compact-status-bar/ctest.log)

## ツールバーのアイコンボタンの枠

この項の検証に使った `Square Toolbar Review.app` の実行ファイルのSHA-256は `3e1a050c99ac383aa934f22da909bb170ae5ec17dce3d1dba135f67694b4ebf5`。[Square Toolbar Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-square-buttons/Square Toolbar Review.app>) · [検証用Segment](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-square-buttons/after/Caption Extras/Caption Fill.sgp>)

CrossOver、UTM、macOSの添付画面を照合した。アイコンボタンのホバー、押下、トグルの枠に、既存の操作領域に収まる正方形を使う。Standard Toolbarの枠は20×24 ptから20×20 ptになった。900 pt幅でStandard、Transport Options、Output Status、Wave/MIDI Export、DLS Conditionsの枠を計測し、各ボタンの位置とクリック領域を照合した。Standard Toolbarを浮動化してホバーと押下を確認し、タイトルバーのダブルクリックで再固定した。枠より上にあるクリック領域からもNew Filesを開ける。Release CTestは157件成功した。[画面比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-square-buttons/comparison.png) · [枠の計測](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-square-buttons/geometry.log) · [浮動表示](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-square-buttons/after/float-hover.png) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-square-buttons/ctest.log)

## Segmentの横スクロール時のラベル

この項の検証に使った `Segment Caption Review.app` の実行ファイルのSHA-256は `2eb984258b8c8c6284a6bbc2381c435ec8aab5ea2643d009824c9f8c2574ef14`。[Segment Caption Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/Segment Caption Review.app>) · [検証用Segment](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/strip-caption-scroll/macos/groove-fill/Caption Extras/Caption Fill.sgp>)

CrossOverとUTMの原版で拍線・小節線への追従、実ラベルの末尾、次イベントとの境界を調べた。macOSでは該当する罫線に薄いラベルを描き、次イベントの手前でクリップする。Release CTestは157件成功した。[原版の観測とmacOSの確認記録](segment-scroll-captions-2026-11-23.md)

## Sequenceの見出し上端

この項の検証に使った `Sequence Header Review.app` の実行ファイルのSHA-256は `36090fdd649567b697874c5fcb2bce4c111157745e8908c17c500be0a595aff1`。[Sequence Header Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-header-zoom-inset/Sequence Header Review.app>) · [検証用Project](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-header-zoom-inset/after/work/Producer Research.pro>)

展開時の見出しを16 ptから17 ptに広げ、拡大ボタンの上端を黒い罫線の下へ1 ptずらした。Track Surveyで罫線がボタンの上を通ること、縦ズームとスクロールボタンの辺が揃うこと、見出しのダブルクリックによる開閉を確認した。CTestは157件成功。[画面比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-header-zoom-inset/header-comparison.png) · [操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-header-zoom-inset/after/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-header-zoom-inset/ctest.log)

## Segmentのズームボタン

この項の検証に使った `Segment Zoom Review.app` の実行ファイルのSHA-256は `afe741754c214e0205e28f667bd1fa4a91f8d9ca7c08cbd41229e74ecba75646`。[Segment Zoom Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-zoom-scrollbar-style/Segment Zoom Review.app>)

Sequenceの縦ズーム2個とSegment右下の横ズーム2個に、クラシックなスクロールボタンと同じグラデーション、縁、押し込み表示を適用した。Track SurveyでSequence側の16 pt四方と右下の17 pt四方の各境界、通常・ホバー・押下時の縁、拡大・縮小と縦ズーム上限の無効表示を確認した。CTestは157件成功。[Sequenceの比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-zoom-scrollbar-style/sequence-comparison.png) · [Segment右下の比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-zoom-scrollbar-style/segment-corner-comparison.png) · [操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-zoom-scrollbar-style/after/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-zoom-scrollbar-style/ctest.log)

## エディター・PropertiesのSVGアイコンとLoopタブ

この項の検証に使った `Editor SVG Review.app` の実行ファイルのSHA-256は `17c47f84fb7a0168c79b1d615c30a1a12ce98bc308c640465de4a25ace77351b`。[Editor SVG Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/editor-svg-icons/Editor SVG Review.app>)

固定の絵柄55点とカスタムカーソル7点を追加した。SegmentのCompose Chords、ルーラー、鍵盤、ズームとトラック開閉、子ウィンドウの操作、ChordMapのSignpost、Waveのロック、Propertiesの試聴と反転、メニューとダイアログの絵柄を含む。バンドル内の全SVGと編集元の一致、追加分の描画とカーソル生成を確認した。CTestは157件成功。[編集手順](../../apps/desktop/assets/icons/README.md) · [コントロールの一覧](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/editor-svg-icons/icons.png) · [描画の確認](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/editor-svg-icons/icon-smoke.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/editor-svg-icons/ctest.log)

旧版と新版のTrack SurveyをRetina表示で比較し、子ウィンドウの復元・最大化・最小化、ChordMapとWaveをProject Treeから開く操作を照合した。[絵柄の比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/editor-svg-icons/details-before-after.png) · [画面操作の記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/editor-svg-icons/gui.log)

Segment Propertiesでは、Sequenceのノート選択以外でもLoopへの切り替え前後にウィンドウの左上を保つ。保存済みのLoop用寸法がある場合と初回表示、タイトルバーで移動した後の往復を確認した。Sequence Propertiesでもクリックと矢印キーによる切り替えを再確認した。[保存済み寸法での確認](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/editor-svg-icons/saved/results.log) · [初回表示での確認](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/editor-svg-icons/clean/results.log) · [Sequence Propertiesの確認](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/editor-svg-icons/sequence/results.log)

## ツールバーとProject TreeのSVGアイコン

この項の検証に使った `SVG Icons Review.app` の実行ファイルのSHA-256は `3af58b43b76d703024390c1c05499aa03589c5861430640e4405e9bdd2aa2da8`。[SVG Icons Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/ui-svg-icons/SVG Icons Review.app>)

ツールバー33点とProject Tree 19点を個別のSVGに切り出した。アプリはバンドル内のSVGを読み込む。Project Treeの参照バッジとオブジェクトフォルダーの展開状態もSVGで描く。[編集手順](../../apps/desktop/assets/icons/README.md)

旧描画とSVGを通常・無効・展開など138通りで比較した。実機のRetina表示でもツールバーとProject Treeを照合した。文字や線の縁にアンチエイリアスの差がある。CTestは157件成功。[ツールバーの比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/ui-svg-icons/toolbars-before-after.png) · [Project Treeの比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/ui-svg-icons/tree-before-after.png) · [展開したフォルダーと参照バッジの比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/ui-svg-icons/object-folders-before-after.png) · [描画の比較結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/ui-svg-icons/compare.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/ui-svg-icons/ctest.log)

## Project Treeの移動・複製・クリップボード

この項の検証に使った `Project Tree Transfer Review.app` の実行ファイルのSHA-256は `64010d0d18b47cad9c6ad498e57049a0a45f4e80ff037560be24cb63f55904b4`。検証用ProjectのDrop BとDrop Cに移動・複製した文書が入っている。[Project Tree Transfer Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-transfers/Project Tree Transfer Review.app>) · [検証用Project](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-transfers/final/work/Producer Research.pro>)

ファイルやフォルダーをプロジェクト行またはフォルダー行へドラッグすると移動する。Optionを押してドロップすると複製になり、移動先の行に＋を表示する。ツリービューにフォーカスがあるときは、EditのCut・Copy・Pasteと⌘X・⌘C・⌘Vがツリーの選択に対して働く。Cutした元の項目はPasteが成功した時点で移動する。複製先で名前が重なる場合は連番を付ける。

移動では文書のIDを保ち、複製した文書には新しいIDを割り当てる。同時に複製したフォルダー内の文書同士は複製先を参照し、外部の参照は元のファイルを指す。固定時・浮動時の操作、フォルダーを自身の子へ移動できないこと、保存後に別プロセスで実ファイルとProject索引が一致することを確認した。CTestは157件成功。[操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-transfers/final/results.log) · [Optionドラッグ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-transfers/final/02-option-copy.png) · [保存後の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-transfers/final/reopened.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-transfers/ctest.log)

## Waveトラックの開閉ボタン

この項の検証に使った `Wave Track Disclosure Review.app` の実行ファイルのSHA-256は `2978a2839f700b8b19f6092a07c8ea50a37ef0d16362cfdb7a2ebea0b09eca34`。[Wave Track Disclosure Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/wave-track-disclosure-alignment/Wave Track Disclosure Review.app>)

Waveの開閉ボタンはPattern・Sequenceより右に5 ptずれていた。3種類のボタンの横位置に同じ計算を使い、Waveを展開したときは同じ行のVariationボタンが重ならないように配置する。Track Surveyで拡大・縮小、横スクロール、Waveの開閉後も横位置が一致することを確認した。CTestは157件成功。[修正前](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/wave-track-disclosure-alignment/before/01-default.png) · [修正後](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/wave-track-disclosure-alignment/verified/01-default.png) · [操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/wave-track-disclosure-alignment/verified/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/wave-track-disclosure-alignment/ctest.log)

## Sequence PropertiesのLoop切り替え

この項の検証に使った `Sequence Loop Properties Review.app` の実行ファイルのSHA-256は `f65cbc5bb8a95a609f5101d1aaed637b555c7b88af605996411d5f30fa71d0ad`。[Sequence Loop Properties Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-loop-properties-position/Sequence Loop Properties Review.app>)

Loopを開くと以前記憶したLoop用の位置へ移っていた。Sequence Properties内のタブ切り替えでは現在の左上の座標を使い、Loop用と他のタブ用の寸法はそれぞれ復元する。保存済みのLoop寸法がある場合と初回表示で、クリックと矢印キーによる切り替え、タイトルバーで移動したあとの往復、Loop欄の表示を確認した。Script Routineへ切り替えるときも従来どおり左上の位置を保持した。CTestは157件成功。[修正前の再現](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-loop-properties-position/before/reproduction.log) · [保存済み寸法での確認](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-loop-properties-position/verified/results.log) · [初回表示での確認](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-loop-properties-position/clean/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-loop-properties-position/ctest.log)

## Sequenceのノート高

この項の検証に使った `Sequence Note Height Review.app` の実行ファイルのSHA-256は `2e317ff0c699528d64b2172bac16f86092352e2899adecac952386d270ee6c55`。[Sequence Note Height Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-max-velocity-height/Sequence Note Height Review.app>)

展開したSequenceのノート高に、鍵盤の行高より1 pt低い上限を設けた。ベロシティ127のノートでは、通常表示で11→10 pt、縦ズーム後に12→11 ptとなり、下端は同じ位置だった。選択時も1 pt低く、ベロシティ64と1のノート高とSGPの内容は一致した。CTestは157件成功。[画面の比較結果](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-max-velocity-height/gui.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-max-velocity-height/ctest.log)

## Segmentのイベント移動と交換

この項の検証に使った `Timed Track Drag Review.app` の実行ファイルのSHA-256は `d414ec21f8e6cd4c95153d59a6e9fa079201281144e5c28f25d170be6f1b4d1b`。[Timed Track Drag Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/timed-track-event-drags/Timed Track Drag Review.app>) · [作業コピーのProject](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/timed-track-event-drags/exchange/work/Producer Research.pro>)

イベントの上に開いた手、ドラッグ中に掴んだ手、Optionを押すとコピー用カーソルを表示する。移動先の罫線にラベルやマーカーを描き、移動先に要素があれば、元の位置にも交換後のラベルやマーカーを描く。放した時点で同じトラック内の移動や交換を確定する。Optionドラッグのコピーは空いている位置で確定する。

| トラック | 移動先 |
| --- | --- |
| Tempo、Chord、Bands、Lyric | 小節線・拍線 |
| TimeSig、SignPost、Groove、Style | 小節線 |
| Marker | 小節線・拍線・細分線 |
| Segment Trigger、Script | 拍単位。発音や配信時刻のオフセットを保持 |

Scriptの通常ドラッグを移動に変更した。Track Surveyの作業コピーで全11種類のカーソル、移動・コピー・交換のプレビューと保存時刻を照合した。Markerの拡張バイト、BandとSegment TriggerとScriptの時刻オフセット、Esc、他の行へのドロップ、Undo／Redoを確認した。CTestは157件成功。[移動とコピー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/timed-track-event-drags/verified/results.log) · [交換](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/timed-track-event-drags/exchange/results.log) · [交換中のChord](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/timed-track-event-drags/exchange/chord-forward-drag.png) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/timed-track-event-drags/ctest.log)

Segment TriggerとScriptの複数選択でも、移動が元の範囲と重なる場合に、移動先の要素が空いた元の拍へ移ることを確認した。[複数選択の交換](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/timed-track-event-drags/group/results.log)

## ツールバーとツリービューの移動カーソル

この項の検証に使った `Docking Cursors Review.app` の実行ファイルのSHA-256は `cfdca80dbf0dda7fcdd0005a10aa324def274b928afd358d4b2efc2a9de43f82`。[Docking Cursors Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/docking-hand-cursors/Docking Cursors Review.app>)

ツールバーの余白とツリービューの移動用ハンドルに、ホバー時は開いた手、左ボタンで押さえている間は掴んだ手を表示する。浮動ツールバーと浮動ツリービューのタイトルバーも同じ表示を使う。掴んだ手の画像にはmacOS標準のカーソルを2倍解像度で使った。ツリービューの幅調整には専用のリサイズカーソルを表示する。

調査用Projectで、Standard Toolbar・Transport Controls・ツリービューを浮動化・再ドックし、ドロップとEscで掴んだ手が解除されることを確認した。開いた手と掴んだ手の画像は、macOS標準カーソルの画像と一致した。検証前後でProjectのファイル内容は一致し、CTestは157件成功。[Standard Toolbarとツリービューの検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/docking-hand-cursors/verified/results.log) · [Transport Controlsの検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/docking-hand-cursors/verified/transport.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/docking-hand-cursors/ctest.log)

## ルーラーとトラックの選択カーソル

この項の検証に使った `Track Selector Cursor Review.app` の実行ファイルのSHA-256は `75f7dc888824f6a5f056078fa5909fca657c8e63b7446029249584eb54a96444`。[Track Selector Cursor Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-cursor/Track Selector Cursor Review.app>)

原版の右向き矢印を参考に、共通の選択ボタンのカーソルを32×24 pxで描画し、16×12 ptの表示サイズと先端付近のホットスポットを保った。macOSがルーラーとSequence・Wave・Velocity・Muteの各選択ボタンで使うカーソル画像を採取した。クリックとドラッグでの選択・解除、WaveとMuteを開閉したあとの選択、ルーラーとの範囲選択も確認した。CTestは157件成功。[原版の観測](../../legacy/windows/docs/analysis/original-gui/seg-03-04-rulers-track-selectors.md#左端のトラック選択ボタン) · [修正前のカーソル](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-cursor/before/system-cursor.log) · [修正後のカーソル](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-cursor/verified/system-cursor.log) · [選択操作](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-cursor/verified/selection.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-cursor/ctest.log)

## Project Tree全体の右クリックメニュー

この項の検証に使った `Project Tree Menus Review.app` の実行ファイルのSHA-256は `62288ba061c5f43e6c6770668134a4484b53c95744318e74ffec2bff7356f7df`。[Project Tree Menus Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/Project Tree Menus Review.app>)

CrossOverの原版で、Project・ファイル・論理文書・DLSの子要素・Styleフォルダーの表示を採取した。原版のメニュー定義も照合し、ファイル行が各形式で同じ項目と区切りを使うこと、内部の項目は種類別の操作を持つことを確認した。[原版の操作記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/original/primary.log) · [DLS WaveとStyleの追加観測](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/original/secondary.log) · [ファイル行の原版メニュー定義](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/original/DMUSProd.exe.menus.txt) · [Containerの原版メニュー定義](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/original/ContainerDesigner.ocx.menus.txt)

ツリー内の行を基準にしたクリック座標を画面座標に変換するよう修正した。マウス操作ではクリック位置、Shift+F10とアクセシビリティ操作では選択行を基準にする。浮動ツリーでもポップアップをツリー窓の外まで表示できる。全行とサブメニューに白い背景・1 ptの枠・青いハイライト・17 ptの行高を共用した。[修正前の座標と行高](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/before/survey.log) · [メニューの巡回記録](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/verified/survey.log) · [ファイル行](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/actions/band-file-menu.png) · [浮動ツリー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/actions/floating-anchor.png)

10種類の文書のファイル行に共通のメニューを設け、コピー先の文書には新しいGUIDを割り当てる。フォルダーが変わる場合は相対参照を付け替える。Styleの子フォルダー、DLSの楽器・Region・Wave、内蔵Band・Wave Track・Pattern Track・AudioPath・ToolGraph、Containerのフォルダーと参照項目に、種類に応じた編集やPropertiesへの入口を追加した。DLS構成の入出力・Articulation追加・Waveの削除と置換、StyleへのMIDI直接取り込みと一部の内部クリップボード、未対応形式のRuntime Save Asは無効表示。参照ProjectのSegment行は現在のプレビューへの入口を持つ。

調査用コピーで、BandのコピーとGUID、Waveファイルの改名とProject索引、DLS Region追加、Wave名変更と保存済みのプール参照を照合した。Scriptの内蔵Containerでは、Escで項目を保持し、削除を確定した場合だけ対象項目を外すことを確認した。ドック時と浮動時のマウス操作、Shift+F10、サブメニュー、File Propertiesと論理項目のPropertiesを確認した。CTestは157件成功。[操作検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/actions/results.log) · [DLSとScriptの保存検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/confirmed/checks.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/whole-tree-context-menus/ctest.log)

## Wave・Parameter Control・Muteのトラック選択

この項の検証に使った `Segment Track Selectors Review.app` の実行ファイルのSHA-256は `92b46c048068dd6709142d5b82ffca87f98d89b180d50247ccc76868cd977afa`。[Segment Track Selectors Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-extra-track-selectors/Segment Track Selectors Review.app>)

Windows原版の記録で、Waveの各PartとParameter Controlの各レーン、Muteの左端に選択ボタンを確認した。macOS版は他のトラックと共通の8 ptの選択ボタンを使い、タイトルの左余白と2 ptの縦境界を揃えた。複数のPartやレーンがある場合は、Sequenceと同様に各行にボタンを置き、同じトラック内で選択状態を共有する。[原版のWave Part](../../legacy/windows/docs/analysis/original-gui/figures/wave-65-close-add-part.jpg) · [原版のParameter Control](../../legacy/windows/docs/analysis/original-gui/figures/param-order-11-low-on.jpg) · [原版のMute](../../legacy/windows/docs/analysis/original-gui/figures/evt-59-mute-drag-result.jpg)

1180 ptのReleaseでVelocityのクリック、Wave・Script・Velocity・Muteをまたぐドラッグでの選択と解除、ルーラーと同時選択したときの時間領域の反転を確認した。WaveとMuteの開閉後も選択状態を保持した。Band HostのWave PartとSfxAlarmのParameter Controlで、各行のボタンがトラック単位で連動することを確認した。調査用Projectの作業コピーは検証前後で32ファイルすべて内容が一致し、CTestは157件成功。[修正後のTrack Survey](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-extra-track-selectors/verified/01-track-survey.png) · [ドラッグ中の選択](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-extra-track-selectors/verified/04-drag-select.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-extra-track-selectors/verified/results.log) · [Band Hostの検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-extra-track-selectors/wave/results.log) · [SfxAlarmの検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-extra-track-selectors/verified/echo.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-extra-track-selectors/ctest.log)

## Project Treeのアイコン

この項の検証に使った `Project Tree Icons Review.app` の実行ファイルのSHA-256は `8cc5119a0ad3c7fb1541eb94b34e904b7c0eee7b1c97472644b1119f03e2f8ff`。[Project Tree Icons Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-icons/Project Tree Icons Review.app>)

CrossOverの原版とWindowsでの撮影記録を参照して、Bandは鍵盤と金管、Containerは黄系の箱、ToolGraphは銀色の工具と色付きの端子を描いた。ファイル行と文書行で同じ絵柄を使う。DLSのArticulation・RegionsとContainerのRuntimeフォルダーには紫のフォルダー、Regionには鍵盤を使う。Containerの参照項目にはファイル種別の絵柄に参照印を重ね、内蔵AudioPath、Pattern Track、Wave Trackには既存の対応する絵柄を表示した。[原版のファイル行](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-icons/reference/original-tree-rows.png) · [原版のDLS Region](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-icons/reference/original-regions.png) · [原版のContainer参照](../../legacy/windows/docs/analysis/original-gui/figures/con-44-tree-after-ok.jpg)

macOS Releaseで、調査用Projectの各枝を展開して表示を照合した。検証前後でProjectのファイル内容は一致し、CTestは157件成功。[修正後のツリー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-icons/verified/review-tree.png) · [DLSの子項目](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-icons/verified/dls-children.png) · [Containerの子項目](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-icons/verified/runtime-members.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-icons/verified/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-icons/ctest.log)

## Segmentの位置線の色

この項の検証に使った `Segment Playhead Colour Review.app` の実行ファイルのSHA-256は `7e100fbd2d96640d6575a11e7d12fea7beca9740cc050d0108ae0ed682774a93`。[Segment Playhead Colour Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-playhead-colour/Segment Playhead Colour Review.app>)

CrossOverの原版で停止中の位置線を2箇所へ動かし、同じ座標の背景と線を比較した。背景の赤成分を保ち、緑と青を反転する `背景 XOR #00FFFF` で、各位置の940画素中938画素がRGB各成分±3以内に収まった。白は赤、黒は水色、`#C0C0C0` は `#C03F3F`、淡紫のグリッド線は `#CC3300` 付近だった。再生中はWindows原版の既存撮影で、枠線と白地を通るときの色の変化を確認した。[CrossOverの位置A](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-playhead-colour/reference/edit-a.png) · [位置B](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-playhead-colour/reference/edit-b.png) · [画素比較](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-playhead-colour/reference/results.log) · [Windowsでの再生記録](../../legacy/windows/docs/analysis/original-gui/seg-11-transport-position.md#先頭からの再生テンポ画面の追従)

macOS版では、ルーラーとトラック、展開したPatternなどの子コンポーネントを描画した上に、位置線の1 pt幅だけを変換して重ねる。760 ptのReleaseでは停止中の比較に使った4,904画素すべてがRGB各成分±4以内に収まり、再生中の3箇所でも白地の赤と黒枠の水色を確認した。ヘッダーを広げた内蔵Patternでも比較に使った952画素が同じ許容範囲に収まった。試験前後の作業コピーは同一で、CTestは157件成功。[macOS版の再生中](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-playhead-colour/verified/playing-2.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-playhead-colour/verified/results.log) · [内蔵Pattern](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-playhead-colour/pattern/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-playhead-colour/ctest.log)

## Segmentのトラック名欄の幅調整

この項の検証に使った `Segment Header Resize Review.app` の実行ファイルのSHA-256は `b3c6f7534203dcba812c1496d55e3b3e34c86092d50be74fa302860bc3d22696`。[Segment Header Resize Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-header-resize/Segment Header Resize Review.app>)

CrossOverの原版では、ルーラー左側、TimeSig、展開したSequenceの鍵盤に接する黒線をつかめた。枠の左端は同じ位置に留まり、黒線と時間軸の起点は押下中から一緒に移動した。小節線は96 pt間隔を保った。幅を左端まで詰めるとボタンの一部が隠れ、右端を越えて引くと時間領域が画面外へ出た。[原版のリサイズカーソル](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-header-resize/original/cursor-detail.png) · [原版のルーラーからのドラッグ中](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-header-resize/original/drag-ruler.png) · [TimeSigからのドラッグ中](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-header-resize/original/drag-meter.png) · [鍵盤横からのドラッグ中](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-header-resize/original/drag-keyboard.png)

macOS版では4 ptの黒線を操作範囲とし、表示と入力で同じ幅を使う。左右の操作を続けられるよう、左側は50 pt以上、時間領域は24 pt以上を確保する。760 ptのReleaseでカーソル、押下中の追従、上下・左右にスクロールした状態、リサイズ後のノート選択を確認した。作業コピーの内容は一致し、CTestは157件成功。[macOS版のリサイズカーソル](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-header-resize/verified/cursor-detail.png) · [macOS版のドラッグ中](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-header-resize/verified-final/ruler-during.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-header-resize/verified-final/results.log) · [横スクロールの検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-header-resize/timing/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-header-resize/ctest.log)

## Segmentのトラック内の文字位置

この項の検証に使った `Segment Label Alignment Review.app` の実行ファイルのSHA-256は `d3758e11fc78a1f084e814a2e2509e0d99f023d180690f0087d5f6137d6c339d`。[Segment Label Alignment Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-label-alignment/Segment Label Alignment Review.app>)

CrossOverで採取した原版のDemoMIDIとSegment1の画像を測定した。トラック名とTempo・拍子・コード・Bandの文字画素の重心は、行上端から約7〜8 ptにあった。Sequenceの折りたたみ・展開とCCのラベルも同じ高さにあり、左の淡紫色の帯は約16 ptだった。macOS版ではこの帯を行の文字領域として共用する。[原版のDemoMIDI](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-label-alignment/reference/demomidi.png) · [原版のSequenceとCC](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-label-alignment/reference/segment1-expanded.png) · [原版の測定ログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-label-alignment/reference/results.log)

760 ptのmacOS Releaseで、DemoMIDIの文字が上端から約8〜9 ptに収まり、拍子を選択して白字に反転しても位置が揃うことを確認した。Sequence名は開閉前後で同じ高さになり、CCの折りたたみ・展開も確認した。先頭より前の時刻に保存されたBand1は先頭で一度だけ描画し、横スクロール後は灰色の文脈表示で残る。作業コピーのファイル内容は検証前後で一致し、CTestは157件成功。[macOS版のDemoMIDI](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-label-alignment/timing/collapsed.png) · [展開したSequence](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-label-alignment/verified/sequence-expanded.png) · [展開したCC](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-label-alignment/cc/cc-expanded.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-label-alignment/timing/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-label-alignment/ctest.log)

## Segmentのルーラーとトラックの背景

この項の検証に使った `Segment Backgrounds Review.app` の実行ファイルのSHA-256は `605cfcd31c929973a5370ee550821e3b008e927e5066b91887a6936af85def81`。[Segment Backgrounds Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-backgrounds/Segment Backgrounds Review.app>)

CrossOverの原版の画素をsRGBに変換して測定した。ルーラーと各行の通常背景は `#C0C0C0` から白、アクティブ背景は `#FFFFC0` から白への縦グラデーションだった。時計・音符の左側とトラック名欄では、上部約16 ptが `#E1E1FF` の帯で、その下は時間領域と同じ高さに応じて色が変化する。アクティブなピアノロールでは白鍵に対応する行に淡黄色のグラデーションが出る。黒鍵に対応する行は `#E6E6E6`、白鍵そのものは `#FFFFE8` だった。[原版のルーラー選択](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-backgrounds/original/ruler-active.png) · [原版のSequence選択](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-backgrounds/original/second-sequence-active.png) · [原版のアクティブなピアノロール](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-backgrounds/original/piano-active.png)

760 ptのmacOS Releaseで、ルーラー、TimeSig、展開・折りたたみのSequenceとCCの配色を画面採取で照合した。ルーラーがアクティブな状態で範囲を選択・解除した場合と、左端のボタンから非アクティブなルーラーの範囲だけを選んだ場合の背景も確認した。CTestは157件成功。[macOS版のアクティブなTimeSig](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-backgrounds/verified/meter-active.png) · [macOS版のピアノロール](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-backgrounds/verified/piano-active.png) · [macOS版のCC](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-backgrounds/cc/cc-open-active.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-backgrounds/verified/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-backgrounds/ctest.log)

## Segmentの枠線と罫線

この項の検証に使った `Segment Grid Lines Review.app` の実行ファイルのSHA-256は `3fb1068ae2d98a68ce651e7f38512d03e5cc2da090413cb5b8de7db353dfa96b`。[Segment Grid Lines Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-grid-lines/Segment Grid Lines Review.app>)

添付画像とCrossOverの展開表示を比較した。選択ボタン脇、トラック右端、小節線、横の枠線を黒の2 pt、名前欄と時間領域の間を黒の4 ptにした。拍線は `#343399` の1 pt、ピアノロールの縦グリッドは `#CCCCFF` の1 pt、音階線は黒の1 pt。選択範囲内では小節線と音階線を白、拍線を `#CCCC65` で描く。ルーラー上端の横線は時間領域から始まり、隣り合うSequenceの名前・鍵盤側には横の区切りを描かない。CCの要約欄には拍線・小節線を描かない。[原版の折りたたみ表示](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-grid-lines/reference/collapsed.png) · [原版の展開表示](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-grid-lines/reference/original-expanded.png)

760 ptのReleaseで、折りたたみ・展開・選択時の線幅と色、縮小時のSegment終端、CCを開閉した際の縦線を画面採取で照合した。`Parts Proof.pro` と `Controller Proof.pro` の作業コピーで試験し、CTestは157件成功。[macOS版の折りたたみ表示](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-grid-lines/verified/collapsed.png) · [選択時](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-grid-lines/verified/selected.png) · [展開時](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-grid-lines/verified/expanded.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-grid-lines/verified/results.log) · [CC検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-grid-lines/cc/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-grid-lines/ctest.log)

## トラック選択ボタンのドラッグ

この項の検証に使った `Track Selector Drag Review.app` の実行ファイルのSHA-256は `7366e17c0b86f5c63932001f03ba3fe5aa7703e064d8dc52a964ac9a8e33e4e7`。[Track Selector Drag Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-drag/Track Selector Drag Review.app>)

CrossOverの原版では、押し始めたボタンの状態がマウスダウンで切り替わり、その状態がドラッグ先のボタンにも適用された。同じボタンを往復しても状態は再反転せず、ボタン列から外れた位置を通過しても各行の状態は保たれた。ルーラーにも同じ操作が適用され、解除のドラッグが未選択のルーラーボタンに入ったときは既存の部分範囲が残った。[原版の選択・解除のログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-drag/original/observe.log) · [ルーラーを含む操作のログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-drag/original/ruler.log) · [部分範囲を保持した画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-drag/original/19-deselect-stroke-enters-partial-ruler.png)

macOS版の900 pt Releaseで、ルーラー、Tempo、TimeSig、Sequenceを押したまま選択・解除し、往復、ボタン列への再進入、列の外での解放を確認した。通常クリック、アクセシビリティ経由の押下、部分範囲の保持と全範囲への拡張も確認した。CTestは157件成功。[ドラッグ中の選択](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-drag/verified/06-enter-ruler-during-drag.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-drag/verified/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/track-selector-drag/ctest.log)

## Segmentのルーラー全範囲選択

この項の検証に使った `Segment Ruler Review.app` の実行ファイルのSHA-256は `9be3e627ec4862dad7c575c7d70308a4e08e8d9251a96defa493d1e2d47ffc30`。[Segment Ruler Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-ruler-select-all/Segment Ruler Review.app>)

CrossOverの原版で、ルーラー左端をクリックするとボタンが赤くなり、ルーラーの先頭から終端までが反転することを確認した。再クリックで解除でき、編集位置とTempoの行選択は保たれた。macOS版は既存のトラック選択ボタンとルーラーの範囲選択を共用する。[原版でルーラーとTempoを選択](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-ruler-select-all/original/selected-with-tempo.png) · [解除時](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-ruler-select-all/original/toggled-with-tempo.png)

900 ptのReleaseで、横スクロールした位置から選択しても先頭が含まれること、縮小後の反転表示がHostの保存値24,576 ticksで終わること、部分ドラッグから全範囲へ切り替わることを確認した。試験前後で作業コピーのファイル内容は一致した。CTestは157件成功。[macOS版で終端を表示](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-ruler-select-all/verified/full-ruler-endpoint.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-ruler-select-all/verified/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-ruler-select-all/ctest.log)

## 左端のアイコンと通常のメニューの切り替え

この項の検証に使った `Menu Bar Switching Review.app` の実行ファイルのSHA-256は `9909fa6a61ae0e340cc5a0f9468cdc56c46e6b4de0a86d62c8223431732f0844`。[Menu Bar Switching Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-bar-switching/Menu Bar Switching Review.app>)

最大化時のアイコンをアプリ内メニューバーの先頭の見出しにした。メニューを開いた状態で見出し間を移動すると、Fileとアイコンの間でも両方向に切り替わる。子ウィンドウのメニューは、Fileなどと同じ22 ptの行高、書体、文字の余白、枠、背景、選択色を使う。[Fileからアイコンへ切り替えた画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-bar-switching/verified/hover-file-to-icon.png)

900 ptのReleaseで、File・アイコン・Editのホバー切り替え、閉じた状態でのホバー、Command+E、子ウィンドウの復元・最小化・切り替え・閉鎖を確認した。Fileと子ウィンドウのメニューの行高と枠・背景・選択色を画面採取で照合した。CTestは157件成功。[GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-bar-switching/verified/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-bar-switching/ctest.log)

## 最大化した子ウィンドウのメニュー

この項の検証に使った `Child Window Menu Review.app` の実行ファイルのSHA-256は `0434a10067711e3ecfc47c18a6a8e8f9ec0f3e61cd8e02f0cb7c914d9c911270`。[Child Window Menu Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/child-window-menu/Child Window Menu Review.app>)

CrossOverの原版では、メニューバー左端のアイコンの下に復元、移動、サイズ変更、最小化、最大化、閉じる、次のウィンドウが並ぶ。最大化中は移動・サイズ変更・最大化が無効だった。macOS版はこの順序と有効状態に揃え、アプリ内のメニューと同じ白い背景と1 ptの枠を使う。Ctrl+F4は子ウィンドウを閉じ、Ctrl+F6は既存のCtrl+Tabと同じ順序で次の子ウィンドウを選ぶ。[原版](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/child-window-menu/original/child-menu.png) · [macOS版](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/child-window-menu/verified/child-menu.png)

900 ptのReleaseで、無効な項目とEscape、復元と最小化、SegmentとStyleの切り替え、メニューとショートカットからの閉鎖を確認した。CTestは157件成功。[GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/child-window-menu/verified/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/child-window-menu/ctest.log)

## メニューバーから開くメニュー

この項の検証に使った `Menu Dropdown Review.app` の実行ファイルのSHA-256は `b5776a9a2cbbf117066933e3e618c4b8a758f15fa9a5f3c19e9009bf4600d33d`。[Menu Dropdown Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-dropdown-style/Menu Dropdown Review.app>)

CrossOverの原版で、FileとAdd-Insが見出しの下端に接し、白い背景を細いグレーの枠で囲んでいることを確認した。macOS版では背景を `#FFFFFF`、枠を `#A0A0A0` の1 ptにした。File、View、Add-Insで修正前にあったメニューバーとの2 ptの間隔は修正後の測定で0 ptになった。Fileの左端は通常時にウィンドウ内側へ1 pt、子ウィンドウ最大化時にはFileの見出しと同じ位置になった。[原版のAdd-Ins](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-dropdown-style/original/add-ins.png) · [修正前](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-dropdown-style/before/add-ins.png) · [修正後](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-dropdown-style/verified/add-ins.png)

900 ptのReleaseで、開いた状態での見出しの切り替え、同じ枠と背景で開くFileのImportサブメニュー、ViewのProject Treeによる表示切り替えを確認した。CTestは157件成功。[修正後のFileとImport](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-dropdown-style/verified/file-import.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-dropdown-style/verified/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-dropdown-style/ctest.log)

## アプリ内のメニューバー

この項の検証に使った `Menu Bar Appearance Review.app` の実行ファイルのSHA-256は `fcc48b87a3ac50f508f078ed88282a16391b33f57389b04b672a15742855e6f2`。[Menu Bar Appearance Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-bar-style/Menu Bar Appearance Review.app>)

CrossOverの原版で、閉じたメニューの見出しにホバーしても画面が変わらず、クリックで開くと青く表示されることを確認した。開いたあとに隣の見出しへポインターを移すとポップアップが切り替わる。macOSのアプリ内メニューもこの表示に揃え、見出しの文字を12 pt、バーの高さを20 ptにした。最大化した子ウィンドウのアイコンを左端に示す。Add-InsはFileやViewと共通のポップアップ描画を使う。[原版の画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-bar-style/original/add-ins.png) · [修正後の最大化時](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-bar-style/verified-final/maximised-segment.png) · [修正後のAdd-Ins](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-bar-style/verified-final/add-ins.png)

900 ptのReleaseで、閉じたメニューの見出しをホバーした前後の画素が一致した。Add-Insをクリックで開き、Viewへの切り替えを確認した。最大化したSegmentからStyleへ切り替えるとアイコンが変わり、Restore Childで見出しが左端に戻った。CTestは157件成功。[GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-bar-style/verified-final/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-bar-style/ctest.log)

## Project Treeのスクロールバー

この項の検証に使った `Tree Scrollbars Review.app` の実行ファイルのSHA-256は `47f3fb212294f7ab66d3f8bceeb73a26a7b99462595abbbccfcc483db95d3aef`。[Tree Scrollbars Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-scrollbar-style/Tree Scrollbars Review.app>)

縦・横のスクロールバーに、Segmentウィンドウと共通の17 ptの幅、矢印ボタン、点描のトラック、立体的なつまみを使う。両方向を表示したときの交点をグレーで描く。900 ptのReleaseで、30個のフォルダーと長いDLS楽器名を持つ作業コピーを使い、両方向の矢印とつまみが内容をスクロールすることを確認した。浮動化したツリーでも両方向に同じスタイルを確認した。CTestは157件成功。[修正前](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-scrollbar-style/before/tree-both-scrollbars.png) · [修正後](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-scrollbar-style/verified-final/tree-both-scrollbars.png) · [浮動ツリー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-scrollbar-style/verified-final/floating-tree.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-tree-scrollbar-style/verified-final/results.log)

## 展開したSegment行の右クリックメニュー

この項の検証に使った `Segment Row Menu Review.app` の実行ファイルのSHA-256は `a4f42d9d115ff9531cc053603d51e7c2bd6fb1b81ba8285095d0baea3c20e7e8`。[Segment Row Menu Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-row-menu-style/Segment Row Menu Review.app>)

`.sgp` の子にあるSegment行に、ファイル行とフォルダー行で使っている白い背景、細い枠、青い選択表示を適用した。`New` のサブメニューも共通の描画を使う。900 ptのReleaseでメニュー本体とサブメニューの行高が22 ptから17 ptに揃い、Shift+F10から同じメニューを開いてSegment Propertiesを表示できることを確認した。CTestは157件成功。[修正前](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-row-menu-style/before/segment-row-menu.png) · [修正後](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-row-menu-style/verified/segment-row-menu.png) · [Newサブメニュー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-row-menu-style/verified/segment-row-submenu.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/segment-row-menu-style/verified/results.log)

## `.sgp` ファイル行とフォルダー行の右クリックメニュー

この項の検証に使った `Tree Context Menus Review.app` の実行ファイルのSHA-256は `5e82b900b9e3a00e69ae46aa8e2e20208e5e59048183eefd48c27363f6c1068b`。[Tree Context Menus Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-file-folder-menus/Tree Context Menus Review.app>)

CrossOverの原版で `.sgp` 行の保存・Runtime Save As・クリップボード・削除と名前変更・Propertiesの区切りを確認した。フォルダー行はNew・Insert Files・New Folder・Import・Paste・Delete・Rename・Sort Tree・Propertiesの順で、Propertiesから所属Projectの情報を開く。macOS版もこの構成に揃えた。[原版の `.sgp` メニュー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-file-folder-menus/original/segment-open.png) · [原版のフォルダーメニュー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-file-folder-menus/original/folder.png)

macOS版のフォルダー行から新規文書や取り込んだ文書をそのフォルダーに保存できる。Copy／Pasteは独立したSegmentを作る。現在のProject内のCut／Pasteやフォルダー名変更では、実ファイルの移動と保存済み参照の更新を行う。Deleteは確認後にゴミ箱へ移す。IMA Sectionは変換未実装のため無効表示にした。[修正後の `.sgp` メニュー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-file-folder-menus/verified-release/segment-menu.png) · [修正後のフォルダーメニュー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-file-folder-menus/verified-release/folder-menu.png)

900 ptのReleaseでメニューの順序、2種類のProperties、コピーと移動、入れ子のフォルダー作成、名前変更、ファイルとフォルダーの削除およびEscでの取消しを確認した。フォルダーから新規Band、既存Segment、MIDI取り込みの保存先を照合した。フォルダー改名後の別読込、Containerの相対参照、削除に失敗したときのProject索引復元を含むCTest 157件が成功した。[メニューと移動の検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-file-folder-menus/verified-release/results.log) · [フォルダー操作とファイル削除](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-file-folder-menus/actions-final/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-file-folder-menus/ctest.log)

## Standard ToolbarのInsert Files

この項の検証に使った `Standard Insert Files Review.app` の実行ファイルのSHA-256は `edeb5c4843866714ea4325458f445fdd15ae681301921698333441bedc52992a`。[Standard Insert Files Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/standard-insert-files/Standard Insert Files Review.app>)

添付の原版画面とツールチップ調査に合わせて、Standard Toolbarの3番目をInsert Filesにした。書類の束と青い矢印のアイコン、`Insert Files (Ctrl+I)` のツールチップを使う。PropertiesはトグルのままWorkspace Toolbarの左端に移した。[原版のツールチップ調査](original-toolbar-tooltips-2026-11-22.md#各ツールバーの文言) · [修正後のツールバー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/standard-insert-files/with-project/toolbars.png)

900 ptのReleaseで、Project未読込時のInsert Filesの無効表示と、Project読込後に同じボタンからSegmentを追加できることを確認した。PropertiesはボタンとF11でそれぞれ開閉し、押下表示が窓の表示状態に追従した。CTestは156件成功。[GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/standard-insert-files/with-project.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/standard-insert-files/ctest.log)

## プロジェクト行の右クリックメニュー

この項の検証に使った `Project Root Menu Review.app` の実行ファイルのSHA-256は `b612efa5b318dae4b6dfd2a53dd3549c9b48a2f5c631702b8bd8d4058d1fde09`。[Project Root Menu Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-root-menu/Project Root Menu Review.app>)

添付画像とCrossOverの原版で項目順、7か所の区切り、ImportとSort Treeの階層を照合した。原版ではNew Folderでディスク上にフォルダーを作成してツリーで名前を編集する。Renameもツリーで編集する。Duplicateでは名前と保存先を指定する。[原版のメニュー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-root-menu/original/menu.png) · [複製ダイアログ](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-root-menu/original/duplicate-dialog.png) · [フォルダー作成](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-root-menu/original/new-folder.png)

macOS版ではSave、Close、Insert Files、Propertiesに既存の処理を使う。Duplicateは指定名の新規フォルダーにProjectと子文書を保存し、元のProjectを開いたままにする。Finderでコピーした対応文書があるとPasteが有効になる。DeleteではProjectだけ、またはProjectと同じフォルダー内の設計ファイルをゴミ箱へ移す。原版のランタイムファイルの一括削除は未対応。IMA Sectionの選択画面は `.sec` を指定する。変換は未実装のため項目を無効表示にした。[macOS版のメニュー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-root-menu/verified-final/menu.png) · [Import](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-root-menu/verified-final/import.png) · [Sort Tree](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-root-menu/verified-final/sort-size.png)

900 ptのReleaseでNew、Insert Files、Propertiesの起動、フォルダー作成と名前変更、Project名変更、Finderからの貼り付け、削除のEsc・Returnによる取消しと実行を確認した。MIDI、WAV単体とWAV 2ファイルのバリエーションをSegmentに取り込み、保存後にWave Itemのマスク `1` と `2` を照合した。複製では元のファイルのハッシュが一致し、CTestで複製から子文書とその参照を再読込した。CTestは156件成功。[メニュー操作](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-root-menu/verified-final/menu-results.log) · [取込・保存・複製・閉鎖](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-root-menu/imports/results.log) · [貼り付け・削除](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-root-menu/paste/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/project-root-menu/ctest.log)

## メニューとProject Treeの重なり

この項の検証に使った `Menu Overlap Review.app` の実行ファイルのSHA-256は `def367aadf2241600e80e1c7126fe019a6ebe91afbb3304c713cacc1c0e7a78e`。[Menu Overlap Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-tree-overlap/Menu Overlap Review.app>)

固定したProject Treeの枠線をメイン画面の最前面で描いていたため、Fileメニューに上辺と側辺が重なっていた。枠線を独立した描画用コンポーネントに移し、その手前にポップアップメニューを表示するようにした。

900 ptのReleaseでProject Treeを左右それぞれに固定した。Fileメニューを開くと重なった枠線が隠れ、Escで閉じると再表示された。左右とも仕切りをドラッグして幅を変えられることを確認した。CTestは155件成功。[修正前](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-tree-overlap/before-left/file-menu.png) · [修正後](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-tree-overlap/verified-left/file-menu.png) · [右固定の検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-tree-overlap/verified-right-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/menu-tree-overlap/ctest.log)

## ピアノロールのノート色

この項の検証に使った `Solid Note Colour Review.app` の実行ファイルのSHA-256は `a4e43cc1f52b0ad196f85e2ae1d913090dda389929d1d4572676a3524152dacc`。`Parts Proof.pro` の作業コピーを開き、`Segment1.sgp` で比較した。[Solid Note Colour Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/solid-note-colours/Solid Note Colour Review.app>)

Sequence、Pattern、Motifのノート表示に通常色 `#0A0AFF` と選択色 `#FF0100` を使い、縁取りを外した。Patternの保存済みの個別色は描画に使い、形式上の既定赤は表示時に `#FF0100` に揃える。

900 ptのReleaseで、Sequenceと内蔵PatternのノートをGUIから選択した。アプリ内の描画スナップショットで、通常時と選択時の矩形の全画素が指定RGBに一致した。個別色付きのPatternでも未選択の緑と選択時のマゼンタを照合し、作業コピーのバイト一致を確認した。CTestは154件成功。[画素検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/solid-note-colours/verified-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/solid-note-colours/ctest.log)

## Sequence鍵盤のダブルクリック

この項の検証に使った `Sequence Key Audition Review.app` の実行ファイルのSHA-256は `c3b15b4229f4c981cf1d7b6d5cb66585e53c24051265f9f3cad78ce57476b4f9`。[Sequence Key Audition Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-key-double-click/Sequence Key Audition Review.app>)

鍵盤の押下とダブルクリックに共通の範囲判定を使い、鍵盤上のダブルクリックは2回の押下による試聴だけを行う。旧候補で白鍵をダブルクリックするとPropertiesが開いた。修正後は白鍵と黒鍵の両方で試聴2回とCore Audio callbackでの発音を確認し、Propertiesは閉じたままだった。時間グリッド内のノートをダブルクリックするとPropertiesが開く。CTestは154件成功。[旧候補のGUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-key-double-click/before-results.log) · [修正後のGUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-key-double-click/verified-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-key-double-click/ctest.log)

## Sequenceピアノロールの上端

この項の検証に使った `Sequence Piano Roll Review.app` の実行ファイルのSHA-256は `42096db35579d6b45dc044f05d29966c1301fa6e6a61718f62f139d804d8a01b`。[Sequence Piano Roll Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-roll-grid/Sequence Piano Roll Review.app>)

添付画像の原版では、音高ごとの帯と横線が見出しと楽器欄の右まで続く。展開中のSequenceではトラック上端からCC欄の直前までをピアノロールとして描画する。鍵盤と共通の音高尺度を使い、ノート描画、選択、挿入、ドラッグにも上部のセルを含めた。[調整前](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-roll-grid/before-v2/selected-roll-detail.png) · [調整後](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-roll-grid/final-check/selected-roll-detail.png)

同じ表示設定で旧候補と比較し、既存のノートと鍵盤に対応するグリッドの位置を画素で照合した。ピッチスクロールと縦ズームを確認し、上部のセルに挿入したノートを鍵盤と同じ高さまでドラッグした。保存したSGPを独立に読み、音高とSnap後の時刻を確認した。Undoと再保存で作業コピーは元のファイルとバイト一致した。CTestは154件成功。[GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-roll-grid/final-check-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-roll-grid/ctest.log)

## Sequenceトラックの見出しと鍵盤

この項の検証に使った `Sequence Keyboard Review.app` の実行ファイルのSHA-256は `73e3832893bad8120a7cdae1845ef12cfcb06aa43eaa8f58fa6b050cb502be6a`。[Sequence Keyboard Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-keyboard/Sequence Keyboard Review.app>)

添付画像と原版の調査記録に合わせ、Sequence見出しを薄紫の地に `1: 1 (1): Sequence` の形式で描く。見出しのクリックでPartを選び、ダブルクリックで開閉する。展開時は見出しの右に拡大、楽器欄の右に縮小、その直下にピッチスクロールを並べる。鍵盤はトラック選択帯からスクロールバーまで広げ、バーにはTimeline右端・下端と共通の描画を使う。[原版の展開画面](../../legacy/windows/docs/analysis/original-gui/figures/part-04-two-note-baseline.jpg) · [原版の見出し記録](../../legacy/windows/docs/analysis/original-gui/seg-04-headers-groups-scroll.md)

900 ptのReleaseで開閉、左右端の鍵盤描画、左側のキー押下によるCore Audio callbackでの発音、上下矢印による1半音の移動、縦ズーム、PChannel 10の展開を確認した。開閉と縦倍率は表示設定に保存され、ProjectとSegmentのファイルはバイト一致した。CTestは154件成功。[展開時](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-keyboard/verified/expanded-detail.png) · [折りたたみ時](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-keyboard/verified/collapsed-detail.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-keyboard/verified-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-keyboard/ctest.log)

## Sequence Toolbarへの移動

この項の検証に使った `Sequence Toolbar Review.app` の実行ファイルのSHA-256は `b23419fe88bac5c2fc81e5cc7a90debf57ffc8c1bc169ad7791b87bb64813369`。[Sequence Toolbar Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-toolbar/Sequence Toolbar Review.app>)

Segmentのタイトル直下にルーラーを配置し、Sequence Part、Snap、PChannelの3項目をSequence Toolbarへ移した。Sequence Partを持つSegmentがアクティブなときに表示し、Viewメニューで表示を切り替えられる。コンボボックスにはTransport Controlsなどと共通の19 ptの描画と一覧を使う。PChannelは数値の直接入力にも対応する。[900 ptの画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-toolbar/verified/sequence-toolbar.png)

`Segment1.sgp` と `Mixed.sgp` を切り替え、それぞれのPartとSnap、入力したPChannelが復元されることを確認した。浮動化、浮動中のSnap選択、再ドック、Viewの表示切替、Segmentを閉じたときの表示も照合した。340 ptでは3項目が2段に折り返し、Snapを変更できた。CTestは154件成功。[900 ptのGUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-toolbar/verified-results.log) · [340 ptのGUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-toolbar/narrow-340-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/sequence-toolbar/ctest.log)

## Project Treeの浮動窓とドラッグ中の表示

この項の検証に使った `Classic Project Tree Review.app` の実行ファイルのSHA-256は `3b15bdaa80ff462a7fed6b1005b8ad2b3b80615edb291bafc5f73ef63a597bd1`。[Classic Project Tree Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/classic-tree-drag/Classic Project Tree Review.app>)

浮動Project Treeにツールバーと共通のWindows 98風の凸枠、タイトルバー、閉じるボタンを使う。固定中のグリップからドラッグするとツリーの半透明画像がポインターに追従する。浮動窓からドラッグすると窓自体が追従する。左右にドックできる位置では、確定後の領域を青い枠で表示する。[浮動窓](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/classic-tree-drag/inspected/classic-project-tree.png) · [ドラッグ中の右ドック表示](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/classic-tree-drag/inspected/preview-right.png)

900 ptのReleaseで左固定、右固定、浮動を往復し、ガイドと確定位置の一致、選択・展開・キーボードフォーカスの保持、幅調整を確認した。Escによるドラッグの取消しは固定・浮動のProject Treeと浮動Standard Toolbarで確認した。CTestは154件成功。[GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/classic-tree-drag/inspected-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/classic-tree-drag/ctest.log)

## 浮動ツールバーのウィンドウ枠

この項の検証に使った `Classic Floating Toolbar Review.app` の実行ファイルのSHA-256は `b73415d42e0a8087b6a0b11cca5aee65499916e24643bd7717106bf0c32b1b11`。[Classic Floating Toolbar Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/classic-floating-tools/Classic Floating Toolbar Review.app>)

プロトタイプのツールウィンドウとパレットウィンドウのWindows 98テーマを参照した。浮動ツールバーにグレーの二重の凸枠、17 ptのタイトルバー、14 pt四方の閉じるボタンを描画する。タイトルバーはアクティブ時に青、非アクティブ時にグレーのグラデーションで表示する。固定領域外へドラッグした位置にツールバー本体が来るよう、枠の高さをドラッグの基準点に反映した。[プロトタイプ](../../prototypes/classic-windows-gui/buttons.html)

900 ptのReleaseでツールバー10本を浮動化して枠とタイトルバーを確認し、タイトルバーのドラッグで上下の固定領域へ戻した。Standard Toolbarのダブルクリックによる再ドックと閉じるボタン、Secondary Segment Toolbarのサイズ変更も確認した。浮動窓の移動中にEscを押してもドラッグが続く挙動は旧候補でも再現した。CTestは154件成功。[画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/classic-floating-tools/verified-release/standardDock.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/classic-floating-tools/verified-release-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/classic-floating-tools/ctest.log)

## Project Treeの外枠と幅調整の仕切り

この項の検証に使った `Project Tree Frame Review.app` の実行ファイルのSHA-256は `8cb74960696ac5e2267daac1d3b3f3044ea33f7761564ce25382cedf0353cc0d`。[Project Tree Frame Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-frame/Project Tree Frame Review.app>)

原版のProject Treeでは、白い一覧の上辺と左辺が暗く、右辺と下辺は明るい。macOS版の左右固定と浮動窓にも細い凹枠を描いた。幅調整の仕切りは背景になじませ、作業領域側だけに薄い線を描く。ドラッグの反応幅は8 ptで、押している間は点描のガイドで確定位置が分かる。[原版の左固定](/Users/dolphilia/github/directmusic-producer-clone/legacy/windows/docs/analysis/original-gui/figures/project-tree-focus-01-left-default.jpg) · [原版の右固定](/Users/dolphilia/github/directmusic-producer-clone/legacy/windows/docs/analysis/original-gui/figures/project-tree-focus-08-right-dock.jpg)

900 ptのReleaseで左固定・右固定・浮動時の枠を画素で確認した。固定時には左右から幅を変更し、押下中の点描ガイドと解放時の幅確定、Escでの取消し、浮動窓から左への再ドックを確認した。CTestは154件成功。[調整後の左固定](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-frame/verified/left-detail.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-frame/verified-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/tree-frame/ctest.log)

## DLS Conditionsのアイコン

この項の検証に使った `DLS Icon Review.app` の実行ファイルのSHA-256は `afda19bd0411a46b6315cb922045f60bae65d1d3a6a21a680e519f099912b276`。[DLS Icon Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/dls-icons/DLS Icon Review.app>)

同梱HelpとCrossOverで撮影した原版を参考に、折り込んだ角のある用紙に、3本線、赤いバツ印、鉛筆を重ねたアイコンを描画した。ボタンは高さ20 ptで、通常時はフラットに表示される。標準ツールバーのNew Filesと同じ枠がホバーと押下で表示される。[原版の同梱Help](../../local/evidence/ui-fidelity/UIF-05-67/help/htm/dlsconditionstoolbar.htm) · [macOS版の拡大画像](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/dls-icons/release/docked-enlarged.png)

固定時と浮動時の余白と通常表示、3つのボタンのホバー枠、追加の押下とツールチップを照合した。追加・編集のダイアログと、試験プロファイル削除後の無効表示も確認した。CTestは154件成功。[GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/dls-icons/release-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/dls-icons/ctest.log)

## ツールバーのツールチップ

この項の検証に使った `Toolbar Tooltip Review.app` の実行ファイルのSHA-256は `0ca5e4cdb81d2560f8226ac438c94ed8e64ead440ee6cccbc029c9e3c30d1d6d`。[Toolbar Tooltip Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/original-producer-macos-runtime/tooltip-review/macos/Toolbar Tooltip Review.app>) · [原版の観測と照合](original-toolbar-tooltips-2026-11-22.md)

## DLS Conditionsのボタンの余白

この項の検証に使った `DLS Button Spacing Review.app` の実行ファイルのSHA-256は `d2000f769eeef11c5d78149f81f8ce395f7ebc2b50358b57be74fc0d3754d33b`。[DLS Button Spacing Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/dls-button-spacing/DLS Button Spacing Review.app>)

追加・削除・編集ボタンを30 ptの行の中央に高さ20 ptで配置した。コンボボックスと上端が揃い、上下に5 ptずつ余白が入る。900 ptのReleaseで固定時と浮動時の寸法を照合し、追加・編集ダイアログの表示と取消し、試験用プロファイルの削除を確認した。CTestは154件成功。[修正後の表示](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/dls-button-spacing/verified/docked-detail.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/dls-button-spacing/verified-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/dls-button-spacing/ctest.log)

## Synth Statusのセパレーター

この項の検証に使った `Synth Separators Review.app` の実行ファイルのSHA-256は `15529f9457ccfa2bd11b0b0b40ce5a0bcedd8a176c6383770e9cdb209a751ec4`。[Synth Separators Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/synth-separators/Synth Separators Review.app>)

原版の固定表示と浮動表示に沿って、CPU、Voices、Memory Use、Latency、Resetの各項目の間にセパレーターを1本ずつ追加した。[Windows原版の固定表示](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [Windows原版の浮動表示](../../legacy/windows/docs/analysis/original-gui/figures/meter-86-synth-floated.jpg)

900 ptのReleaseで固定時と浮動時の4か所を画素で照合した。浮動窓のResetで演奏後のVoicesピークが消えることと、タイトルのドラッグで再ドックできることを確認した。CTestは154件成功。[macOS版のSynth Status](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/synth-separators/release/synth-docked-detail.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/synth-separators/release-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/synth-separators/ctest.log)

## Secondary Segment Toolbarの枠数ダイヤル

この項の検証に使った `Secondary Spinner Review.app` の実行ファイルのSHA-256は `2be8a800a5893d5fa6b6a1ca8b68032863f6cc6544f1db5f9295827794063411`。[Secondary Spinner Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/secondary-spinner/Secondary Spinner Review.app>)

原版の同梱Helpに沿って、ダイヤルの共通枠の内側に左寄せの数値欄と縦に並ぶ上下ボタンを配置した。数値欄の余白を調整し、2桁を表示できる幅を確保した。[原版のダイヤル](/Users/dolphilia/github/directmusic-producer-clone/legacy/windows/docs/analysis/original-gui/figures/ui13-transport-help-secondary.gif)

900 ptのReleaseで固定時と浮動時の外枠を画素で照合した。上下ボタンによる増減、左欄への数値入力、下限の1と上限の99での操作、2桁表示を確認した。枠数を変えたときのセパレーターと再ドックも確認した。CTestは154件成功。[変更後のダイヤル](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/secondary-spinner/release/spinner-99-detail.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/secondary-spinner/release-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/secondary-spinner/ctest.log)

## Secondary Segment Toolbarのセパレーター

この項の検証に使った `Secondary Layout Review.app` の実行ファイルのSHA-256は `e29a623e6fe076860d6ab08e782d59839637900300ef46dda51f99206692df96`。[Secondary Layout Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/secondary-layout/Secondary Layout Review.app>)

原版の固定表示に沿って、枠数ダイヤルの右に「番号・セグメント選択・再生」の組を並べた。区切り線はダイヤルと最初の組の間、および組と組の間に入る。浮動時の区切り線は縦に並ぶ行の間に入り、ツールバーの余白からのドラッグで浮動化、タイトルのドラッグで再ドックできる。[Windows原版の4枠](/Users/dolphilia/github/directmusic-producer-clone/legacy/windows/docs/analysis/original-gui/figures/seg-cutoff-04-secondary-toolbar.jpg) · [浮動表示の同梱Help](/Users/dolphilia/github/directmusic-producer-clone/legacy/windows/docs/analysis/original-gui/figures/ui13-transport-help-secondary.gif)

900 ptのReleaseで、ダイヤルを4→1→5→4と操作し、各枠の間の区切り線と末尾の余白を画素で照合した。5枠目は横スクロールして表示を確認した。Bookmarkから復元した枠のオプションと再生、浮動時の区切りと再ドックを確認した。CTestは154件成功。[固定時の4枠](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/secondary-layout/final/four-initial.png) · [浮動時の4枠](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/secondary-layout/final/four-floating.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/secondary-layout/final-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/secondary-layout/ctest.log)

## Transport Controlsの順序とボタンの描画

この項の検証に使った `Transport Buttons Review.app` の実行ファイルのSHA-256は `c8282325b79a33ffd5bf3a38bdf096f0bf2f9860d295dfbc35453d33edc51c9b`。[Transport Buttons Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/transport-buttons/Transport Buttons Review.app>)

原版の参考画像に沿って「コンボボックス｜先頭から再生・再生・録音｜A/B｜現在テンポ・倍率」の順にした。Beat・Bar・Panicと、試聴やSecondary再生中に必要になる補助停止はWorkspace Toolbarにまとめた。[Windows原版のTransport Controls](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-focus-14-float-transport-detail.jpg)

Synth StatusのResetと共通の枠を、文字ボタンとアイコンボタンのホバー・押下・トグルの描画に使う。明暗の線は外枠の内側に描く。Tempo Modifierは有効時に押し込んで表示する。

900 ptのReleaseで3か所のセパレーターを画素で照合した。Resetを基準に、倍率のオン・オフ、Zoom Inのホバー・押下、メトロノームのオン・オフを確認した。12/4、60 BPMの作業コピーで、WorkspaceのBeatは768 ticks、Barは9,216 ticksで停止し、Panicは即時に停止した。補助停止でSecondaryを停止し、Transport右端のドラッグで浮動化できることも確認した。CTestは154件成功。[macOS版の配置](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/transport-buttons/final/toolbar-detail.png) · [操作と画素の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/transport-buttons/final-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/transport-buttons/ctest.log)

## ツールバーのコンボボックス

この項の検証に使った `Toolbar Combo Review.app` の実行ファイルのSHA-256は `673fece914f2c1debb827bfc79cc19242b15ddb8d0a6b77dd7663f5e37191613`。[Toolbar Combo Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-combos/Toolbar Combo Review.app>)

4本のコンボボックスで19 ptの高さと、候補の文字幅に合わせて広がるリストを共通化した。修正前のTransport Optionsでは、開いたコンボボックスを押すと閉じ、ボタンを離すと再び開くことを確認した。[修正前のGUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-combos/baseline-results.log)

修正後の900 ptのReleaseで、4本とも矢印と文字欄を個別に操作し、再クリック時の押下でリストが閉じ、解放後も閉じたままであることを確認した。Escでの取消し、ほかのコンボボックスへの切替、PrimaryとAudioPathの選択、DLSプロファイルの設定保存を確認した。Bookmarkは同じ項目のReturnでの再呼出し、右クリックメニュー、再生中の呼出しの無効化を照合した。CTestは154件成功。[統一後のツールバー](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-combos/after/toolbar-detail.png) · [修正後のGUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-combos/after-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-combos/ctest.log)

## Bookmarksの3ボタンとセパレーター

この項の検証に使った `Bookmarks Toolbar Review.app` の実行ファイルのSHA-256は `33463f58896a89f847602f382ff057178b9a83353d4ecbbcf6b7580ec79ac140`。[Bookmarks Toolbar Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/bookmarks-toolbar/Bookmarks Toolbar Review.app>)

原版の同梱Helpにある順序に沿って、コンボボックスの右にセパレーターを置き、Add Bookmark、Remove Bookmark、Remove All Bookmarksを並べた。選択を確定したとき、同じ項目の選び直しを含めて、PrimaryとSecondaryの設定を復元する。右クリックメニューの更新は選択中のBookmarkに作用する。[原版のBookmark Controls](/Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-20/local/evidence/ui-fidelity/UIF-05-67/help/htm/bookmarkcontrols.htm) · [ツールバーの画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/bookmarks-toolbar/operations/toolbar.png)

900 ptのReleaseで既存のBookmarkを呼び出し、Secondaryの枠数を変えた後に同じ項目をReturnで呼び出した。更新・追加・単体削除をProjectの保存値と照合した。全削除は作業コピーでEsc・Return・Cancelによる取消しを確認し、Remove Allを選んだ場合に保存Projectの `LIST pbmk` が消えることを確認した。子文書のSHA-256は各保存前後で一致した。CTestは154件成功。[GUIと保存値の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/bookmarks-toolbar/operations/results.log) · [全削除の確認画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/bookmarks-toolbar/operations/confirm-remove-all.png) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/bookmarks-toolbar/ctest.log)

## PropertiesとProject Treeのトグル

この項の検証に使った `Toolbar Toggles Review.app` の実行ファイルのSHA-256は `89b7e06225233eedd407397a9d49ffa352e631e14b50505e2a21742188c3a510`。[Toolbar Toggles Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-toggles/Toolbar Toggles Review.app>)

Propertiesの通常窓またはWave項目の窓、固定または浮動のProject Treeが表示されているとき、対応するボタンを押下表示にする。900 ptのReleaseでツールバー、Viewメニュー、浮動窓の閉じるボタンを操作し、画面とアクセシビリティの値が表示状態と一致することを確認した。Wave項目の窓はツールバーからの再表示と閉鎖も確認した。CTestは154件成功。[押下状態の画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-toggles/basic/toolbar-properties-on.png) · [通常と浮動ツリーの照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-toggles/basic/results.log) · [Wave項目の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-toggles/wave/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-toggles/ctest.log)

## Standard Toolbarのボタンとセパレーター

この項の検証に使った `Standard Toolbar Review.app` の実行ファイルのSHA-256は `d094d58fb904a4644220be6621b295c872a3656fc46554a3550b6ba54aea8b15`。[Standard Toolbar Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/standard-toolbar/Standard Toolbar Review.app>)

左から「新規作成・開く・プロパティ｜名前をつけて保存・上書き保存｜ツリービュー｜上下に並べる・左右に並べる」の順にした。Workspace Toolbarは「重ねて表示・拡大・縮小」の順で、初期状態でStandard Toolbarの右隣に表示する。Viewメニューで切り替えられ、既存のツールバーと同様に浮動化できる。[修正後の画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/standard-toolbar/verify/standard-and-workspace.png)

900 ptのReleaseで、8ボタンの順序と3か所のセパレーター、Workspace Toolbarの表示切替と浮動化を確認した。作業コピーの2文書を上下・左右・重ねて表示し、拡大・縮小と上書き保存を確認した。Save Asで `Toolbar Copy.sgp` を作成し、別名保存前後で元ファイルのSHA-256が一致した。CTestは154件成功。[配置の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/standard-toolbar/verify/layout-checks.log) · [操作の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/standard-toolbar/verify/operation-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/standard-toolbar/ctest.log)

## ツールバー両端の余白

この項の検証に使った `Toolbar Spacing Review.app` の実行ファイルのSHA-256は `b6fdbcb61062723047cc4f5004c5a525b2d01bfb9d898028cd40f69d0bd8cc71`。[Toolbar Spacing Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-spacing/Toolbar Spacing Review.app>)

Windows原版の96 DPIの画面を参考に、共通の余白を左6 pt、右5 ptに詰めた。ボタンを横に並べるバーでは、末尾に残っていたボタン間隔の2 ptも詰めた。900 ptの全表示で9本の幅が4〜6 pt縮まり、Bookmarksを右端から下辺に固定、Transportを左端からドラッグしてEscで取り消し、DLS Conditionsを右端から浮動化した。CTestは154件成功。[Windows原版](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [修正前](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-spacing/before/toolbars.png) · [修正後](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-spacing/after/toolbars.png) · [ドラッグ中](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-spacing/after/right-edge-held.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-spacing/after/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-spacing/ctest.log)

## ツールバー両端の二重線

この項の検証に使った `Toolbar Appearance Review.app` の実行ファイルのSHA-256は `63fc67ceed17af3195c7586fa392b4984599efe8c1211726bc35525e54991925`。[Toolbar Appearance Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-appearance/Toolbar Appearance Review.app>)

Windows原版の全表示を参考に、macOS版の9本すべてで、左右端のドラッグ用余白を示していた二重の縦線を外した。修正前後の画面で両端を照合し、右端からBookmarksを下辺に固定、左端からTransportをドラッグしてEscで取り消した。CTestは154件成功。[Windows原版](../../legacy/windows/docs/analysis/original-gui/figures/toolbar-05-all-segment.jpg) · [修正前](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-appearance/before/toolbars.png) · [修正後](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-appearance/after/toolbars.png) · [ドラッグと画素の照合](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-appearance/after/drag-results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-appearance/ctest.log)

## ツールバー移動とドラッグ中の表示

この項の検証に使った `Toolbar Review.app` の実行ファイルのSHA-256は `84277b00cae784d0fa3c134d33549c944954c18f2a94699662fb070d13e0abb5`。[Toolbar Review.app](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-docking/candidate/Toolbar Review.app>)

- **比較条件と結果。** WGUI-17-01のReleaseでProject未読込、900 pt、Viewのツールバーを全表示。Bookmarksの余白を下辺へ引いても移動しなかった。Standardの右グリップから同じ操作を行うと、押下中は元の位置に表示され、解放後に下辺へ移動した。[修正前のGUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-docking/before/results.log)
- **期待値。** 各ツールバーを上下の固定位置や浮動窓へ移動でき、押下中にバーの位置と固定先が分かる。
- **修正後。** 900 ptで9本をそれぞれ浮動化し、タイトルのドラッグで下辺に固定して上辺へ戻した。浮動化のプレビューがポインタに追従すること、青い枠と解放後の位置が一致すること、同段配置とEscでの取消し、移動後のメトロノーム操作を確認した。別プロセスで9本の配置と浮動のSynth Status、および従来形式のStandard／Transport設定を確認した。CTestは154件成功。[ドラッグ中の画面](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-docking/verify/manual-dock-held.png) · [GUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-docking/verify/results.log) · [CTest](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-docking/ctest.log)
- **Projectを開いた状態。** 1280 ptで `Windows Focus Baseline.pro` の作業コピーを開き、浮動化したTransport Controlsから先頭再生と停止を確認した。[ProjectでのGUI検証](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/manual-review/toolbar-docking/wide/results.log)

## 比較元のビルド

**WGUI-17-01の統合受入済みRelease**。2026-11-21、macOS arm64、CTest 154件成功。RTL9210B-CG上の [Verified.app](/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/wgui-9ceedcdd/WGUI-17-01/final/Verified.app) を開く。

- 実行ファイルのSHA-256は `d6fbac8b90e961e5fa567bebace8e6508336aeb2cb87ab452972b1f13f7da46f`。
- 復元元はCT2000X8の [DirectMusic Producer.app](</Volumes/CT2000X8/directmusic-producer-clone/archive/2026-11-21/wgui-9ceedcdd/WGUI-17-01/candidate/DirectMusic Producer.app>)。同じ保管先の `inputs/` に統合受入の入力がある。編集や録音にはRTL9210B-CGに置いたProjectと参照素材の作業コピーを使う。[外部ディスクの手順](external-storage.md)

## 確認から修正まで

1. 気づいた点を一件ずつ、**短い件名／対象ビルド／Project・文書／再現手順／期待した結果／実際の結果**で記録する。再現頻度や、画面幅・入力機器など発生条件が分かれば添える。スクリーンショット、録音、保存ファイルがあればそのパスも残す。
2. 次のタスクでは報告を一件選ぶ。報告時のビルドと同じ入力で再現し、修正前の状態を採取してから、原因に絞って修正する。
3. 新しいReleaseで同じ操作を再試験し、影響する周辺操作も確認する。報告に修正結果、検証範囲、次に使うアプリのパスとSHA-256を追記する。再現できない場合は試した条件を残す。

既知の差と未実施の実機確認は、必要に応じて統合受入記録から参照する。[既知の差と追試条件](wgui-17-01-2026-11-21.md#保管と判定)
