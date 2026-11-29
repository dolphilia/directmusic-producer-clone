# 横Timelineの共通ルーラー

段階4の最初の候補で、横表示のMusic／Clockルーラー、ルーラー内の選択範囲・固定罫線・終端とスクロールバーの周囲をReskiaに接続した。従来の拍子・テンポからの座標計算と各操作を使った。ルーラーとトラック領域は別々の描画範囲を使う。[Timelineの描画](../../apps/desktop/src/editors/Timeline.cpp) · [拍子境界とグループ別の基準](wgui-10-04-2026-11-20.md)

通常とReskiaのarm64 ReleaseでCTestは各159件成功した。署名済み候補は実行ファイルSHA-256 `e2814deeca3b00f4936edb94bc59396f04f73afd76b8571f800e8b184507109c`。同じ候補、英語・1280 pt・Retina 2倍のAppKit窓を使い、`Meter Study.pro` と `EditPosition.sgp` の別コピーを用意した。入力の `Meter Boundary.sgp` は `73a744aba9c5b72bd1b87455b0a29016a85aeaf8038af72ff35d8b4e0390b15b`、`EditPosition.sgp` は `88c17a7f44a926b098a110596d09c73c1ad4068763ae8c34f8d71eef35868cbe`。証拠と操作手順は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-timeline-ruler.YisTEI/` にある。

## ルーラーと拍子境界

- `Meter Boundary` を開き、小節のみ、両段、秒のみ、両段の順に切り替えた。4/4→6/8境界を越えた位置をクリックすると両方式で `9,568 tick`、Offset `00:00:06.276`。その境界をまたいで範囲をドラッグし、拡大と縮小を行った。編集位置は `7,296 tick`、水平表示の始点は `0→1,459→0 tick`、倍率は `0.375→0.46875→0.375` で一致した。
- Reskiaの通常ログでルーラーとスクロールバー周囲のCPUラスタを確認した。横罫線の比較範囲4,000画素は一致した。両段の128,000画素のうち色チャンネル差が12を超えたのは3,500画素。ラベルと境界に輪郭差があり、グラデーションには小さい色差があった。結果は `pixels.json`。同一座標の切替ボタン、クリック結果、範囲とスクロール状態を照合した。
- 通常のPlay From Start／Stopを両方式で実行し、48 kHzのCore Audio callbackでピーク0.0262394、ルーティング欠落0を確認した。停止の入力時刻が異なるため、停止位置と累積発音フレームは各ログに記録した。

## 白鍵・黒鍵と半透明の矩形

`EditPosition.sgp` のピアノロールの `(551,342)` をクリックし、鍵盤の白鍵 `(269,255)`、黒鍵 `(269,265)` の順にクリックした。Reskia側ではmacOSメニューバーのView→Sequence RenderingでReskiaを選び、通常ログでCPUラスタを確認した。音高を変更しても編集位置は両方式とも `7,520 tick`。比較画像の矩形は横の `x=1010〜1021` 画素を維持し、縦は `y=640〜649` から白鍵の `y=464〜473`、黒鍵の `y=486〜495` へ移った。両方式で試聴が2回実行され、入力SGPを保持した。座標の比較は `keyboard-pixels.json`、各状態とCore Audio監視は `position-{juce,reskia}/edit/` に保存した。

アプリ内Viewメニューを開いてSequence Renderingへポインターを移すと、AppKit文書ビューと重なる範囲のメニューが隠れた。`position-reskia/edit/view-menu.png` と `renderer-submenu.png` に採取した。段階6でメニューの配置と最終出力を追う。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)

## トラック間の固定罫線とクリップ

後続候補でトラックの左右の罫線、トラック間とSequence・Pattern・Waveの分割線をReskiaに接続した。横表示のトラック領域のクリップを使う。試作の比較でルーラー下端の2 pt罫線がReskia側で1 pt欠けていた。罫線がトラック先頭にまたがる分をルーラーの描画範囲に含めて修正した。試作の差は `scratch/reskia-timeline-rules.CpIAqA/track-rule-pixels.json`。

修正後の署名済み実行ファイルはSHA-256 `46aecfd5d977fa4b9bef30e1f6e5c22a41d69b0502dfac42469fce9147948090`。通常およびReskiaのarm64 ReleaseのCTestは各159件成功した。同じ `Meter Boundary.sgp`、英語・1280 pt・Retina 2倍のAppKit窓で両方式を比較した。小節のみ、両段、拡大、縮小復帰の全4状態で、測定範囲の横罫線を構成する30物理画素行の位置が一致した。Reskiaの通常ログで `Timeline track rules` を確認した。修正後の候補と入力、操作、画像と `track-rule-pixels.json` は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-timeline-rules.a7E3sR/` にある。

同候補で再生中に水平ズームを5往復した。`PRODUCER_SEQUENCE_PROFILE=1` のCanvas描画時間はJUCE側156サンプルでp95 1.24 ms、Reskia側153サンプルで3.13 ms。Sequenceのピアノロールには両試行ともJUCE設定を使い、横Timelineルーラーと罫線を含むエディター描画の切替を比較した。この計測はCanvasの描画に対するもので、位置線を重ねる処理とAppKitへの提示は段階4・6で計測する。両方式のCore Audioで非ゼロ152,762フレーム、Stop後ピーク0、外部コールバックとルーティングの欠落0を確認した。手順は `profile.zsh`、結果は `profile.json` にある。

次はTempo・TimeSigの行とイベントの描画を比較する。ルーラーボタンのアイコン、他のトラックと子ビューの重なり、位置線の背景サンプリング、縦表示、狭幅と等倍の確認を引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
