# クラシック共通部品のReskia描画

2026-11-29。第2段階の最初に、既存のクラシックダイアログボタン、ツールバーボタンと標準ボタンのクラシックな枠をReskiaへ接続した。配色、輪郭、SVG、フォントの配置、押下とフォーカスの判定は既存の部品と共有する。試作構成の同じバンドルを `PRODUCER_RESKIA_CONTROLS=0` と `=1` で別起動して比較できる。Reskia描画が失敗した場合は同じ部品をJUCEで描く。[移行計画](../plans/macos-reskia-rendering-migration-plan.md)

## ボタン

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/classic-buttons/`。候補の実行ファイルSHA-256は `3e3bd38a7b01148e0bd31e29f8d5fb9a162c81fefbb1c24895af2e3521918ba0`、 `Capture Notes.sgp` は `be602a8e33c58fd70a12b9d8221a8e984fabeebc3cd65983109c8cd115ab6fe2`。別々の入力コピーを同じ900 ptの条件で開いた。 `input.sha256`、両方式の設定とログを保存した。

- 通常状態の1倍PNG（900×595 px）では差分が1,150 px、そのうち最大チャンネル差が12より大きいものが596 px。差分矩形はx=17〜452、y=28〜70に収まった。アイコン輪郭とボタン文字に画素差があり、非対象のSequence領域は完全一致した。 `toolbar-compare.json` と各方式の `toolbar.png` を参照。
- Retina実機の両方式で、無効な「次の拍で停止」と「MIDIを録音」の状態を確認した。「プロジェクトツリー」ボタンのオン→オフ→オンでパネルが追従した。「新規ファイルの作成」で既定名を解除して空欄にするとOKが無効になる。名前欄からTabを2回送るとチェックボックス、キャンセルへ進み、無効なOKを飛ばした。Reskia側でもキャンセルの点線フォーカス枠を確認し、Spaceで開いていたセグメントへ戻った。両方の文書は開始ファイルと全バイト一致した。
- 試作構成で3種類のReskia描画をログで確認した。通常構成・試作構成ともarm64 Releaseで構築した。CTestは試作159/159、通常の直列再実行159/159。初回の通常構成の並列実行では、デスクトップにリンクしないオフラインの `transport_publication` が `Realtime MIDI sink was not exercised` を1回返した。同テストの単独20回と全件直列の再試験は成功した。

## Propertiesのタブと日本語IME

`ProducerPropertyTabLook` が描くタブの枠、ラベル、選択色、フォーカス点線と、タブ列の境界を同じ試作設定に接続した。既存のラベル幅、タブ順、クリック判定と入力欄のキー配送を使用した。現行の共有クラスを使用するPropertiesが対象。各画面固有のタブは今後の比較で確認する。

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/classic-tabs/`。候補SHA-256は `e85c3d0cd1d1c95f957928f3947a1da141d163b0d4a186c5f2659569198eecf1`。両方式の入力はボタン比較と同じ `Capture Notes.sgp`。両構成をarm64 Releaseで構築し、CTestは各159/159。

900 pt・Retinaの実機で、Propertiesの「情報」→「ループ」→「セグメント」を切り替え、件名、繰り返し回数、名前・開始位置の入力欄が順に表示されることを確認した。名前欄で既存名を選択し、ABCから日本語入力へ切り替え、`nihongo` とSpaceで変換した。両方式で名前欄内に変換中の文字が表示された。2回のEscで読みへ戻る操作と未確定文字の取消しを確認した。改めて入力・変換し、Returnで変換を確定してからもう一度Returnで名前を適用した。日本語入力からABCへ戻し、両方式のSGPを保存した。

保存SHA-256は両方式で `6ded779aa73db68f8ec44fcb4220341d326a047b56b7b052f3b26fc42c276c24`。入力と比較し、4件の音符と5件のCC曲線は該当RIFFチャンクが全バイト一致した。別プロセスでもセグメント名とPropertiesの名前欄に「日本語」が復元された。Reskiaのタブと境界の実行ログ、保存ハッシュ、再起動記録は `classic-tabs/` を参照。独立したOS候補ウィンドウの座標は今回は未確認。Reskia側のログに入力メソッドのmach portに関するメッセージが1件出たが、確認した取消し、確定、保存と再読込は成立した。

## スクロールバー

クラシックな縦・横レール、つまみ、矢印とコンパクトなリスト用レールを試作に接続した。クラシックレールの市松模様は従来と同じ2×2の画像をReskiaで反復する。標準描画を参照していた `ProducerLook` のレールは既存のクラシック外観に揃え、各スクロールバーが使っていたボタン寸法と操作経路を保った。

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/reskia-sequence.s3AFs8/classic-scrollbars/`。候補のSHA-256は `3e29dfa8d1e1bcb12d243a34115b813bb90acc9d3786942891349d72ec7e018a`。900×595 pxの比較PNGから、水平レール2,520 pxと鍵盤レール144 pxの市松模様の領域を切り出した。白とRGB 240が各半数を占め、両方式の全画素が一致した。実機では水平矢印1回で0→704 tick、鍵盤の上矢印1回で表示値52→51。縦つまみのドラッグ後の値68.4257と、水平つまみのドラッグ後の位置9,074.18 tickが一致した。開始ファイルは両方式で全バイト一致を保持した。arm64 Releaseの構築とCTest各159件が成功した。

## コンボボックス

クラシックコンボの枠、矢印、値と選択肢の描画をReskiaへ接続した。標準コンボの枠と矢印にも同じ配色を適用し、既存のラベル、入力欄、クリック処理を使う。

比較候補の実行ファイル SHA-256 は `effb1015a666e316e798f443968e5140c5a835a53e1382d32a4505351e0263e0`。外部作業領域の `classic-combos/` に候補、入力、900×595 pxの画像、ログと比較値を保存した。Snapの矢印と枠、PChannelの矢印と枠の各285 pxが一致した。Snapの表示の差235 pxは文字の範囲内だった。

Retina実機では両方式でSnapをグリッドから「なし」へ変更した。開き直してEscを押すと「なし」を保ち、フォーカスがSnapへ戻った。選択肢からグリッドを選び直せた。Reskia側では選択肢をスクロールでき、Esc後はグリッドを保持した。ログにコンボ本体とリスト項目のReskia描画が記録され、両側の作業コピーは入力と全バイト一致した。arm64 Releaseの通常構成と試作構成でCTest各159件成功。

ボタンを押下したままの画素比較は下の追試を参照。独立したIME候補ウィンドウの位置と各画面固有のタブは継続項目。

## アプリ内メニューと子窓の枠

アプリ内メニューバー、ドロップダウンの背景・項目・外枠、子窓のタイトル帯とボタンをReskiaへ接続した。共通のポップアップにもクラシックな選択色とチェックを適用した。子窓の既存の余白に上・左が明るく下・右が暗い縁を描く。子窓の寸法、前面切替とコマンド処理は既存のWorkspaceを使う。

証拠は `classic-menus-windows/baseline/`。arm64 Release候補の実行ファイル SHA-256 は `daaa7bb3d404eaaab5d064219c17045ce7348a988c5a4ab936febc01d7a5486d`。同一バンドルを `PRODUCER_RESKIA_CONTROLS=0` と `=1` で別々に起動した。入力は `Windows Focus Baseline.pro` とその全参照で、ハッシュは各方式の `before.sha256` にある。最初に試した旧2文書ケースのコピーはSegmentRefのGUIDとファイル名が不整合だったため、照合は上記のProjectで採り直した。

- 900 pt・日本語・Retina実機で両方式とも最初のVelocityを開き、［開く］で同じProject内のEditPositionを加えた。ツールバーの［上下に並べる］で2つの編集窓が表示され、前面のEditPositionは青、背面のVelocityは灰色のタイトル帯になった。
- アプリ内の［ウィンドウ］メニューに2文書が並び、EditPositionにチェックが付いた。Velocityの項目を選ぶとメイン窓のタイトルとTransportの対象がVelocityに変わった。Velocityの最小化で両方がEditPositionに移り、最小化欄から復元するとVelocityに戻った。両方式のフォーカス先も順にVelocityの編集領域、EditPositionのツリー行、Velocityのツリー行で一致した。
- 900×595 pxの子窓表示を `floating.png` に保存した。メニューバー下の罫線900 pxが一致し、文字を含まないタイトル帯の11,500 pxは各色チャンネルの差が最大1だった。実機のログでメニュー背景・項目・外枠、タイトル帯・ボタン・子窓の縁がReskiaで描かれたことを確認した。
- 通常構成と試作構成のarm64 Releaseビルドが成功し、CTestは各159/159。GUI比較後も両Projectの8ファイルが開始時と全バイト一致した。今回は文書の編集保存と音声コールバックの計測を伴わない操作を比較した。

### 日本語IMEの追試

同じ候補で `Capture Notes.sgp` を別々に開き、Propertiesのセグメントの名前を選択して `nihongo`、Space、Space、下矢印を送った。両方式で最初の変換が「日本語」、候補移動後が「にほんご」となり、欄内の変換範囲が表示された。両試行の終了後も入力のSHA-256は一致した。証拠は `classic-menus-windows/ime/`。

アプリ単体の画面取得には独立したmacOSの候補一覧が含まれず、一覧の座標は未確認。再確認には候補一覧とPropertiesを一緒に取得できる画面観測か、実機の目視が必要になる。

### マウス押下中の表示

起動から画面採取までの時間を指定できる診断引数を追加した。試作バンドルのSHA-256は `449b51b6e2dc3da94da5f1c2d72ae0d05b4879ac0e23fe85952f3fab7e93806f`。通常構成と試作構成のarm64 Releaseをビルドし、CTestは各159件成功した。`classic-pressed/` に候補・入力ハッシュ、起動ログ、押下を保持した間の時刻と画像を保存した。[診断引数](building.md#診断引数) · [比較素材の出自](macos-appkit-documents-2026-11-29.md#候補と入力)

900 pt・Retina 2倍・日本語のJUCE窓で、同じProjectの独立コピーを `PRODUCER_RESKIA_CONTROLS=0` と `=1` で開いた。通常状態は既定の `--snapshot` で取得し、押下状態は `--snapshot-delay-ms 16500` を指定して、［重ねて表示］の中心 `(548,126)` を通常GUIで21秒保持した。保存された画像の時刻はどちらもクリック開始の約10.4秒後で、マウスを離す前だった。各コピーの全ファイルは開始時と全バイト一致した。

アプリの1倍画像でボタンを含む22×24 pxを比較した。通常から押下に変わった画素は両方式とも322。押下中の2方式の差は528画素中7画素で、色チャンネルの差は最大1。調べた左端の24画素は完全一致した。`pixel-comparison.json` と `timing.json` を参照。

## macOSの独立した日本語IME候補一覧

仕上げの展開候補の実行ファイルSHA-256は `a932fa9b73fbd87d9c95132de5cd0bd917a824b696bce22aeaa8af1aa61534f2`。JUCE窓・JUCE描画とAppKit窓・Reskia描画を、同じ実行ファイル・900 pt・Retina 2倍で比較した。別々の `Capture Notes.sgp` を開き、Treeからセグメントを選んで浮動Propertiesの名前欄を選択した。macOSの日本語ローマ字入力で `nihongo`、Space、Spaceを送り、「にほんご」が選択された候補一覧を入力欄と一緒に範囲撮影した。撮影操作は非対話なので変換状態を保った。

Propertiesの窓は両方式とも `(507,155,410,410)` pt、OS入力クライアントが返す変換中の矩形は `(568,226,24,12)` pt。独立した候補一覧の表示位置と大きさも一致した。一覧内部の255,730デバイス画素は完全一致し、外周を含む領域の差は各色チャンネル最大6で、周囲のアプリ描画面に現れた。検証後に元の入力ソースABCへ戻し、SGPのSHA-256 `be602a8e33c58fd70a12b9d8221a8e984fabeebc3cd65983109c8cd115ab6fe2` を維持した。

証拠はチェックアウトの `local/reskia-variation-reopen.n7Wv0x/` の `native-ime-juce.KBZ7oY/` と `native-ime-appkit.pKOkad/`。 `ime-candidates.png` に入力欄と候補一覧、同名のJSONに変換中の矩形、 `input-source-*.txt` に入力ソースを記録した。
