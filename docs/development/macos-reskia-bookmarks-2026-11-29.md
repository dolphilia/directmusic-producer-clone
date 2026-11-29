# Bookmarkの作成・更新・削除と参照切れ

段階2で、Add Bookmarkの本文・入力欄の背景と枠・ボタンラベル、およびRemove All Bookmarksの確認本文とボタンラベルをReskiaに接続した。選択中のBookmarkを更新する右クリックメニューはアプリのクラシックLookAndFeelを明示的に使うようにした。既存のBookmark登録・参照解決・Projectの履歴を使う。[描画](../../apps/desktop/src/appearance/ProducerLook.cpp#L210) · [Bookmarkの操作](../../apps/desktop/src/Main.cpp#L9658) · [前回の試聴とBookmarkの受入](reconstruction-gui-bookmarks-2026-11-12.md)

通常構成とReskia構成のarm64 Releaseをビルドし、CTestは各159件成功した。候補の実行ファイルSHA-256は `02f8e86803b11366777ca70ed22bee83677472d04584b3c3d9dc50bf6d5aa81e`。署名、候補・ソース・入力のハッシュ、実行ログ、画像、検証スクリプトを外部ディスクの `scratch/reskia-bookmarks.De5iV4/` に保存した。両方式とも同じ候補、AppKit窓、英語・1280 pt・Retina 2倍。前回の `Secondary Slots.pro` を方式ごとに複製し、参照切れのケースでは同じ入力から `Cue A.sgp` を省いた。実機でリムーバブルボリュームへのアクセス確認が出たため、参照切れの作業コピーは `local/` で操作し、証拠を外部ディスクへ複製した。[試験素材](../../local/evidence/gui04d/input/)

## 通常操作と保存の照合

- `Prepared Cues` を呼び出し、Add Bookmarkで別名を入力してEscで取り消した。再び開いて `Fixture Bookmark` を追加した。両方式ともHost、Cue A、Chimeと4枠の設定を保存した。
- 5枠に増やして右クリックメニューから更新し、Projectを選択してUndo、Redoを実行した。保存した4枠と5枠を独立したRIFF読み出しで照合した。別プロセスで呼び出すと5枠と参照先を復元した。
- 1件削除後、全削除確認でReturnを押すと取消しになり、`Prepared Cues` が残った。全削除ボタンのクリックで一覧が無効になった。Undoで復元し、Redoで再び空にした。
- Cue Aが欠けると `Unavailable: Cue A` が表示され、1枠目の開始が無効になった。Cue BをTreeから一度開いて候補に加え、`Prepared Cues` を呼び出して1枠目をCue Bに変更した。右クリックで更新、保存し、別プロセスで同じBookmarkのCue B、Host、Chimeを復元した。参照先のGUID、残りのスロット設定と子文書のハッシュを照合した。

操作ごとに保存したProjectは、両描画で全バイト一致した。候補の設定は `bookmarks-{juce,reskia}/` と `missing-{juce,reskia}/`、独立した読み出し結果は `verified-bookmarks.json` にある。入力のBookmark形式はv1、保存結果は現行のv2。両方式をレジストリの内容とファイルの両方で比較した。

## 描画と音声

Add Bookmarkと全削除確認の窓、入力欄とボタンのアクセシビリティ矩形は両方式で一致した。入力欄上端1,120画素の各色チャンネル差は最大1。入力文字を含む10,800画素は一致した。本文とボタンラベル、更新メニューでは文字の輪郭に差があった。Reskia側のログで本文、入力欄の背景と枠、ボタンラベル、更新メニューのReskia CPUラスタを確認した。試験したログにReskia失敗によるJUCE描画は出ていない。比較領域と画素差は `pixels.swift` と `pixels.json` にある。

差し替えたCue BをHostの再生中に開始した。MacBook Proのスピーカー、48 kHzの実機コールバックで両方式ともWaveフレームが増え、サンプル採取時点の増分はJUCEで6,400、Reskiaで4,864。両方式でレンダー期限超過と外部コールバック欠落は0件。

別起動でCue Bを選び、Export Audioから0〜30,720 tickを書き出した。両方式の48 kHz・16-bitステレオPCMは960,000フレーム、ピーク3,878で全バイト一致した。SHA-256は `ffcec9b994066538215185843d2c50180e42819ffa27659ac55bd2a7c9a844da`。対象文書と範囲を `export/`、操作を `export-ui.zsh`、出力を `offline/cue-b.wav` に残した。

この候補のAppKit窓では、1枠目の候補一覧の右側が文書ビューに重なると両方式で隠れた。今回の操作は表示されている左側で選択した。再現はHostを最大化し、Secondaryの1枠目の候補一覧を開く。修正前の画像は `missing-{juce,reskia}/edit/choose-replacement.png`。後続候補で全幅の表示、Escと右端での選択を照合した。候補一覧の最終合成は段階6で、名前欄の入力文字・選択・キャレットは段階5で追う。[後続の重なり修正](macos-appkit-combo-popup-2026-11-29.md) · [残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
