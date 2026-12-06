# Choose DLS Instrumentの枠とボタン

## 候補と描画経路

DLS CollectionsとInstrumentsの枠は、`PropertyFrame` の矩形とSkParagraphを使い、専用NSViewに描く。OKとCancelは各専用NSViewで `ClassicButtonPaint` を使う。クリック領域、確定・取消し、押下、既定ボタン、Tab順とAXは既存ホストの状態を使う。既存のホバーはポインタ位置だけが変わる。親窓と候補一覧の診断は引き続きAppKitから撮影する。[配置と状態の接続](../../apps/desktop/src/Main.cpp#L1281) · [枠とボタンの描画](../../apps/desktop/src/appearance/PropertyFrame.cpp)

比較候補の実行ファイルは `1a2b60c8518b46aa2bba27d36347f5f4490b4ad50289d0ff308cc93742386fad`。標準Releaseで作成したad hoc署名済みarm64 ZIPは `2454bb9eb0e2751d09aa90b1fc7ae02acf335f2fbfec47601f0efd78b3895d4a`、空の場所へ展開した実行ファイルは `e214fadb5d03b924d17b7af530a1eec286c6b6b43fbcb246b44951a804f5fd50`、Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開したアプリの署名を `codesign --verify --deep --strict` で検証し、標準Releaseは全160件、Reskia無効の比較構成は全159件のCTestが通過した。[展開候補と署名・ハッシュ・CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/dls-chooser-frames-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/dls-chooser-frames-compat-ctest.log>)

同じ入口の通常ログを照合した。先行候補の `Property group frames` と `Dialog buttons` は「Reskia in AppKit backing」だった。移行候補では両方とも0件で、枠とボタンの専用ラスタのコンパイル依存にJUCEは0件。ホストの未stripシンボルに専用面とAppKit撮影入口がある。親窓のバッキングと他の画面の共用部品は、それぞれ台帳の受入で追う。[比較ログ・コンパイル依存・シンボル・otool](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/dls-chooser-frames-native/>)

## 比較素材と操作

`BandProject.pro`（`d881c76ab4d3d9179b90597a573d8a5473884182064de059d79f8928a858108d`）の別々の作業コピーを使用した。先行のコレクション選択と同じ `Mac Tone.dlp`（`a38f1f45bcc7eb365d129ed25303773bab7f844c1fe7a83fa99fcdb542cf61d3`）と `Empty Tone.dlp`（`cbd6137a2b1f9cb60d20e4d4143bc76bf649a882a2198ab5472239fe3a2a2a71`）を登録済み。両候補で `--ui-settings`、`--open`、`--monitor-probe` を指定し、画面比較では機器照会を省く診断ライブラリを使った。Treeから `Standalone Band.bnp` を開き、PChannel 1 → Assign DLSを選んだ。[素材と前回の起動条件](macos-juce-retirement-dls-chooser-collections-readouts-2026-12-01.md#素材と操作) · [通常操作のスクリプト](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-collections-acceptance/chooser-buttons.zsh>)

英語1280 pt・2×では枠の265×45 ptと335×138 pt、OKとCancelの70×22 ptと位置が一致した。OKの押下後にPatchまでドラッグして放しても確定せず、Patch 41を保持した。CancelのクリックとEscでBandへ戻り、作業コピーのハッシュは開始時と一致した。TabでInstruments → OK → Cancel、Shift＋TabでOKへ戻る順をAXで照合した。DLS未登録ではOKが無効で、クリックしても閉じず、Cancelにフォーカスを置いたSpaceで閉じた。[英語2×の先行候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chooser-chrome-old-en2-visual/>) · [移行候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chrome-native-en2-visual/>) · [未登録の無効状態](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chrome-native-disabled-disabled/>)

英語2×の初期表示の文字幅は、DLS Collectionsが137→137 px、Instrumentsが106→105 px、OKが25→25 px、Cancelが57→58 px。比較領域の差は、2枠でそれぞれ47,700画素中1,067と184,920画素中710、各ボタンは6,160画素中170と339だった。押下、ホバー、フォーカスと枠外リリースでもコンボ、一覧、読取り値の画素差は0件。[画像計測のJSONとスクリプト](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-collections-acceptance/>)

日本語900 ptと英語1280 ptの各1×／2×で同じ入力とTab順を照合した。ダイアログの表示文字列は両言語設定で同じで、1×ではDLS Collectionsの文字幅が69→68 px、他の3ラベルは一致した。最初の英語1×の試験では、枠外リリース後のAX窓を取得できなかったため、別の作業コピーで先行・移行両候補の操作列を再実行した。再試験では取消し前後のハッシュ比較まで通過した。[倍率・状態ごとのログと計測](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-collections-acceptance/>) · [英語1×の再試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chrome-en1-repeat-new-visual/>)

## 診断、復旧と保存

`--snapshot-alert-choices` でダイアログ全体を撮影する試験では、候補一覧を閉じたまま7500 msを待った。PNGは726×506 px、SHA-256は `2b7cb84446a0ccae797c6e5ebdd1cda6c542b68d8e62d17debf4268564840981`。先行候補の全体PNGと比較し、コンボ、音色一覧、読取り値の画素差は0だった。候補一覧の表示中は、従来どおり476×48 pxのReskiaの一覧面が採取された。[全体の診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-dls-chooser-frames-native-full-diagnostic-visual/diagnostic.png>) · [候補一覧の診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chrome-native-save-en2-save/diagnostic.png>)

`PRODUCER_DLS_GROUPS_SURFACE_FAILURE` と `PRODUCER_DLS_BUTTONS_SURFACE_FAILURE` に `initial` を指定し、枠の状態メッセージと両ボタンの「!」を画面で確認した。`resize` では同じ画面を2×→1×→2×と切り替え、3つの面が前のReskiaフレームを保持した。復帰後のボタンの画素とAXは往復前と一致し、枠を含む領域の最大RGB差は10だった。初回と倍率往復のいずれも、復旧後にTone 12を選択し、Returnで確定して保存した。[初回失敗の状態表示と再編集](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chrome-edit-recovery-initial-visual/>) · [倍率往復と再編集](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chrome-edit-recovery-resize-visual/>)

通常操作ではEndでChooser Tone 12に移り、OKのクリックで確定、Undo／Redo、保存と別プロセス復元を確認した。保存Bandは先行候補と同じ `f156fca1106d7ebfb0f620799d74f9253b4fd2c84e88d60a5525bf3391e20dff` だった。PChannel PropertiesのOther DLSでもダイアログを開き、Escで元の楽器名とPropertiesへ復帰した。[編集と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chrome-native-save-en2-save/>) · [別起動](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chrome-native-reopen-en2-reopened/>) · [Propertiesの入口と復帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/band-chrome-native-properties-en2-visual/>)

前回の保存値を使った固定素材の0〜6,144 tickを再生し、48 kHz、192,000フレームのWAVは編集前後とも先行候補の同じ状態と全バイト一致した。Core AudioはMacBook Proのスピーカーの48 kHzで256コールバックを測定し、DLS有音41,760フレーム、Stop後のピークは2回とも0だった。物理ディスプレイ間移動と音響録音は統合試験に引き継ぐ。[WAVハッシュとCore Audioの結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/pchannel-shared-tests/dls-collections-acceptance/audio-dls-chooser-frames-native/audio.json>)

## ToolGraphのPChannel Groupの比較基準

次の埋め込み一覧はToolGraphのPChannel Group。`Container ToolGraph Proof.pro`（`6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a`）の `Velocity Order.tgp` の作業コピーに、既存のToolと割当を保持したまま48件の単一チャンネルグループを追加した。試験TGPのSHA-256は `cfc79d9bf9d6299c3a6602897cc5d111f002ac4ef987950e76dc2f880e83a035`。候補 `e214fadb…` と英語1280 pt・2×で使い、設定のSHA-256は `392c993607ce41fa92bd6143e517144c077777987e886e4b46cda648fe05251a`。[素材とSHA-256](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-group-scroll-material.json>)

Treeから `Velocity Order.tgp` を開き、All PChannelsをクリックしてEndで末尾へ移動した。グループ48と割当表の48が同じy座標741 ptに表示された。48をダブルクリックしてAdd/Remove PChannelsの48を確認し、Escで復帰、Homeで両方の先頭を再表示した。作業コピーの全ハッシュは一致した。通常ログではグループとPaletteの行に共通の旧描画名が出ている。移行後はグループ行の画面とソースを対応させ、Paletteからのログと区別する。[操作・画面・AX・ハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/groups-restart-confirmed-en-toolgraph-visual/visual/>) · [再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/document-info-tests/toolgraph-groups-baseline.zsh>)

## Track Surveyの起動

展開済みの同じ候補で `Producer Research.pro` の作業コピーを開き、セグメント窓とPrimary SegmentにTrack Surveyが表示されることを確認した。[起動記録と実行ファイル・素材のSHA-256](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/current-track-survey.uPjGaOR3/>)
