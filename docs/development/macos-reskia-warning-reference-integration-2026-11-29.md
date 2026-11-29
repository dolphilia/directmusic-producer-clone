# 展開候補での警告・参照選択・Project Treeの統合試験

arm64展開候補の署名と実行ファイルのSHA-256 `701168a749650ace75e47f9af02add4921ac7c811393e95685ee75422367b069` を再照合した。両Release構成のCTest各159件と強制失敗・復帰は同じ候補の先行結果を引き継ぐ。両方式でAppKit窓を使い、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_APPKIT_RESKIA_FRAME` を旧方式で0、Reskiaで1にした。証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-warning-integration.fyTNqt/`。各ケースは `entry.zsh` とケース別の操作スクリプトで採取した。[同じ候補の構築と復帰試験](macos-reskia-timeline-paint-cost-2026-11-29.md) · [前回のダイアログ統合記録](macos-reskia-dialog-integration-2026-11-29.md)

## FileOutputの出力先衝突

英語1280 pt・2倍で `local/evidence/gui06b-file-output/input/` の `Path Designer Proof.pro` を個別の作業域に複製した。出力先に既存の `Stems1.wav` を置き、WAV収録ツールバーからmacOSの保存パネルを開いた。フォルダーを指定して `Stems.wav` を選ぶとStart WAV Captureが有効になった。開始すると `FileOutput destination already exists: Stems1.wav` の警告が開いた。OKで閉じた後、同じ位置にあるClear failed WAV captureを押すと、Start WAV Captureに戻って無効になった。両方式で `Stems.wav` は作成されず、既存WAVと入力4文書はハッシュを維持した。

通常ログで警告の背景と本文がReskiaからAppKitへ出力された。保存パネルはmacOS側の描画で、保存名・フォルダーの指定と収録ツールバーへの復帰を確認した。警告の外形は両方式で411×181 pt、OKのAX矩形は `815,543,75,23`。比較領域の背景3840画素とOK上端900画素は一致した。証拠は `verified-file-output-{direct,legacy}/edit/`、`file-output-actions.zsh` と `pixels/file-*.json`。[FileOutputの先行試験](macos-reskia-batch-warnings-2026-11-29.md#時計時刻とfileoutputの警告)

入力ProjectのSHA-256は `6de47a50683c6e4df35ce08c1a86774601f16caed58f93986b0c677a6adc3f69`、既存WAVは `6f177e5df868da82617d9c988e2cdea7b81d09bc2bbc2733623cece988ae5883`。すべての入力ハッシュは各実行の `input.sha256` と `final.sha256` にある。

## 空のDLS Collection

英語900 pt・2倍で `local/evidence/gui02-start-length/input/` の `Start Length Proof.pro` を開いた。Command＋Nの一覧でDLS Collectionを選んで作成し、TreeのInstrumentsを右クリックしてInsert Instrumentを選んだ。DLS Designer警告はWaveが必要であることと、Treeでの追加方法を示した。OKで閉じるとTreeのInstrumentsとWavesが保持された。終了時の保存確認でNoを選び、入力Projectと両Segmentは全バイトを維持し、作業域にDLPが作成されなかった。

通常ログでTreeのコンテキストメニューと警告の背景・本文がReskiaからAppKitへ出力された。警告の外形は両方式で410×168 pt、OKのAX矩形は `609,387,75,23` で上端の比較領域900画素が一致した。両方式で本文は同じ4行に折り返し、各行の最初の濃い画素は同じ行にあった。Reskiaでは各行の濃い画素の下端が1画素上だった。計測は `measure-text-lines.swift` と `pixels/dls-*.json`、画像と操作ログは `empty-dls-clock-{direct,legacy}/edit/` と `empty-dls-actions.zsh`。入力ProjectのSHA-256は `1e606e0a1fc0083d823e0f39a9f1445b55add266bcb95c15b819166847c44204`。[空DLSの先行試験](macos-reskia-batch-warnings-2026-11-29.md#時計時刻とfileoutputの警告)

## DLS楽器選択

英語1280 pt・2倍で `local/evidence/r4-audio-export/gui/` の `BandProject.pro` を開き、Standalone BandのAssign DLSを表示した。Mac Tone、Bank Hi 0、Bank Lo 0、Patch 41の値とAX矩形が両方式で一致した。Cancelで入力全ファイルのハッシュを維持した。OK後にUndoして保存するとBNPは入力と全バイト一致し、Redo後の保存値と別起動で開いた選択窓も両方式で一致した。ReskiaからAppKitへの一覧行・一覧枠とフォーカス・読取欄の描画を確認した。証拠は `verified-dls-reference-{direct,legacy}/{edit,reopened}/` と `dls-reference-actions.zsh`。

`Standalone Band.bnp` の入力SHA-256は `63025f5029e862f2d5c5553a01cdc8c5f7b8061e31d4f58e9f0130a72522bc42`。両方式の保存後は `4fb0af0a1a920893541f25b7bb88553c2f567b8faafc8831b681962987d57b21` で、先行試験の保存結果と全バイト一致した。[DLS楽器選択の先行試験](macos-reskia-reference-dialogs-2026-11-29.md#dls楽器の選択)

## Parameter ControlとScriptの時刻欄

`local/evidence/gui06a-parameter/before/` の `Param Proof.pro` を英語1280 pt・2倍で開いた。Parameter Control行のコンテキストメニューからAdd New Parameterを開くと、DMOsのWaves Reverb／InGainではOKが無効で、ToolsのVelocity Tool／Velocity Gainでは有効だった。Cancelで入力を維持し、確定・Undo後の保存で入力SGPを、Redo後の保存と別起動でVelocity行と編集SGPを確認した。通常ログでAdd Parameterの枠とTimelineのParameter Control行がReskiaからAppKitへ出力された。両方式で編集ダイアログのAX値・矩形は一致した。独立RIFF比較で `prcc`、`prph`、`proh` を追加した。証拠は `verified-param-{direct,legacy}/{edit,reopened}/`、`param-actions.zsh` と `param-riff.json`。

`local/evidence/gui06a-timed-events/input/` の `Timed Event Proof.pro` も同条件で開いた。Script行の空きセルからF11を開くとRoutineと時刻欄が無効だった。隣のSoundを選ぶと入力が有効になり、Start TimeのTickを96から97へ変更した。Undoで96、Redoと別起動で97になった。無効状態と選択時のAX値・矩形は両方式で一致し、無効時のベベルは通常ログでReskiaからAppKitへ出力された。独立RIFF比較では `scrh` の物理時刻が4704から4705 tick、`trkh` のグループが `0x1` から `0xffffffff` へ変わった。いずれも先行試験と同じ保存結果。証拠は `verified-timed-{direct,legacy}/{edit,reopened}/`、`timed-actions.zsh` と `timed-riff.json`。[Parameter ControlとScriptの先行試験](macos-reskia-reference-dialogs-2026-11-29.md#parameter-controlの追加)

| 保存対象 | 入力のSHA-256 | 両方式の保存後 |
| --- | --- | --- |
| Velocity Arrangement.sgp | `4c83f46f8f98cf458701e167f024d0b96398f09b6b42e51d855b5109ccd050ba` | `90674b1cdedf02d7c886448e555459634ad084a56af6bfc95be51e7409828f24` |
| Trigger Score.sgp | `e2f2724e0698949d4d6176e31061df712c9fc744778624d07c014daefa2970f3` | `1bbba026f8c1a8ee4c5d45a8b588136d470419afb15e15834e244b2d59cd0ef6` |

## オフラインWAVと実機再生

DLS楽器を保存した両方の作業コピーをさらに複製し、Standalone BandのInsert in PrimaryからBand Hostに配置した。Save Allの確認でYes Allを選び、別プロセスでそのProjectを開いた。独立RIFF比較で、両方式の `Band Host.sgp` の差分は追加BandのGUIDだけだった。証拠は `assembly-dls-reference-{direct,legacy}/`、`dls-assembly-actions.zsh` と `assembled-band-riff.json`。

編集後の3ケースを0〜6144 tick、48 kHzで書き出した。WAVは両方式と先行試験で全バイト一致した。別の実機起動でPlay From Startを押し、下表のCore Audioフレーム数が両方式で一致した。DLS楽器選択後のBand HostはPanicで停止し、ParameterとScriptは自然終了した。いずれも停止後の最終出力ピークは0。証拠は `reference-wav.zsh`、`audio/`、`replay-actions.zsh` と各ケースの `audio/playback.json`。[音声の先行試験](macos-reskia-reference-dialogs-2026-11-29.md#保存後の音声)

| ケース | WAVのSHA-256 | Core AudioのDLS／Waveフレーム |
| --- | --- | --- |
| Band HostのDLS割当 | `778121b2186fe5c60447fa1517eff4660cc1db8d7229d93741e20aff68a06242` | 51599／48000 |
| Parameter Control | `c4201a7d5e96715a95cb408da027a586328c6b8858a14a9e774599ebe7cd93b4` | 384000／0 |
| Script | `f4147f193f1afd2cb42f8c6d20818b8e9bfcf4f08b62177a09d1cf1678039d2d` | 48000／12719 |

## Project Treeの縦横スクロール

`local/evidence/r7-gui/s3-input/` の `S3 Study.pro` を基に、コピーしたDLSに長い名前で異なるプログラム番号の48楽器を加えた。既存の楽器と共有Waveは保持した。生成手順は `make-tree-scroll-fixture.py` と `tree-scroll-fixture.txt`。試験入力の `S3 Collection.dlp` のSHA-256は `10ed429190df0ed2f7027cdaae05094f6adf71da14adefdec08d4d73919f78ce`。

英語900 pt・2倍、Tree幅150 ptで `S3 Collection.dlp`、Conditional Collection、Instrumentsを右矢印で開くと縦横のスクロールバーが同時に表示された。横つまみを右へドラッグし、縦ホイールで下へ移動した後、上端・左端へ戻した。両方式で同じ行のAX位置が `(49,583)` → `(-344,583)` → `(-344,373)` → `(49,583)` と変化した。四つの表示状態で各1024画素の角の比較領域が一致した。通常ログでTreeのスクロールバー角、レールとボタンがReskiaからAppKitへ出力された。入力ファイルのハッシュは両方式で維持した。証拠は `tree-scroll-actions.zsh`、`verified-tree-scroll-{direct,legacy}/edit/` と `pixels/tree-corner-*.json`。[Treeの先行受入](macos-reskia-tree-drag-2026-11-29.md)

## 通常経路の集計

先行の通常32実行に、警告2ケース、DLS楽器選択・Parameter Control・Script時刻欄の編集と別起動の6実行、Treeの縦横スクロールを加えた。同じ展開候補の通常41実行で描画名143件を識別した。この範囲で暗黙のJUCE描画・合成と分類できない描画ログ行は0件。ケースごとの実行ログと描画先は `covered-routes.json` に記録した。接続済みの物理ディスプレイはEV2785の1台で、台帳の全対象面と異なる倍率の物理画面間の移動は追試する。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
