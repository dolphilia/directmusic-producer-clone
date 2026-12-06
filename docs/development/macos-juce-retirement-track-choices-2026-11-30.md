# Add New Tracksの一覧とフォーカス枠

2026-11-30。Add New Tracksの17行、空白、ベベル、選択背景、フォーカスの点線を標準Reskia Releaseの専用 `NSView` に移した。既存の一覧モデルと編集コマンドが、範囲の伸縮、クリック、キー、AX、文書へのトラック追加を処理する。標準ビルドの一覧はJUCEの行・背景・枠を描かず、試作用の一覧切替を使わずに専用面へ入る。OKとCancel、モーダル窓、入力とAXのJUCEホストは後続の共通部品・外枠の対象。[一覧のホスト](../../apps/desktop/src/editors/SegmentCreation.cpp) · [行とフォーカス枠の描画](../../apps/desktop/src/appearance/ChoiceListPaint.cpp)

## 候補・素材・起動

先行候補は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。試作 `a1205e80…` で範囲選択と保存を照合し、白のフォーカス点線とBoundaryメニューの重ね順を反映した `21ec673d2452fc6acd687a3db78a45584157d7404c005d85da708d2582d77fb0`（ZIP `6341346f8d8942426de8f8383b296ca671a7dd161d2f8a6769b47c8c9dc22732`）で日英2×と初回作成失敗を照合した。その後に診断PNGの入口を加え、一覧のサーフェスが作れない場合に残っていたJUCEのViewport背景を除去した。照合候補は `fb3285ad06a73347ca754872b16d81e393f035c78915d4fd9f4fa9a47a0416f6`。ad hoc署名arm64 ZIP `a4f561ebf6dfbe624dcc053b90717a53df43d4c52be6b03363083f74dab3154d` を空の場所に展開し、署名と標準Release全160 CTestを確認した。先のReskiaなしの比較構成は159 CTestが成功した。`ChoiceListPaint.cpp.o` のコンパイル依存と未stripシンボルのJUCE参照は0件。

`UIF-07-01` のProject2を候補・条件ごとに複製した。Projectは `873610bd2142c54799a8091c1280c5160813966f3d82e42d3bde91ccc7034d09`、Segment1は `be3c48c29a043cc543223753883bddd99d9ae33ad85b20d73511d80c03cb8468`、Segment2は `45490cfd4bcb677a4efafc65e85ccec47e4414af90dae0118a5406a1a5c6727a`。AppKit窓・外枠とReskia部品・エディターを有効にし、英語1280 pt・日本語900 ptの2×で起動した。英語の入力設定は `392c993607ce41fa92bd6143e517144c077777987e886e4b46cda648fe05251a`、日本語は `2bbb65eb0791a16225ce52971d6db0381974108c84b46e86f5f83fe59186f2ed`。Core Audioの機器列挙が応答しないため、機器照会を省く外部診断条件を両候補に適用した。[素材の来歴と操作の基準](ui-fidelity-uif-07-01-2026-11-16.md) · [行だけを載せた先行試作](macos-juce-retirement-common-controls-2026-11-30.md)

## 通常操作と保存

1. TreeのSegment1の文書を開き、Command＋Shift＋TでAdd New Tracksを表示する。BandからWaveまで17行があり、最初はBandが選択される。
2. Grooveをクリックし、Shift＋↓を3回押してGroove、Lyric、Marker、Muteの4行を選ぶ。Shift＋↑でMuteを外し、Shift＋↓で復元する。一覧からTabでOK、Cancelへ移る。Escで閉じ、Project一式のハッシュと追加前のTimelineを照合する。
3. 同じショートカットから再度開き、4行を選んでReturn。Timelineの4行を確認し、Undoで消え、Redoで復元することを照合する。Command＋Sで保存し、別プロセスで同じ作業コピーを開いて4行を照合する。ダイアログを閉じた直後に専用のAX要素を指すフォーカスは先行・試作で取得できず、再オープン・Undo・Redoのキー入力で文書への復帰を確認した。

日英の先行・試作と試作の失敗復旧後で、保存SGPは全バイト一致した。SHA-256は `76586a34aeab83a394c28ad39899743ebb7219f45a46d5901a77dd002f2e2f12`。RIFFを別実装で確認し、既存6トラックと他のチャンクは入力と一致し、Group 1の空トラック4件が末尾に280バイト追加された。現在の試験は既存Segmentからの入口で実施した。新規Segmentの初回、ルーラーのコンテキストメニュー入口、Command＋クリックで離れた行を保つ操作は追加で照合する。

0〜6144 tickの編集前と編集後のWAVは先行・試作とも48 kHz、194,283フレームで非無音。4本のSHA-256は `8d6f3d06558f580a7ddbc349f476655a3fb1948e26d9ced5eedf90ba2f8b73b5`。実機のCore Audioは本項では機器照会を省かずに起動できる環境で再試験する。保存とオフラインWAVの証拠は `verified-riff.json`、`wav/comparison.json`。

## 配置・画素と描画経路

英語2×で先行と試作のAX座標は一致した。310×294 ptの窓、17行各12 pt、GrooveからMuteまでの選択の背景色と、白いフォーカス点線の場所を照合した。試作 `21ec673d…` の `four.png` は `1ff463ab4f6a7c02e7a7ef2cd85207794584d64ed3610c52ebba3bc624239d31`。選択中の一覧の172,200画素中、RGBが変わったのは11,795画素。Parameter Control Trackの幅は218→220 px。配置・選択の測定と文字輪郭の差は `pixels-en.json` に記録した。

先行の通常ログには `New track choice rows` と `Choice list frames and focus` が出た。試作の同じダイアログではどちらも0件。照合候補の `--snapshot-track-choices` では、AppKitのコンテンツから専用面の17行とBandの初期選択を620×532 pxのPNGに採取した。SHA-256は `4a1b989406806d5de238c8b9d6abd73c6ad2849a24f42c33f80590a1267118c0`。

同じ候補で `PRODUCER_TRACK_CHOICES_SURFACE_FAILURE=initial` を設定し、AppKitの状態表示を採取した。SHA-256は `215cac2a56c7211fa3ef8a42b9e99f404640e49c2ff38b89e3ed4cec626caf5b`。専用面が戻ったあとに通常の4行選択、Esc、確定、Undo／Redoと保存まで実施した。

証拠のルートは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。候補はハッシュごとの `track-choices-native/`、`track-choices-checked/`、`track-choices-diagnostic/`、`track-choices-standard/`。操作と比較は `track-choices-retirement-tests/` の `probe.zsh`、`actions.zsh`、`measure.swift`、各条件のAX・PNG・ログ・保存ハッシュに記録した。最後の比較条件は `accepted-*.path`。

## 次のPChannel一覧

同じ先行候補の英語1280 pt・2×で `Container ToolGraph Proof.pro` の `Velocity Order.tgp` から左下のInsert PChannel Groupを開いた。ダイアログのタイトルは `Velocity Order Insert PChannel Group`。空一覧のPNGは `6278510d2d24347972e1cae12fa74d962bef3be838a0fb68ebbc44c3464d1136`、Add Next 16後のPNGは `357d0ad32aadacad32cb5d11370b21fafd7e88bcd67521331f32df6147babc09`。一覧の下端にPChannel 17と、次に追加できる18を確認した。Escで戻り、Projectを含む5ファイルは全バイト一致した。証拠は `document-info-tests/reference-en-toolgraph-pchannel-baseline/pchannel/`。[ProjectとTGPのハッシュ](macos-juce-retirement-document-info-2026-11-30.md#候補と素材)

別コピーで、ブロック追加後にPChannel 10の行をクリックし、Homeで先頭の2、Endで末尾の17を表示した。数値欄へ占有済みの1を入れるとAddが無効になった。上下端と無効の画像は `top-screen.png`、`end-screen.png`、`occupied-screen.png`、証拠の場所は `document-info-tests/reference-en-toolgraph-pchannel-scroll-baseline/pchannel/`。Escの前後で5ファイルのバイト列を維持した。次は同じ手順を標準の専用ビューに接続して比較し、Groupを確定して保存と別起動まで確認する。
