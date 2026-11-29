# 縦TimelineのReskia描画と横表示をまたぐ編集

2026-11-29。縦Timelineの背景、ルーラー、Music／Clock表示、境界、鍵盤、各列、選択、ドラッグ中の表示と位置線を、既存の描画順を保って一つのReskia CPU描画面へ移した。描画先は `PRODUCER_RESKIA_EDITORS=0/1` で比較できる。描画面はリペイントのクリップと交差する範囲を用いる。座標、ヒット判定、編集、履歴は既存の処理を用いる。子スクロールバーとメニューは共通部品、ウィンドウへの最終出力は段階6で引き続き追う。[縦Timelineの描画入口](../../apps/desktop/src/editors/VerticalSegment.inc#L1011) · [従来の縦表示の統合試験](macos-vertical-segment-08-2026-11-24.md)

通常構成とReskia構成のarm64 Releaseをビルドし、CTestは各159件成功した。A/B試験には同じ署名済みReskia構成を使用した。実行ファイルのSHA-256は `323da68ed9f49069ea9179df3f9313f8e984fc3d98a7a469f0398c6794314d07`。ベースは `d9ecc76d24957baf4ba44a608b47870a14746811`。証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-vertical.e1DQi3/`。候補・入力・描画ソースのSHA-256、起動設定、再現スクリプト、画像、AXと実行ログを置いた。

## 英語・1280 pt・Retina 2倍の統合編集

同じ `Vertical Integration.pro` の別コピーをAppKit窓で開き、StandardツールバーのVerticalで縦表示にした。Tempo列を18 pt広げ、トラックとルーラーの範囲を選び、ルーラーヘッダーからMusic／Clockを往復した。選択色、列の境界、鍵盤の白黒、選択範囲と罫線の順序、ドラッグ中のプレビューを照合した。リサイズとプレビューを含む通常のマウス操作はQuartz入力で行った。

静止時のピアノロールと列の比較領域で、2,913,806／2,916,112画素はRGB各成分の差が4以内。コードどおりの固定色を使う鍵盤や罫線は同じ座標で一致した。グラデーションの丸めと文字・曲線の輪郭に画素差があった。ルーラーの範囲、ノート移動、CC、Wave、Trigger、楽器メニューは同じ操作座標で比較した。画像は `runs/vertical-{juce,reskia}-compare/edit/`、測定範囲と値は `pixel-audit.swift` と `pixels.log` にある。

| 通常操作 | 両方式で確認した保存値 |
| --- | --- |
| ノート移動をEscで取消し、同じ移動を確定 | 取消し後のSGPは入力と全バイト一致。確定はC4・0 tickからD4・768 tick、長さ1,536 tick |
| Expressionを上へドラッグ | 開始2,304→3,072 tick、長さ2,304 tick、値104→80 |
| Music TimeのWaveを上へドラッグ | 2,304→3,072 tick、長さ768 tick、source offset 0、Layer a |
| Triggerを上へドラッグ | 論理位置3,840 tick、物理位置3,863 tick、参照先 `01 Integrated Child` |
| Partの楽器メニューでPiano 2を選択 | PChannel 2、プログラム1 |

横表示へ戻し、5回のUndoとRedoの保存物を編集前後と全バイト照合した。両方式の編集済みSGP同士も全バイト一致し、SHA-256は `a3108eeb9165b73635e96f70f5b02cb6017cb1af8be4dbf681b20d8b55312132`。縦表示に戻して終了し、別プロセスで同じ表示と保存を復元した。

再起動後、Play From Startで鍵盤追従のロール下端と演奏tickが一致した。再生を続けたままPage Turnを選び、演奏tickがロール下端から離れても同じ演奏runが続いた。内蔵出力48 kHzのCore Audio callbackで非ゼロ出力、Wave 24,000 frames、子Segment起動1件、ルーティングと外部callbackの欠落0件を両方式で採取した。Panicで演奏が止まりpeakは0になった。別試験で編集済みの0〜6,144 tickを48 kHz・16-bit・ステレオ各192,000 framesに書き出し、WAVは全バイト一致した。SHA-256は `1b3b3b9fd652ca07e110bba47d6a97ef629bd3a6685baa376bf2c723c0b9b777`。

## 日本語・900 pt・Retina 2倍の列比較

別コピーを両方式で開き、通常操作で横→縦→横を確認した。初期表示は下記のProject／文書で記録した。Projectフォルダーは比較の前後でファイルが一致した。

| 入力 | 縦表示で採取した列 |
| --- | --- |
| S4 IntegrationのEmbedded | ChordMap、SignPost、Chord、Command、Pattern、Band |
| Event Track StudyのSegment1 | グループ1〜32のTempo、TimeSig、Command、Style、Sequence |
| Vertical Parameter | Velocityのカーブ、Sequence |
| Vertical References | Segment Trigger、Script |
| VSEG-05の2種類のVertical Cues | MarkerのPlay／Enter、Lyric、MuteのPChannel列 |
| VSEG-06のSfxAlarm | Waveの波形、Clock形式のEcho Feedback／WetDryMix |

英語900 ptの追加試験で、列のスクロールバーを右端まで動かし、左端で切り取られたSequence列と右端のWave bを照合した。時刻スクロールバーを終端へ動かすと、両方式で表示開始は17,979 tickになった。同じ位置をクリックして `I`、`O` を押すと、カーソル21,819 tickを保って倍率が61→76.25→61 pt／四分音符になり、表示開始は17,979 tickへ戻った。Projectは入力と全バイト一致した。結果は `runs/edge-{juce,reskia}/edit/`。

Reskiaで実行した10プロセスで `Vertical Timeline: Reskia CPU raster` を各1回確認した。同じ縦Timelineの描画面で障害によるJUCEへの切替を示すログは0件だった。コールバック値と実際の描画方式は診断ログ、入力と状態の往復は通常GUIで確認した。日本語900 ptの各列は初期表示の比較まで。ループ境界の追加状態と再生・ズーム中の描画および最終出力の時間は、展開候補で引き継ぐ。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
