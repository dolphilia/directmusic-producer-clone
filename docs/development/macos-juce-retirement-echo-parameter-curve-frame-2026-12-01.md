# Echoカーブの時刻表と開始条件

段階2の1bで、Echo専用フォームの時刻表の枠・見出し、開始値・終了値・Typeのラベル、Start From CurrentとNeutral Valueの描画をReskiaへ移した。標準macOS Releaseは専用NSViewから提示する。既存のチェック操作と編集処理を引き継ぎ、混在選択のチェックを灰色で描く。日英のラベル、選択、押下、フォーカス、無効の描画に `PropertyFrame` を使う。 `--snapshot-echo-curve-frame` はこの描画面を採取する。Type一覧は同じフォーム内の別のAppKit面。数値欄、スピン、Flipの描画は次の作業に引き継ぐ。[専用フォーム](../../apps/desktop/src/editors/ProducerProperties.cpp) · [枠とチェックの描画](../../apps/desktop/src/appearance/PropertyFrame.cpp)

## 候補と試験条件

| 対象 | SHA-256 |
|---|---|
| 比較実行ファイル | `23e93cfb174c1c9eb0da422896d344620b19e4e38c206aecc32b1a98ea8f05d8` |
| 比較ZIP | `c43f80639ebb948812a2d82527ca2c4aa0b1986eb2158894572ed7e7e0860a24` |
| 初回の移行実行ファイル | `6f92cc92b916ac44bbd1f54a6018ecd8c3695e478540d6884b08b857f81f82ff` |
| 初回の移行ZIP | `94b7b7a72ddca0c3ffcfe9b33b73e4ab9f97691f277e77c5d0b2648c7d90836f` |
| 日本語の文字サイズを調整した実行ファイル | `e8fa773faf9a14a6211e37b65395d3838a7cd03c1716275dacd2c1e49eaeb56d` |
| 調整後のZIP | `59bb0b821dfe74c0729c26ec890d45bd7cb47a283e71c9f437d82a8e9d8251b1` |
| 固定Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

ZIPを空の場所に展開し、arm64、アドホック署名、標準Releaseの全160 CTestと比較構成の全159 CTestを確認した。専用描画ターゲットの `PropertyFrame.cpp` のコンパイル依存にJUCEヘッダーは0件。未stripの `libproducer_sequence_raster.a` のJUCE未定義シンボルは0件だった。[候補・署名・標準CTestと描画ターゲットの監査](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/echo-parameter-curve-frame-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-echo-parameter-curve-frame-ctest.log>)

単独選択はTypeの比較と同じ時計時刻の素材、混在選択はWGUI-16-06のMixed、音楽時刻はWGUI-16-05のMusicalを使う。各候補の別作業コピーを `--open`、`--ui-settings` と `--monitor-probe` で起動し、TreeからSfxAlarmを開いた。通常画面試験の環境変数と音声ハードウェアを開かない試験用ライブラリはTypeの比較条件を引き継いだ。Echo1:WetDryMixを選んでF11を押した。混在選択はTimelineでCommand+Aの後にF11を押した。開始条件のクリック領域、チェック状態と枠、フォーカス、保存値、Undo／Redoと別起動を照合した。[Typeの比較素材](macos-juce-retirement-echo-parameter-curve-type-2026-12-01.md#候補と素材) · [混在選択の比較基準](wgui-16-06-2026-11-21.md) · [音楽時刻の比較基準](wgui-16-05-2026-11-21.md) · [通常操作とRIFF照合の手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-echo-parameter-curve-frame.py>)

## 単独と混在の通常操作・診断

英語1280 pt・2×の単独と混在で、枠は `619,419,369,167` pt、開始条件2行は `637,550,160,34` pt。2つのチェック欄の配置とクリック領域、フォーカスが一致した。英語の文字幅は各168画素と119画素で一致した。単独選択した時計時刻の曲線では、Neutral Valueでフラグ1→2、Start From Currentで2→1。初回保存SGPは両候補で `9830516edaed57fe05c1211654fb3a6b6f8bc735266c273a67dd23259f0ed521`、2回目は入力と全バイト一致した。Undo／Redoと別起動も一致した。[単独選択の画像と独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-single-new-en2/verification.json>) · [英語の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-label-widths-en2.txt>)

Mixedの `SfxAlarm.sgp` はSHA-256 `38b42595aadd47cdf3a33364c0819b5028ad4a5a92cf8ab20ca6bce38e2afe52`。2本を選ぶとStart From Currentが灰色の混在チェック、Neutral ValueとTypeが無効。Start From Currentの操作でフラグは0／1→0／0→1／1となり、各保存で正規化時から変わったのは1バイトだった。両候補で履歴・保存・別起動が全バイト一致した。1／1のSGPは `bf753ac51bcb37535af0e696f7c5ff99ba9aaefa98f4a34c0bfc27f8bef4473f`。[混在選択の画像と独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-mixed-new-en2/verification.json>) · [素材の全ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-additional-materials.sha256>)

単独・混在それぞれで診断PNGは738×334画素。半透明部を除いた6,669画素のうち、画面とのRGB差は4画素で最大1だった。英語2×の旧画面と新画面全体では、混在状態で246,492画素のうち5,011画素に差があり、枠と入力の配置、ラベル幅、クリック領域とは分けて記録した。[単独の通常画面と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-single-new-en2/>) · [混在の通常画面と診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-mixed-new-en2/>)

## サーフェスの失敗と復旧

`PRODUCER_ECHO_CURVE_FRAME_SURFACE_FAILURE=initial` でAppKitの状態表示を採取した。標準ホストの `resize` 試験は2×→1×→2×と倍率を往復した。失敗時に前のReskiaフレームを保持し、復旧後の通常画像は往復前の246,492画素と完全一致した。どちらの試験も復旧後の開始条件の変更、履歴、保存・別起動は通常試験と同じ全ファイルハッシュだった。[初回の状態表示とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-initial-en2/>) · [倍率往復と復旧の画像・ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-resize-en2/>)

## 日本語の文字幅の調整

初回の移行候補では、日本語2×のStart From CurrentとNeutral Valueに対応する文字幅が比較候補の124画素・51画素に対して105画素・44画素だった。日本語のチェック欄ラベルの文字サイズを10.6 ptへ調整した。調整後の展開arm64候補も署名、標準Releaseの全160 CTestと比較構成の全159 CTestに合格した。[調整前の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-label-widths-ja2.txt>) · [調整後の候補・署名・テスト](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/echo-parameter-curve-frame-japanese/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-echo-parameter-curve-frame-japanese-ctest.log>)

調整した候補 `e8fa773f…` では日本語2×の文字幅が比較候補と一致した。日本語1×での文字幅の差は最大1画素だった。両条件で配置、クリック領域、履歴、保存・別起動のハッシュが一致した。[調整後の日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-calibrated-ja2/verification.json>) · [調整後の日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-calibrated-ja1/verification.json>) · [2×の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-label-widths-calibrated-ja2.txt>) · [1×の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-label-widths-calibrated-ja1.txt>)

初回の移行候補 `6f92cc92…` では、英語1×と日本語1×／2×も欄の配置・クリック領域、開始条件、保存と別起動まで一致した。英語2×でTypeを開いてExponentialを確定し、診断PNG、履歴・保存と別起動を再試験した。[英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-single-new-en1/verification.json>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-single-new-ja1/verification.json>) · [日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-single-new-ja2/verification.json>) · [Typeの再試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-type-regression/verification.json>)

## 範囲WAVとCore Audio

開始条件をNeutral Valueに保存した別作業コピーを、比較候補 `23e93cfb…` と初回の移行候補 `6f92cc92…` で照合した。0〜2248 tickの48 kHz・16-bitステレオWAVは各70,237フレームで、入力と編集後それぞれの候補間で全バイト一致した。編集後のWAVは `4ce0328fe189c3f3adf4bc5ae2f16eca88f13e1d64e5260a22f7498f0da1318e`。48 kHzのCore Audio実機試験は両候補でWave 70,235フレーム、非無音96,470フレーム、ピーク0.14447126、欠落・期限超過・ルーティング欠落が各0件で自然終了した。日本語の調整は描画側の文字サイズだけに適用した。[編集前後のWAVとCore Audio](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-audio/report.json>)

## 音楽時刻と共用部品の再試験

Musicalの一定値曲線を表示したときは両候補でBar／Beat／Grid／Tickの列、曲線未選択のType無効表示、操作前後のファイルが一致した。単独選択の対照は同じ素材のWetDryMixの終了値を78→77にしたもの。SGPのSHA-256は `780aa9bc02e0b6bf7ac2e5a46c68a0efdcf16833e8a8a0834479f1bf539852b9`。候補 `e8fa773f…` と比較候補の英語2×で開始時刻1:1:4:24、Typeの5候補と矩形、Esc後のLinearとフォーカスを確認した。ファイルは入力と全バイト一致した。[音楽時刻の対照素材](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-frame-music-editable-material/>) · [音楽時刻の画面と操作ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-musical-editable-new-en2/>)

`e8fa773f…` で英語2×の画面とファイルを再採取し、`6f92cc92…` の画面8領域と保存・別起動のハッシュが一致した。共用描画のBoundaryはマーカーと合わせ方の編集・保存を確認し、旧・新と既受入の `5a3dfbf4…` のSGPが一致した。既存の試験スクリプトは、この実行で保存した状態を入力と比較して終了コード1を返した。保存結果を両候補と既受入のハッシュで独立照合した。LoopはInfiniteの変更、欄の確定と待機後の表示を確認し、AXが一致した。画素差も記録した。[英語2×の候補間比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-calibrated-en2/verification.json>) · [BoundaryとLoopの比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-curve-frame-shared-verification.log>)

時刻表・ラベルと開始条件を受け入れた。物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。次は同じ時計時刻のフォームで数値欄、スピン、Flipを移す。比較候補 `e8fa773f…` で開始値への入力をEscで取り消し、Start From Currentをオフにして上下反転し、25.000／55.000→75.000／45.000となる保存値を採取した。[数値欄とFlipの比較基準](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/echo-number-and-flip-baseline-en2/>)
