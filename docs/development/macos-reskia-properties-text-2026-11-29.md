# Propertiesの単行入力をReskiaで描画

2026-11-29。Propertiesの共通行と時刻の数値欄の描画先を切り替えた。既存のビュー階層の描画をReskiaのクリップ済みサーフェスに渡し、本文、選択、キャレット、IME変換中の下線を描く。文字整形、編集・履歴、Tab順、アクセシビリティ、IMEが参照する座標は既存の入力処理を使う。サーフェス内の既存Reskia部品も同じ描画先に渡す。比較には同一候補で `PRODUCER_RESKIA_CONTROLS=0/1` を使用した。[描画入口](../../apps/desktop/src/appearance/ProducerLook.cpp#L215) · [共通行と時刻欄](../../apps/desktop/src/editors/ProducerProperties.cpp#L588)

通常構成とReskia構成のarm64 ReleaseでCTestは各159件成功した。署名済み候補の実行ファイルのSHA-256は `8dc30e349cfcbe01af33a6f17040f6a6e27779db29a3227007f1b0a4d6424a65`。ベースは `d9ecc76d24957baf4ba44a608b47870a14746811`。素材と候補・ソースのハッシュ、設定、画像、AX、実行ログと再現スクリプトは `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-text-editor.v1y38F/` にある。比較は日本語900 ptのメインウィンドウ、同じ位置のAppKit浮動Properties、Retina 2倍で行った。

## 確定・取消しとキャレット

`Start Length Proof.pro` の独立コピーで「セグメント」を開いた。種類は通常の名前欄とStartのBar／Beatの数値欄。Barを選択した状態からTabでBeatへ進み、値2を入力してEscで1に戻した。Barは2から3へ変更してReturnで確定し、メインウィンドウを前面にしてUndoで2、Redoで3を確認した。保存した `Segment1.sgp` は全バイト一致し、独立のRIFF解析で開始位置は6,144 tick。再起動後もBar 3、Beat 1を確認した。SHA-256は `029db4da94e8658a5b53f44826a7c738981433ddfd6ff0d3f40db25955c8fbe3`。

数値欄の選択解除後を12枚の画面画像として採取し、キャレット点滅の位置と高さを照合した。欄を含む切り出し内で両方式ともx=22〜25の4デバイス画素幅で、点灯と消灯の間に縦19画素が変化した。名前欄のCommand＋Aと矢印・Shift＋矢印の選択解除、Shiftによる1文字選択も同じだった。字の輪郭には画素差がある。結果は `text-pixels.log`、`caret-pixels.log` と `runs/props-*-caret/` にある。

同じ数値欄で描画面生成を強制的に失敗させ、JUCEへ切り替わったことを `Text editor content: using JUCE after Reskia failure: test surface failure` で確認した。編集・取消し・Undo／Redoと保存を再実行し、通常試験と全バイト一致した。強制設定を外して別プロセスで開くとReskia描画に復帰し、保存値を復元した。通常候補の実行ログには `Text editor content: Reskia CPU raster` があり、対象欄の描画面失敗は記録されていない。

## 日本語IMEと別起動

`Capture Notes.sgp` の独立コピーを開き、名前欄でローマ字 `nihongo`、Spaceを2回送った。「にほんご」の変換表示と下線、OSの独立候補一覧を一緒に撮影した。IMEへ渡された座標は両方式とも `(565,226,24,12)` pt。候補一覧内部255,460画素のRGB各成分の最大差は2で、選択行と配置を照合した。

Escを2回送ると入力欄の変換が消え、保存ファイルは入力と一致した。再度入力し、Returnで変換を確定し、もう一度Returnで名前を適用して保存した。両SGPは全バイト一致し、別プロセスのPropertiesでも「日本語」が復元された。SHA-256は `6ded779aa73db68f8ec44fcb4220341d326a047b56b7b052f3b26fc42c276c24`。入力ソースは両試行後に開始時のABCへ戻した。証拠は `runs/ime-{juce,reskia}/` と `text-pixels.log` にある。[従来のIME候補の照合](macos-reskia-controls-2026-11-29.md#macosの独立した日本語ime候補一覧)

今回の受入はこの2種類の編集欄。ほかの数値欄、長い文字列でのスクロール、無効と読み取り専用、英語UI、Script Source・Help検索・Tree改名、クリップボード操作と最終提示は台帳で追う。次は複数行Script Sourceへ同じ描画切替を適用し、改行・スクロール・Undoとフォーカス復帰を比較する。[残存描画台帳](macos-reskia-remaining-rendering-inventory-2026-11-29.md)
