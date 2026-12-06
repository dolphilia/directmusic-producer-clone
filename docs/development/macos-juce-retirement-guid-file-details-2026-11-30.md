# Edit GUIDとFile Detailsの読み取り専用欄

2026-11-30。Segment InfoとDLS Wave Infoの `Edit GUID`、SegmentとContainerメンバーのFile Detailsのパス欄を、選択できるAppKitの読み取り専用フィールドに接続した。GUIDの作成と確定、参照更新、File Detailsのメタデータは既存の処理を使う。比較基準は `816576dfed04b9fbd6d2d6b5c42e47a623a597e273bb0cb3077d8e96d8ffbf8c`。候補は空の場所に展開したアドホック署名済みarm64で、`codesign --verify --strict --deep` を実行した。英語1280 pt・2×、AppKit窓と共通部品・エディターのReskiaを有効化し、候補だけ `PRODUCER_NATIVE_GUID_FIELD=1` または `PRODUCER_NATIVE_FILE_PATH=1` を加えた。[共通AppKit入力](../../apps/desktop/src/appearance/ClassicTextInput_mac.mm) · [File Details](../../apps/desktop/src/editors/FilePropertyDetails.h)

## Segment Info

`Identity Proof.pro`（`441ba13044dee9407384981a103498f93a79d5b589102c393a197cc8bc057795`）と `Target.sgp`（`8dc8fc4901ad11ee2dbe7e26375e24f3315652b1d33d17c3616797122604f277`）を複製し、TreeからTargetを開いた。F11からInfoを選び、Edit GUIDの初期値を選択した。最初はOKが無効、Create New GUIDの後に有効になり、Escで取り消すと再度開いた欄に元の値が出た。別の新規GUIDを確定し、保存・Undo／Redo・別起動を照合した。候補の展開実行ファイルは `d672ca74b178c4c72b8315bf89cf624b95355fb8c67a2575b5dec0507aac306c`、ZIPは `aca12e07a6e461360bcbbb68a4eed119cb7531c333836e3d5d1854c3c9e6f43c`。

独立したRIFFとProjectの読取りで、TargetのID、ProjectのファイルID、CueのSegmentRef、Linksの参照が同じ新規GUIDへ更新され、埋め込みコピーのGUID `b48007ca-1857-4050-a721-34d9b72ff2a8` を保持していた。候補の新規値は `37489d0e-0a03-4581-9bdf-9f9d1a0f4890`。Undo後の3文書は素材と全バイト一致し、保存・Redo後の可変GUIDを正規化した3文書も両候補と素材で一致した。0〜4608 tickの範囲WAVは候補別・編集前後の4本とも48 kHz・144,000フレーム、SHA-256は `af3cf3e2d5ee61b752d7cd1706dceab1a5450fcfa52f8e32f5d91463db7c53b0`。[従来のGUID比較](macos-reskia-vertical-ime-integration-2026-11-30.md#edit-guidの取消し確定参照更新)

## File Details

`Meter Study.pro`（`2982530e0393ae8782d2876951881ecf01888cc9ba63c1da25a67c9c76782641`）の `Meter Sequence.sgp`（`182b3f89fd2fc4a24424d761df792149d21b3db29d4e394b14b0206495629230`）をTreeで選び、F11を押した。DesignでFileを選択してコピーし、Deleteと文字入力後も実ファイルへのパスを取得できた。Designのサイズは両候補が1,268バイト。Runtimeで `../RuntimeFiles/Meter Sequence.sgt` を選択・コピーし、存在しないファイルの日時とサイズが `<Unknown>` と出ることを確認した。Designに戻ると元のパスを再び選択できた。

`Container ToolGraph Proof.pro`（`6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a`）では `Showcase.cop` を開き、参照行のダイアログを閉じてTreeから参照 `Alias Arrangement` のFile Detailsを開いた。パスの選択とコピーが同じ参照先へ到達し、サイズ2,718バイトと操作前後の全ファイルハッシュが一致した。設定は `d7fb1bcaf4e1160a690f6835d86c18472f4738686ca99ab9528cc8da8d6b6277`。実行ファイル `6245d24d492f00c5af8043cb5c1bb4a8a259856e541ded7b2e480b43c330544f`、ZIP `6f787321ca0ab50df4499c3117af4804ccc88409be451cf21c80c0447364df0b`。読み取りだけの操作として両Projectの入力・終了時のハッシュが一致した。クリップボードは試験前へ復元した。

タブの位置は同一で、FileのAX外縁は `(955, 216, 330, 21)` ptから `(954, 215, 332, 23)` pt。先行候補はAX選択範囲から文字列を取得する。試作のAppKit欄は値も公開する。初回候補ではRuntimeの選択幅とベベルに目視差があり、同じ33,300画素の領域で選択時14,090画素のRGBに差があった。文字幅とベベルを調整した後継候補 `e1abc668…` を構成した。初回候補の画像・比較値と後継候補の画像を分けて保存する。

## DLS Waveと再試験

`S3 Study.pro`（`ad15c812c865508475014791d3106c0fd9d23d7933a2282d6b71507d8a80f3c3`）の `S3 Collection.dlp`（`ee1e6cc4be192ff71fc58301d8bc4a27aa5fd2dd342757016d37202f41c3637f`）をTreeで展開し、Wavesの330 Hz行を右クリックしてProperties → Info → Edit GUIDへ進んだ。生成値を選択したままEscを押すとダイアログが残る問題を再現し、AppKitのキー操作を既存のCancel／OKへ接続した。展開候補 `c803d0c00599cd7a700bb46166b15717d905d27ca1ce2096aad773b36f944f98`（ZIP `6404dfa9caf394522242f33ed387df15cebc92752d360a8015814855c3c0ed81`）でEsc後に奥のPropertiesが前面へ戻り、DLPを含む素材のハッシュが一致した。別の生成値 `57942634-5103-4e06-8476-3df95ff6bb52` の保存、Undoでの入力DLPとの全バイト一致、Redoとの比較まで確認した。

通常の別起動は、ウィンドウを作る前のCore Audioデバイス初期化で停止した。サンプルでは `HALSystem::InitializeDevices` からmacOSとの応答待ちに入っており、システム側のCore Audioログにもクライアントの応答の遅れが出ていた。音声デバイスなしを返すプロセス内の診断ライブラリで、署名済み試作を起動して画面と保存を追試した。[診断ライブラリのハッシュと条件](macos-juce-retirement-warnings-2026-11-30.md#単一ボタンの提示の追試)

組版とベベルを調整した展開実行ファイル `a3fec159e5e3231504a78df6147f404916ee7e2295e4053bfec7215b0c24b34b`、ZIP `f1012bcc631d255c1c080633006b9e648576a96d5ace43b24ba2ec805ec4a9f2` で、SegmentとDLS WaveのGUIDの選択・生成・Esc・保存・Undo／Redo・別起動を再実行した。DLSでは先頭WaveのGUID 16バイトがオフセット96,714にあり、変更値以外のDLPが入力と全バイト一致した。File DetailsのSegmentのDesign／RuntimeとContainer参照のコピーも再試験した。33,300画素の領域でRuntimeのRGB差は選択前3,656画素、選択中9,951画素。クリック領域と状態をAX・スクリーンショットで記録した。DLS Waveの0〜3072 tickの範囲WAVは両候補の変更前後4本が48 kHz・96,000フレーム、SHA-256 `a5ef9181803b52082e9f411d4759f5d40fa54911419987ae2b9f9f7793b48724`。音声デバイスが応答する環境で、Cueから参照の発火、HostからDLSの再演奏を確認する。

証拠は `/Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/` の `guid-native-tests/`、`dls-guid-native-tests/`、`file-details-native-tests/`、および `native-guid-value-preview/`、`native-file-details/`、`native-lyric-guid-keys/`、`native-readonly-styled/`、`native-input-appearance-fixed/`。`materials.sha256`、AXとPNG、`comparison.json`、固定範囲の `wav/*comparison.json`、別起動のログ、`final-pixels.json`を保存した。停止した起動のスタックは `lyric-native-tests/launch-sample.txt`。各Reskia有効候補でReleaseの全160 CTestが成功した。

## Edit GUIDの読み取り専用欄を標準化

`PRODUCER_NATIVE_GUID_FIELD` を削除した。標準Reskia Releaseでは通常のEdit GUIDからAppKitの選択可能な読み取り専用欄と、ベベルを描くReskiaの専用NSViewを表示する。欄とボタンのTab移動を接続し、ダイアログを閉じたら元の `Edit GUID` へフォーカスを戻す。現在のJUCEダイアログはタイトル・ラベル・3ボタン、モーダル管理、読み取り専用欄の位置を供給する。AppKit欄を接続できない場合に旧欄を表示する経路も引き続き台帳で追う。[Edit GUIDの接続](../../apps/desktop/src/editors/ProducerProperties.cpp)

展開候補 `b6cc3695fe5b548f9f9b51a5585c28dfb9cc1e161f77dcb841a04bb72ce12e31`、ad hoc署名arm64 ZIP `cdce163eb114a1bd75218a709ac2b82d881b020552eb95bbe6127512ef315c6b`。空の場所に展開して署名とarm64、標準Releaseの全160 CTest、比較構成の全159 CTestを確認した。先行候補 `816576df…` と上記のProjectを使い、英語1280 pt・2×、機器列挙を省いた同条件で比較した。

`Identity Proof.pro` のTargetで旧値を選択し、TabでCreate New GUID、Shift＋Tabで欄へ戻した。生成前の無効なOKと生成後の有効状態、Escの後に元のボタンへ復帰することを確認した。再び開くと元の値を表示した。生成値 `630b770b-dd48-4685-b685-f79438e9f9aa` を確定・保存し、Undo、Redoと別起動を確認した。独立検査でTargetと参照の更新、埋め込みコピーの保持を確認し、生成GUIDを正規化したSGPとCOPは先行と一致した。Redo後のTargetは `81da8a199db190f35fcddef8c7b0ed74ac494c6a27ef77cfa21689deee635ded`。

両候補のダイアログは350×154 ptで、3ボタンのクリック領域は一致した。GUID欄のAX境界は280×22 ptから282×24 ptへ四辺が1 ptずつ広がり、中心は同じ。2×のGUID欄27,072画素のRGB差は通常14,087画素、選択中24,294画素。比較に使ったボタン帯では差が0画素だった。標準候補の通常PNGは `9c7d96729df400fe78384b90dd6ccccb831a76699b4ca6c19047328427233091`、選択PNGは `bcb97cbfb7b0207c7785fc188c05598719a120b652b8d643e3a7c5236b23d56c`。証拠は `segment-guid-field-standard/`、`guid-native-tests/part-candidate-standard-direct/`、`candidate-standard-comparison.json` と `standard-{initial,selected}-pixels.json`。

`S3 Study.pro` のDLS Waveの330 Hz行からも、生成値の選択、Esc、元のPropertiesのボタンへの復帰、確定、保存・Undo／Redo、別起動を確認した。取消し後の全入力ハッシュとUndo後のDLPは入力と一致した。確定した `6b298734-f04f-4a80-a591-63d54a09a41c` の16バイトだけが変わり、Redo後と別起動時のDLPは `6510f8c854ac6ef394b5cf9b77c8104a9d8c08acf0531d39b397e4e2cebaba69`。証拠は `dls-guid-native-tests/part-candidate-standard-direct/` と `candidate-standard-comparison.json`。次はダイアログのタイトル・ラベル・3ボタンの描画と、ToolGraphの通常入口を照合する。同じ箇所の診断出力と接続失敗時の表示、通常のCore Audio再演奏も引き継ぐ。

## Edit GUIDの本文とボタン

標準Reskia Releaseで `GuidDialogContent` が本文、タイトル、ラベルとボタンの状態をReskiaへ直接渡す。ボタン入力・アクセシビリティと読み取り専用欄はAppKitに接続した。表示時に従来のJUCEアラート、JUCEの文字組版とボタン描画を作らない。既存のJUCE `TopLevelWindow` は窓、モーダル制御とドラッグを仲介し、背後の文書は従来のコマンドで変更する。[描画と入力](../../apps/desktop/src/appearance/GuidDialogContent_mac.mm) · [文書とモーダルの接続](../../apps/desktop/src/editors/ProducerProperties.cpp)

試作 `14643bf810b1ac9b194c8dd40951e299b9777a7ba299c20b745aef642948cebd`、ad hoc署名arm64 ZIP `6fe004823c17b16f08d13a726197f722c9ce58b4ef418a93fc948806f110d22c`。空の場所に展開し、署名、arm64、標準Releaseの全160 CTest、比較構成の全159 CTestを確認した。純粋な描画ターゲットの `GuidDialogContent_mac.mm.o` から採取したコンパイル依存・未stripシンボルにJUCE参照は0件だった。証拠は外部作業領域の `guid-dialog-native-verified/`。

英語1280 pt・2×で `Identity Proof.pro` と `S3 Study.pro` の独立した作業コピーを使った。Segmentで値を選択し、TabでCreate New GUID、Shift＋Tabで値欄へ戻ることを確認した。生成前の無効なOK、Create New GUIDのホバー・押下、生成後の有効なOK、Esc後の元のボタン、Returnでの確定を照合した。Segmentの保存・Undo／Redo・別起動と参照の独立検査は、生成GUIDを正規化したデータが先行と一致した。DLS Waveは330 Hzの行から開き、取消し・フォーカス復帰と変更後の保存・Undo／Redo・別起動を照合した。独立検査でGUIDの16バイトだけが変化した。入力のハッシュは前節と共通で、Redo後のSGPは `e8d8f4a15ea3c64564ab9fd4742c47a3547329314ab6b75fcaa59aae44918870`、DLPは `ec22054179f3632863a58e504c2a6ad148ee3db4416a5d6decc2b86a21b90508`。

`PRODUCER_GUID_SURFACE_FAILURE=initial` で初回のReskiaサーフェス作成を失敗させた。AppKitの状態表示を選んだログと次回の描画を確認し、同じプロセスで取消し、再表示、生成・確定、Undo／Redo、保存まで行った。保存SGPは `d35bce0a8516ef7ed6a8b7dda0919a8ec89d0379d7041a644ecb0816199a9c5d`。証拠は `guid-native-tests/part-candidate-dialog-final-direct{,-failure}/` と `dls-guid-native-tests/part-candidate-dialog-final-direct/` のAX、画像とログ、両ディレクトリの `candidate-dialog-final-comparison.json`。試験は機器列挙を省いた診断条件で行った。

同じ試作で `Container ToolGraph Proof.pro`（`6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a`）を開き、Treeの `Velocity Order.tgp`（`ed2ae6ff33b669035cbfad286624f18d42186f03b11272a8950fea1aaffb5682`）からF11 → Info → Edit GUIDへ進んだ。生成と取消し、Returnでの確定、保存・Undo／Redo・別起動を先行と試作で照合した。DMTGのオフセット20からの16バイト以外に差はなく、参照先のSGP、COP、DLPは入力と一致した。証拠は `guid-dialog-toolgraph/{reference,candidate}-en/` と `comparison.json`。

最初の診断PNGはJUCE peerの内側だけを採取し、同じ窓でpeerの横に付いていたAppKit値欄が写らなかった。候補 `a706ba9a3e7b36be20b4e08afdd64b4a239e6f0364ae146bed3b07cf23d8d489` で合成先を含む700×308 pxのPNG `1e668828c2b5fbb35a08f01b131ec3087f1c86ee9b730b72d7d5465092c010cc` を照合した。画面全体の採取にmacOSの権限通知が重なった画像は、画素比較から除いた。

候補 `1e622509752ccf2f320620a64b8121ee733e121aa35f09dcdceb515420ddca10` では描画、値欄とボタンを専用AppKitコンテンツにまとめた。ad hoc署名arm64 ZIP `38088ac6ac00bf6a1351d220a84b43a099bae751d0bf32f1225e652ae8a35dcd` を空の場所に展開し、署名、arm64、全160 CTest、比較構成の全159 CTestを確認した。描画と入力のオブジェクトのコンパイル依存、未stripシンボルのJUCE参照は0件。証拠は `guid-dialog-appkit-content/`。

同じ候補でSegmentの表示・選択・確定・取消し、押下、保存と別起動を再試験した。旧アラートを使用していた `b6cc3695…` と比べ、350×154 ptの窓とボタン3個の描画位置は維持した。2×でタイトルの字形範囲は135×22 px、GUIDラベルは48×15 pxで位置も両候補で一致した。RGB差はタイトル739／60,390、GUIDラベル295／6,970、ボタン帯1,543／30,120、値欄0／29,432画素。新候補のCreate New GUIDで通常→ホバーのRGB差は9,964画素で最大8、ホバー→押下は11,483画素。ウィンドウ単位のPNGからダイアログの範囲を切り出し、`guid-native-tests/content-pixels.json` と各状態のAXを照合した。

`--snapshot-guid <絶対パス> --snapshot-delay-ms 20000` を指定し、TreeからTargetを選択してF11 → Info → Edit GUIDを開いた。専用コンテンツから値欄を含む700×308 pxのPNG `3cbc73afa7b93f08668821a3eb79c6e8ad20148e10774f63b7533d0e9e2b0669` を採取した。色空間を揃えた通常画面との比較で、全画面および値欄のRGB差はいずれも最大11。`content-diagnostic-pixels.json` に記録した。通常操作でRedoしたTargetのSGPは `9dfea1318422159f8244c9c0e3c5ee34c13b7717e23c8ce893bcc2add88e9895`。生成GUIDを正規化した後、参照先と埋め込みコピーも先行候補と照合した。

最新候補でも初回失敗を注入した。AppKitの `Edit GUID display unavailable` をウィンドウ撮影で取得し、同じプロセスでReskiaの再描画、生成・取消し・Return、Undo／Redo、保存を確認した。失敗時PNG `6e07e6b344c6118b1569b8af65e6263fa87f20232941299f3b33c187a38df660`、復旧後のSGP `6073c103e6b9872783c00f4a8e3c947b0acc0031a0f5f9f555447c238ad80ee4`。復旧後の参照データは生成GUID以外が入力と一致した。証拠は `guid-native-tests/part-candidate-content-direct{,-failure}/`、`candidate-content-comparison.json` と `content-failure-comparison.json`。

DLS Waveは最新候補で330 Hzの行から、選択、生成、Escとフォーカス復帰、確定・保存・Undo／Redo・別起動を再試験した。Redo後のDLP `ac38c8a2c78706b335bb3f9aecf3dbc4e101bfcc19ff7365955a5c33dfd5bbbc` は、オフセット96,714からのGUID 16バイト以外が入力と一致した。証拠は `dls-guid-native-tests/part-candidate-content-direct/` と `candidate-content-comparison.json`。

ToolGraphでは最新候補の日英（900／1280 pt・2×）で通常入口、取消し、Returnの確定、保存・Undo／Redo・別起動を再試験した。Redo後のTGPは英語 `7ceb3d255586ba9b202e55967e2d5fbda181c29ed9d10ed4e58db8ac5ae256db`、日本語 `c3da288a78764ef784f8cfdee765d0e28a7edc5bf020cd030dae61750627e6fc`。どちらも生成GUIDの16バイトを除いて入力と一致した。証拠は `guid-dialog-toolgraph/content-{en,ja}/` と `content-comparison.json`。このダイアログの1×、物理画面間の移動とCore Audio実機再演奏は最終候補の試験へ引き継ぐ。

共用NSViewの失敗注入の回帰として、同一候補で日本語900 pt・2×の `Windows Focus Baseline.pro` から `EditPosition.sgp` を開いた。横Sequenceの初回失敗、AppKitの状態表示、回復後のPart折りたたみと再展開を照合した。専用PNGは `643dbc88e3aee3392e14081505688ef43b7e3d5b54e13f217b7543a343f11fcd`、全窓PNGは `129971d07cbe6847d16f9f2e98a73ebaecc804e0e13a93609cf3c58b9750806b`。編集を伴わない操作の前後でProjectのファイルハッシュが一致した。証拠は `guid-content-sequence-ja-initial/`。
