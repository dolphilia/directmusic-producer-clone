# UIF-07-10 Insert直後のLyric Properties

## 原版と比較入力

O。図24を目視した。391×200 pxのモデルレス窓にLyricタブ1枚があり、`Empty` の下にStart TimeとBelongs Toが並ぶ。Start TimeはBar 2・Beat 2・Tick 0、Belongs ToはBar 2・Beat 2で、5欄それぞれに上下のスピンがある。Timingは縦に3択。選択済みのAt Time Stampは下端にかかる。本文と図は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の操作記録](../../legacy/windows/docs/analysis/original-gui/seg-14-groove-lyric.md#lyric-の入力と表示) · [図24](../../legacy/windows/docs/analysis/original-gui/figures/evt-24-lyric-insert.jpg) · [資料ハッシュ](../../local/evidence/ui-fidelity/UIF-07-10/original.sha256)

L。UIF-07-09のProject2を幅別に複製した。変更前のReleaseを同じ比較入力で開き、第2小節第2拍に挿入した。継承した窓の寸法は391×227 ptで、5タブと連結した `2:2:0` の入力欄が表示された。Belongs Toの入力とTimingは下方にあり、初期画像では操作できる位置に収まっていなかった。[比較入力](ui-fidelity-uif-07-09-2026-11-16.md#原版と比較入力) · [変更前の画面](../../local/evidence/ui-fidelity/UIF-07-10/baseline-insert.jpg)

## 初期表示と操作

I・L。選択したLyricイベントに専用のタブと初期寸法を適用した。既存のインセット枠、スピン、ラジオボタンを使い、空文字列の表示に `Empty` を用いた。1280 ptの↓／Returnと900 ptのクリックで、391×200 ptの窓、5欄の初期値、At Time Stampの選択、Lyricタブのフォーカスを確認した。原版と同様に下端にかかる3番目の選択肢は、スクロールすると行全体を表示する。Lyricイベント窓の寸法は個別に記憶する。[ページ実装](../../apps/desktop/src/editors/ProducerProperties.cpp#L1137) · [窓の設定](../../apps/desktop/src/Main.cpp#L2516) · [1280 ptの挿入直後](../../local/evidence/ui-fidelity/UIF-07-10/wide-insert-native.jpg) · [900 ptの挿入直後](../../local/evidence/ui-fidelity/UIF-07-10/narrow-insert-native.jpg) · [Timingのスクロール](../../local/evidence/ui-fidelity/UIF-07-10/wide-timing-scrolled.jpg)

L。1280 ptでは閉じるボタン、900 ptではCmd＋Wで閉じた。両幅で37 ptの第2拍選択と `2:2:0` が残り、Timelineにフォーカスが戻った。1280 ptの別起動では浮動窓を開いた状態でTimelineをクリックでき、ViewメニューではPropertiesがオンのままだった。スピンをクリックしてTickを1にし、↓で0に戻した。Before Time Stampを選択した後、スクロールしてAt Time Stampに戻せた。900 ptの別起動ではLyricタブからTabでテキスト欄へ移った。[1280 ptの閉じた直後](../../local/evidence/ui-fidelity/UIF-07-10/wide-closed.txt) · [900 ptの閉じた直後](../../local/evidence/ui-fidelity/UIF-07-10/narrow-closed.txt) · [モデルレス時のView](../../local/evidence/ui-fidelity/UIF-07-10/wide-modeless-view-menu.txt) · [Tick 1](../../local/evidence/ui-fidelity/UIF-07-10/wide-tick-increased.txt) · [At Time Stampへの復帰](../../local/evidence/ui-fidelity/UIF-07-10/wide-timing-restored.txt) · [Tab後のフォーカス](../../local/evidence/ui-fidelity/UIF-07-10/narrow-text-focus.txt)

## 保存・別起動と判定

L・D。各幅で挿入、Undo、Redoの各段階をSegmentとProjectに保存した。Undoでは空の拍に戻り、Segment1.sgpは挿入前と全バイト一致した。Redoのファイルは初回保存と全バイト一致し、別PIDでProjectを開いて同じ `Empty` と5欄、At Time Stampを確認した。Group 1のLyric Trackに増えた `lyrt` は1件で、開始と所属は3840 clocks、Timingは16、テキストは空。既存9トラックとSegment2の内容を保持し、Segment2の更新時刻も一致した。PROの差はSegment1参照のサイズと更新時刻のみだった。[1280 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-10/wide-reopened-native.jpg) · [900 ptの別起動](../../local/evidence/ui-fidelity/UIF-07-10/narrow-reopened-native.jpg) · [RIFFとファイルの独立照合](../../local/evidence/ui-fidelity/UIF-07-10/verification.json)

Releaseのコンパイル・リンクおよび `cue_codec`、`transport_cues` を含むCTest 145件成功。比較中のTransport起動は0回。図24の初期配置、操作、保存・別起動を受入とし、GrooveとLyric資料は累計10/21。macOSのタイトルバーと字形の差、原版でのタブ順・スピン境界は保留。既存ファイルにあるTimingの組合せは値を保持して数値を表示する実装とし、このケースでは組合せ値の実機照合は保留した。次は図27の日本語入力とBefore Time Stampを照合する。[Releaseビルド](../../local/evidence/ui-fidelity/UIF-07-10/build-release.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-07-10/ctest-release.log) · [資料台帳](../plans/macos-original-gui-source-register.md) · [次の原版図](../../legacy/windows/docs/analysis/original-gui/figures/evt-27-lyric-before-timestamp.jpg)
