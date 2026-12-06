# Segment PropertiesのLoopタブ

2026-11-30。LoopタブのRepeat、Clock Time、Music Timeの枠とチェック・スピンを固定版Reskiaで描画した。11個の数値欄、選択、キャレット、小数入力をAppKitにつなぎ、既存の入力制限・負数警告・編集コマンドと同じ保存処理を使う。試作は `PRODUCER_NATIVE_LOOP_PROPERTIES=1`。見出しの一部、Reset、警告、スクロールの部品は既存経路で、欄の一部が見切れる場合は従来の数値欄を使う。[Loopタブ](../../apps/desktop/src/editors/ProducerProperties.cpp) · [AppKit数値欄](../../apps/desktop/src/appearance/PropertyNumberInput_mac.mm)

## 候補と設定

先行Reskiaの実行ファイルは `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。試作の実行ファイルは `58f2d9b701bbebe313fd42cedceab43597c6d1be3750499ececb6b8f4bac73e8`、arm64 ZIPは `99373a2b1ae362ca214778ad41fe11c8b59c513569c99fb11f5df05ce0f5687e`。候補は空の場所で展開し、`codesign --verify --deep --strict` とarm64を確認した。Releaseの全160 CTestとReskia無効の比較構成159 CTestが成功した。Reskiaの固定コミットは `b7e15639ead362c657bc63224b20539c536ae0b5`、同梱ライブラリは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。

`Transport.pro`（`4414d71e7550c167691c94bc4f043910330fba1773bdfa7a3a95f1fe3d4cfbfd`）と `Transport Proof.sgp`（`ed44bcbf652c67bbc70e2291262071edadd06b65e1ae4c1c5413a70a6908ef86`）の独立コピーを使用した。日本語900 ptの設定は `7e14268088b1bb9fbd8b01e910501baf64ef8f6e2c8cb967db7125bdb094f807`、英語1280 ptは `d701c342551a23431b834fd9ad2c9b3598ea0a7caf1117afef2b2576c5116b27`。物理ディスプレイ2×、浮動PropertiesのLoopタブは391×200 pt。先行と試作でAppKit窓・Reskia部品・エディター・外枠・経路ログを有効にした。Core Audioの機器列挙が応答しないため、両候補で診断用dylib（`c44a72deccb6fa96cff2cbb46620397f5ad3ebe9e2e5cfa4d442b457a794f8d7`）を同じように指定した。[素材の先行試験](reconstruction-gui-clock-loop-2026-11-12.md)

## 画面と入力

試作の途中で、フォーカス移動後に旧peerが専用面と数値欄の前へ戻り、画面から枠と数字が消えた。旧peerがAppKitのコンテナ内だけで前後順を変更できるようにし、専用面と数値欄を外側に載せた。修正後はウィンドウ単体と実際の画面領域を採取し、編集して再描画したときと別起動の数字・枠を確認した。[コンテナと提示](../../apps/desktop/src/sequence/SequenceView_mac.mm) · [AppKit窓への接続](../../apps/desktop/src/appearance/AppKitWindow_mac.mm)

1. `Transport.pro` を開き、浮動PropertiesのLoopを開く。Infiniteを外すとRepeatが0になり、2を入力してReturn、上スピンで3。TabでRepeat→Infinite→Clock Time→Start→End、Shift＋TabでStart→Clock Timeへ戻ることをAXと実入力で確認した。
2. Clock TimeをオフにしてMusic Timeの開始をスピンで小節1→2とし、Undo／Redoした。拍に3を入力した後、Escで1へ戻った。無効になる時刻欄が両方式で入れ替わることを確認した。
3. Clock Timeをオンにして3000.125 msと5000.5 msを確定し、終了欄に `-1` を入力してReturn。警告でOKを押すと終了欄へ戻り、Escで5000.5 msを復元した。日英で同じ操作を行い、保存・別起動でRepeat 3と小数の端点を復元した。

先行・試作の日英4つのSGPは全バイト一致した。SHA-256は `1d5a592eee79c8999d42cd0009564fbec2d71e7fb6ff7bd12abfc4876e8c8dc8`。独立したRIFF検査でMusic Time開始は3,072 tick、Clock Time開始は30,001,250、終了は50,005,000の100 ns単位。Segment長48,384 tickと再生開始3,072 tickは同じ値を保持した。

チェック・スピンのクリック矩形とMusic Time枠の左辺は一致した。AXの数値欄はAppKitで左右の外縁が内側に各1 pt移り、上下は各1 pt広がった。同じクリック位置で選択・編集した。初期の時計欄 `3000` の文字幅は両候補とも物理42 px。試作の輪郭上端は4 px下がった。小数確定時の文字幅は測定領域で先行76 px、試作79 px。タブ内の141,600画素に対し初期のRGB差は英語16,708画素、日本語18,619画素。枠の一辺178画素は差0で、差は文字・ベベル・背景の一部に残る。部位別の記録は `pixels-en.json` と `pixels-ja.json` にある。

0〜3,072 tickのオフラインWAVは48 kHz・16 bitステレオで96,000フレーム。入力と保存後それぞれで先行・試作が一致し、4ファイルのSHA-256は `2d1b9b198474c7726123e64a9e474f9edeffc2e86459639cf46cd5811a12e413`。この範囲の書き出しは単一パス。Clock Timeの折り返しと停止は通常のCore Audioで再試験する。`wav-report.json` と `wav/` に設定・WAV・ログを保管した。

共用の開始時刻欄は同じ候補で日本語900 pt・2×を再試験した。スピン、チェック、Tab／Shift＋Tab、Esc／Return、Undo／Redo、保存と別起動を照合し、画面にStart Bar 3が残ることを確認した。保存SGPは先行試験と同じ `029db4da94e8658a5b53f44826a7c738981433ddfd6ff0d3f40db25955c8fbe3`。AppKitの追加コンテナが影響する共通入力の回帰としてTree改名とLyricの操作も再実行し、IMEの確定・取消し、保存、別起動を確認した。証拠は `tree-rename-tests/properties-peer-container-direct/` と `lyric-native-tests/properties-peer-container/`。[開始時刻の先行記録](macos-juce-retirement-segment-start-2026-11-30.md) · [Tree改名](macos-juce-retirement-tree-input-2026-11-30.md) · [Lyric](macos-juce-retirement-lyric-input-2026-11-30.md)

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/`。候補は `segment-properties-peer-container/`、通常操作は `segment-loop-tests/{reference,candidate}-{en,ja}/{edit,reopened}/`、編集後に各画面が残る比較は `segment-loop-tests/candidate-en-visual/visual/`。開始時刻の再試験は `segment-loop-start-regression/`。Core Audio実機は機器列挙を通常どおり完了できる環境で照合する。

## 数値欄の見切れとサーフェス障害

候補 `6a528d8bc957ac5b2536f9009eaeffe9eec7969b0cc14f3d50e60153f0a890b5`、ZIP `240098664a3d1afe91213e6f234f0810b552de41c2810e83024f87917264844f` は、Loopの数値欄をそれぞれ可視領域でクリップした。部分表示でもAppKitの欄と同じ座標を使う。物理ディスプレイを2×から1×へ変更して英語1280 ptで一連の編集、保存・別起動を実行した。先行候補との保存SGPは `1d5a592eee79c8999d42cd0009564fbec2d71e7fb6ff7bd12abfc4876e8c8dc8` で一致した。終了時に同じディスプレイを2×へ戻した。

2×に戻し、Resetを押した後に保存した。先行・試作のSGPは `9abbb5d8895df537d2a7d968cc4039502e36913c255aa7e0f4ede0e3e4799852` で一致し、Undo後は変更前と全バイト一致した。不正な小数を入力してエラーを表示し、38 ptスクロールした。Clock Time欄は上部のタブに重ならずに切れ、上へ戻してEscした後の保存値を保持した。

`PRODUCER_SEQUENCE_SURFACE_FAILURE=initial` でLoopを開いた直後にAppKitの状態表示を撮影し、Reskiaが再描画した後でRepeat 4を確定・保存した。別実行で `resize` を指定し、391×200 ptから446×228 ptに拡大した。ログで失敗時の前フレーム保持と再作成後の提示を確認した。両方の復帰後に保存したSGPは `9de5e0926e161afc1be6b11d7e6dbf6b6d4a77eb09b676c3c05c40ad2af0b62d` で一致した。Releaseの全160 CTestと展開候補の署名を確認した。証拠は `segment-loop-contained-tests/display.log` と、同フォルダー内の先行・試作の作業コピー、`candidate-en-initial-failure/`、`candidate-en-resize-failure/`。

浮動Propertiesの診断PNGは `2b8b82cc59ac0a83ad912fbc1ec7f6dfe5cb333e601c032a40532de30c1d69c4`、ZIP `9f18302216bcc6e6c3951d87af4a8e0dbff0eeef6833b21235e4e705c52dcbb4` で試験した。`--snapshot-properties` と `--snapshot-delay-ms 5600` を指定し、通常操作でLoopタブを開いた。AppKitのコンテンツの採取で、専用Reskia面と数値欄を同じ位置に出力した。782×344 pxのPNGは `4f1bdd9b5155390dfb66750c1e6ed7bb7bf5f2458ec74c10d61daa376f33392c`。証拠は `segment-loop-contained-tests/candidate-en/diagnostic/`。[診断PNGの入口](../../apps/desktop/src/Main.cpp) · [AppKitでの採取](../../apps/desktop/src/appearance/AppKitWindow_mac.mm)

## 標準Reskia Releaseへの切替

`PRODUCER_NATIVE_LOOP_PROPERTIES` を削除し、Loopの枠・チェック・スピンと数値欄を特別な起動設定なしで専用経路に載せた。標準Reskia構成で従来のグループ枠をコンパイル対象から外し、チェックとスピンの旧描画、既存の数値入力欄の表示を無効にした。編集とTab移動はクリップの可視範囲に追従する。数値の編集・履歴を支えるホストと見出しの一部、Reset、警告、スクロールバーは移行対象として残る。

展開候補 `782636ddd6a9997e3dc7fa4b3ebfbd32b70071b6246ddb9e7011b366c4d7166a`、ad hoc署名arm64 ZIP `a9e4869b034ae285f1d609bc551415080e66adeb81b249e86608cd55af5ebbad`。標準Releaseの全160 CTest、比較構成の全159 CTest、展開候補の署名を確認した。Loop専用の環境変数を指定せず、日本語900 pt・英語1280 ptの2×と英語1280 ptの1×で編集・保存・別起動、2×でResetとスクロールを再試験した。保存したSGPは先行候補と一致した。診断PNGは試作のハッシュと一致した。初回とリサイズの強制失敗で、再描画後の編集と保存が復帰した。従来の窓ホストでもLoopを通常操作で開き、専用経路の数値欄の表示を確認した。証拠は `segment-loop-standard/`、`segment-loop-standard-tests/`、`segment-loop-standard-1x-tests/`。

同候補のバンドル実行ファイルで `otool -L` を採取した。未stripのシンボルには `juce::Graphics::fillAll`、`juce::PopupMenu::showMenuAsync`、`juce::GenericAudioProcessorEditor` が残る。`segment-loop-standard/app-otool.txt` と `remaining-juce-symbols.txt` に照合を保存した。
