# UIF-08-19　Farm Demoの素材あり初期画面

図01を目視し、Farm Demo実機資料の1/39点を照合した。Mac Releaseの1280／900 ptで、配布版のFarmMusicをScript Designerから開き、停止状態で12ルーチンが表示されてCowを試聴できることを確認した。既存の入口を根拠付きの近似として受け入れ、専用窓とその操作は保留した。[照合結果](../../local/evidence/ui-fidelity/UIF-08-19/verification.json)

## 原版の起動直後

O。図01は素材ありで起動した `DirectMusic Farm Demo` の独立窓。採取画像は464×285 px。メニューバーは `File` のみで、タイトルバーに最小化、無効表示の最大化、閉じるがある。左列にオレンジの効果音6個（Cougar、Cow、Rooster、Sheep、Wolf、Alarm）、中央上に緑の背景4個（Night、Predawn、Dawn、End）、中央下に黄緑のBird、右下に赤いAll Stopがある。本文には12ボタンが起動直後から操作できると記載されている。図と本文のSHA-256は調査コミット `4eb821833a48bb37c34deb042c9e6c895f0d994c` と一致した。[原版の本文](../../legacy/windows/docs/analysis/original-gui/ui-14-farm-demo-live.md#ウィンドウとボタン) · [図01](../../legacy/windows/docs/analysis/original-gui/figures/farm-01-initial.jpg)

## Macでの素材の読込と初期状態

D・L。UIF-07-49で照合した配布版 `Tutorial-FinishedProject` の21ファイルと、R7で作成した合成 `Farm Playback Study` の6ファイルを幅ごとに複製した。配布版は編集用の `FarmGameProject.pro` と `FarmMusic.spp` を使う。図01の実行用 `Farm.exe` と `FarmMusic.spt` とは入口とファイル形式が異なる。macOS 15.6.1のRetina 2×で、本体は2560×1656／1800×1656 px。各幅で空のProducerを起動し、Openから配布版Projectを選んだ。[配布版の取得と参照の照合](ui-fidelity-uif-07-49-2026-11-17.md) · [合成素材の成り立ち](reconstruction-r7-farm-2026-11-12.md) · [今回の入力準備](../../local/evidence/ui-fidelity/UIF-08-19/setup.py)

L。Project Treeに参照20件が展開され、`FarmMusic.spp` を開くとProducer本体の子エディターにSource、Routines、Variablesが並んだ。両幅で初期状態は `No primary`、ElapsedとOffsetは0、`PlayFlag` は `<Empty>`。ルーチン一覧は名前順で `dmAllStop` が先頭に選択され、原版の12ボタンに対応する名前が揃った。`Call Routine(s)` は操作可能だった。900 ptでは操作ツールのダブルクリックでTreeから開かなかったため、行を選んでReturnで開いた。Farm専用の独立窓、Fileだけのメニュー、色付きボタンの配置は現行のMacにはない。[1280 ptの初期画面](../../local/evidence/ui-fidelity/UIF-08-19/wide-shipped-script.jpg) · [900 ptの初期画面](../../local/evidence/ui-fidelity/UIF-08-19/narrow-shipped-script.jpg) · [Macアプリのビルド対象](../../apps/desktop/CMakeLists.txt#L1)

## 試聴と保持の判定

L・D。各幅で `dmSfxCow` を1回呼ぶとSecondaryが1件再生され、Primaryは停止のまま維持された。`SfxCow.wvp` の44.1 kHz、16-bit mono、63,868 framesに対し、48 kHz／256 framesのCore Audio callbackではWave出力が69,517 framesで、両幅で一致した。自然終了後にSecondaryは0、出力ピークも0に戻った。合成Projectは6ルーチンを表示し、`dmBGNight` でNightを開始、`dmAllStop` で停止してピーク0へ戻った。配布版と合成Projectの計27ファイルは、両幅の通常終了後もSHA-256と更新時刻が一致した。製品コードの変更はなく、Debug／Releaseの構成・ビルド・CTestは各147件成功した。[素材のRIFFとcallbackの照合コード](../../local/evidence/ui-fidelity/UIF-08-19/verify.py) · [Debug CTest](../../local/evidence/ui-fidelity/UIF-08-19/ctest-debug.log) · [Release CTest](../../local/evidence/ui-fidelity/UIF-08-19/ctest-release.log)

専用窓の外観と起動時のフォーカス、12ボタン個別の操作、原版の録音PCMとの直接比較と音響録音・聴取は保留。次は図02・04・16のTab、Shift+Tab、Spaceを照合する。[次のケース](../plans/macos-original-gui-refinement-plan.md)
