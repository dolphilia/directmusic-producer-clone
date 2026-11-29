# 埋め込み選択一覧と同じプロセスでの描画復帰

Add Parameterの選択一覧を開き、親ダイアログの描画、候補の押下と確定・取消し、下にあるボタンとの重なり、フォーカスの復帰を比較した。英語1280 pt・Retina 2倍で `PRODUCER_APPKIT_WINDOWS=1` と共通部品・エディターのReskiaを有効にし、`PRODUCER_APPKIT_RESKIA_FRAME=0/1` で最終提示を切り替えた。確認した展開候補の実行ファイルSHA-256は `f18a7de931b3653691aae9d05e14d7a4c116e18f4c254c9405a135c986c10d66`。入力は試行ごとに複製した。[Add Parameterの一覧設定](../../apps/desktop/src/editors/AddParameterDialog.h#L69) · [埋め込みと独立窓の判定](../../apps/desktop/src/appearance/ProducerLook.cpp#L735)

## Velocity GainとEchoの選択

- `Param Proof.pro` のVelocity行からAdd New Parameterを開いた。DMOsでは既存のWaves ReverbのInGainが無効になり、Toolsに切り替えるとVelocity Gainの1行が開いた。両方式で行の位置と寸法は `600,552,275,13` pt、開く前後でウィンドウIDの集合は同じだった。Escとクリック確定でParameter欄にフォーカスが戻った。外側のCancelでTimelineに戻るとProjectは入力と一致した。OKから保存、UndoとRedo、別起動まで確認し、保存SGPのSHA-256は両方式とも従来と同じ `90674b1cdedf02d7c886448e555459634ad084a56af6bfc95be51e7409828f24` だった。[前回のVelocity追加](macos-reskia-reference-dialogs-2026-11-29.md#parameter-controlの追加)
- WGUI-16-05のSfxAlarmを含む `Case.pro` で、EchoのWetDryMixとFeedbackの2行を開いた。ウィンドウIDは増えなかった。Downの後のEscではWetDryMixを保持し、DownとReturnでFeedbackを選び、Parameter欄へフォーカスが戻った。外側のCancelでProject全体が入力と一致した。各対象が1件または2件のため、長い一覧のスクロールはTrack Groupの代表例で扱う。[Echo表示の既存比較](macos-reskia-timeline-event-tracks-2026-11-29.md)

全体の画像とAX、ウィンドウの位置、操作スクリプトは外部ディスクの `scratch/reskia-embedded-choice.dlQKzb/live/` にある。Velocity Gainの一覧16,620画素とEchoの一覧31,024画素は両方式でそれぞれ全数一致した。ダイアログの背景・文字・罫線を含む比較は `dialog-pixels.txt`、一覧の比較は `list-pixels.txt`、実機でのウィンドウIDと行座標は各試行の `*.windows.json` と `*.ax.txt` に残した。

## AppKitバッキングの一時的な失敗

`PRODUCER_RESKIA_TEST_FRAME_FAILURE_ONCE=1` を設定すると、AppKitバッキング用のReskia描画面の作成が最初の一回だけ失敗する。JUCE経路へ明示的に戻った後、次に作成できたReskiaバッキングを記録する。既存の継続的な強制失敗は `PRODUCER_RESKIA_TEST_SURFACE_FAILURE=1` で再現できる。[描画面の一時的な強制失敗](../../apps/desktop/src/appearance/ReskiaRaster.cpp#L458) · [復帰ログ](../../apps/desktop/src/appearance/ProducerLook.cpp#L50)

通常構成とReskia構成のarm64 Releaseで各159件のCTestが成功した。修正済みZIPを別ディレクトリへ展開して署名・arm64・Reskia同梱を確認した実行ファイルのSHA-256は `3760b240a7f47de1bf5d3e0a4788453194e8a8b7a4c512022eb1b4ec6e824874`。通常起動と一時的な強制失敗を別コピーで比較した。失敗、Reskiaのバッキング再作成、実際のReskia描画、Add Parameterの表示が一つの起動ログに順に残った。同じプロセスでVelocity Gainを追加し、Undo／Redoと保存を確認した。通常起動と復帰後のSGPは全バイト一致し、別起動でも同じSegmentと保存ファイルを確認した。証拠は `final.sha256`、`recovery-events.txt`、`live/{normal,recovered}/param-1/`。

通常起動と復帰後に保存した両方のProjectを別起動し、Play From Startで再生した。48 kHzの内蔵出力で各384,000 DLSフレームと372,000非ゼロフレームを処理し、レンダー期限超過と外部コールバック欠落は0件、自然終了後のピークは0だった。別のオフライン実行で0〜6,144 tickの範囲WAVが全バイト一致し、SHA-256は `c4201a7d5e96715a95cb408da027a586328c6b8858a14a9e774599ebe7cd93b4`。証拠は `audio.log` と `live/{normal,recovered}/audio/`。

## Track Groupの32件の一覧

同じ修正済み候補で、Velocity Gainを追加済みの `Param Proof.pro` を複製した。Velocity行にF11で浮動Propertiesを開き、親窓内のTrack Group一覧を表示した。一覧を開く前後でウィンドウIDは同じだった。125 ms間隔のホイール入力で下端まで移動し、両方式でAXの行24〜32とその位置が一致した。EscでGroup 1を保持し、再度開いて26をクリックするとフォーカスがTrack Group欄へ戻った。保存、Undo／Redo、別起動で26を照合した。保存SGPのSHA-256は両方式で `e01197609f7205ae47333f28ac25dbd6d10645d2d725102f03f2bf1e9f43595b`。変更は対象トラックの `trkh` のグループマスクが `0x00000001` から `0x02000000` に変わった2バイトだった。[Track Groupの一覧](../../apps/desktop/src/editors/ProducerProperties.cpp#L5176)

42 ms間隔の試行では、CoreGraphics側が行24〜32、Reskia側が行13〜24まで到達した。短い間隔での差の再現性は引き続き確認する。125 ms間隔で採取したReskiaの98×176 pxの部分ラスタは60件でp95が0.397 ms。これは描画処理の時間で、ホイール入力から画面更新までの時間は別途計測する。証拠は `group-acceptance.txt`、`live/group-*/` と `live/group-fast-*/`。

## macOSのファイルを開くパネル

同じ展開候補で、`Param Proof.pro` からCommand＋Oを押すとmacOSの「Open Producer document」が出た。両方式でパネルの位置と大きさは `560,159,800,448` pt。Escで閉じるとVelocity Arrangementとメイン窓のキー状態を復元した。開き直して「フォルダへ移動」から別の作業コピーの `Count Study.pro` を選び、Treeを展開してSix Eightを開いた。両方式の開き終えたメイン窓のキー状態とSegmentを確認し、両Projectのファイルは入力と一致した。証拠は `live/panel-{0,1}/`。[Openの実装](../../apps/desktop/src/Main.cpp#L11489) · [macOSのファイルパネル](../../third_party/JUCE/modules/juce_gui_basics/native/juce_FileChooser_mac.mm#L81)
