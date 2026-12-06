# PropertiesのTrack Group欄と一覧

2026-11-30（日本時間）。段階2・1b。Parameter Control、Sequence、StyleのPropertiesが共用する `singleTrackGroupChoice_` を、固定Reskiaで描く欄と一覧へ移した。一覧がParameter Controlの親窓に収まるときは、PropertiesのAppKitコンテンツに専用NSViewを置く。その他の入口は同じ描画コードを非アクティブのNSPanelに載せる。選択は従来の編集コマンドに渡す。Sequenceではキーで選択が変わった時点で確定する。[欄の設定](../../apps/desktop/src/editors/ProducerProperties.cpp#L5969) · [一覧の描画と入力](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

## 候補と試験条件

| 対象 | SHA-256 |
| --- | --- |
| 比較用の展開済みarm64実行ファイル | `be8eb1dec237f18a463fffc967c81eb27ffe1078565d8604939c2d922235785f` |
| 新候補の展開済みarm64実行ファイル | `0388cc9545332b859ec414d8c8f27fb6a82aed15eb895a6e4704b3a1868ca7d4` |
| 新候補のアドホック署名済みZIP | `fa1a33669ef56adab17f923c2dc89f7da08cd40345d58a3437b44c231bba2e2f` |
| 同梱Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| `Param Proof.pro` | `5e1823df85497975f85a51761dbbc87e9db2594fa1d7eb47a01dc880f03e9fe4` |
| `Velocity Arrangement.sgp` | `474a7a7009da1a41210759ba3c9e5707fc7f949e8ad32d447f3dcdfe7834f8c0` |
| `Windows Focus Baseline.pro` | `5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e` |
| `EditPosition.sgp` | `5e89930a86d29878499001fc5aa84841f235cd88464d9134824db26079d07495` |
| `External Style Study.pro` | `23a548cb4d4adcf5dbabbeff3ac1c43ecaf0a7c9b3760d14fbffe44c5debfee2` |
| `External Style Segment.sgp` | `b7a3e399e6d912a2b207d076458a22a7f15bd5ae70d42a10eb55920de767c6e5` |

標準Releaseの全160 CTest、Reskiaなしの比較用Releaseの全159 CTestを実行した。署名済みZIPを空のディレクトリへ展開し、arm64と `codesign --verify --deep --strict` を確認した。画面試験では `--open`、`--ui-settings`、`--monitor-probe` で候補ごとに作業コピーを開き、`PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を1にした。Core Audioの機器列挙は診断用ライブラリで省いた。候補ごとの入力・設定・保存のSHA-256と操作ログを各試行ディレクトリに記録した。[検証したパッケージ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/track-group-release/sha256.txt>) · [通常のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/track-group-release/ctest.log>) · [比較用構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-track-group-release-ctest.log>)

## 操作と保存

`Param Proof.pro` のTreeから `Velocity Arrangement.sgp` を開き、Velocity曲線を選択してF11、Track Group Assignmentを開く。欄の矢印から一覧を開き、Endで25〜32を表示し、Escで1を保持する。2行目をクリックし、メイン窓でUndo／RedoしてPropertiesの値1／2を確認する。保存後に別プロセスで開き、同じ入口で2を確認する。独立RIFF読取では `trkh` のオフセット1860のグループが `0x00000001` から `0x00000002` へ変わり、ほかのバイトは一致した。保存した `Velocity Arrangement.sgp` のSHA-256は `4903ac23633452bfaa9014d8f54b8441ec507dbb8de74aabdb477155500a0f40`。

英語1280 ptの2×で、両候補が一覧を浮動PropertiesのCGWindow内に表示した。欄は `989,238,51,17` pt、一覧は `989,255,51,90` pt。日本語900 ptでも欄と一覧は候補間で同じ座標に揃った。英語2×の欄の数字「1」は幅3.5 ptで一致し、RGB差は3,468画素のうち42画素で数字の輪郭に収まった。開いた一覧は18,360画素のうち544画素、Endの表示は1,114画素で、どちらも数字の周辺に差が出た。マウスホイールで末尾まで移動し、欄の外をクリックして閉じても値1を保持した。AXで1〜8と11 ptのクリック領域、スクロールバーの操作可能状態、Escと確定後にTrack Group欄へ戻るフォーカスを確認した。診断PNGの浮動窓にも、説明の上に重なる一覧が採取された。[画素比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-pixels.txt>) · [通常表示と操作ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-release-en2/>) · [診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-release-en2/diagnostic.png>)

Sequenceは `EditPosition.sgp` のトラック見出しを選んでF11、Track Group Assignmentを開いた。英語1280 pt・2×で欄と一覧が旧候補の座標と一致し、下キー1回でGroup 2を確定して一覧を閉じた。Escape、Undo／Redo、保存と別起動を照合した。編集後の `EditPosition.sgp` は旧候補と全バイト一致した。独立RIFF読取でオフセット252のグループ1→2を確認した。[Sequenceの記録](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-sequence-release-verified/>)

Styleは `External Style Segment.sgp` のStyleトラック見出しを選んでF11、Track Group Assignmentを開いた。英語1280 pt・2×で一覧は `753,550,51,90` ptの別パネル。下キーで2を選択した間は一覧を表示し、Returnで確定した。End／Esc、Undo／Redo、保存と別起動を照合した。旧・新候補で保存後のSHA-256は `beb3cc89cd31f1561f79e2cb95b61063f8f0de3a44c4bf71738dc6324cae6fc6`。独立RIFF読取でオフセット252のグループ1→2だけが変わった。[Styleの記録](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-style-release-header/>)

独立した描画のコンパイル依存を `ninja -t deps` で取得した。`ClassicChoicePopup_mac.mm` の依存にJUCEヘッダーは出ていない。標準ReleaseのTrack Group欄は `useNativeList()` で専用欄を使い、一覧を開くときはネイティブ経路から戻る。浮動Propertiesの親と、移行中の入力・アクセシビリティ接続にはJUCEのコンポーネントが残る。他の欄が使う `ChoiceList` はそれぞれの台帳行から追う。[コンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/track-group-release/track-group-popup-deps.txt>) · [旧一覧を呼ぶ分岐](../../apps/desktop/src/appearance/ProducerLook.cpp#L1441)

## サーフェス作成失敗と復旧

英語1280 ptで `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を同時に `initial` にして起動した。欄と一覧の初回作成失敗をログで確認し、一覧の初回失敗時に親のAppKit面に出た状態表示と、その後の1〜8の一覧を連続撮影した。`resize` の試行では、埋め込み一覧を開いたまま同じ画面で2×→1×→2×に切り替えた。欄と一覧で前フレームを保持したことをログで確認した。復旧後の一覧は各倍率の通常画像と全画素一致した。両方の試行でEsc、Group 2の確定、Undo／Redo、保存と別起動まで通し、通常時の保存値と一致した。[初回の状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-release-en2-initial/initial-00.png>) · [初回の復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-release-en2-initial/opened.png>) · [倍率往復の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-release-en2-resize/>)

## 共用経路の回帰と統合試験

`0388cc95…` の英語1280 pt・2×で、Change Time SignatureのBeatと分割の選択・範囲検証、Sequence ToolbarのPChannelの選択・手入力・Tab、Part／Snap変更後のノート削除を回帰した。各項目の取消しと保存・別起動を照合した。独立NSPanelを含むアプリ内診断PNGと、異なる倍率の物理ディスプレイ間の移動は統合試験へ引き継ぐ。[拍子の回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-regression-time-signature-combos.driver.log>) · [PChannelの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-regression-pchannel-compare.driver.log>) · [PartとSnapの回帰](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-regression-sequence-toolbar-compare.driver.log>)

## Sequenceのマウス確定タイミング

旧一覧ではSequenceの別の行を押した時点で確定する。最初の移行候補ではキーでの選択直後とマウスのボタンを放した時点で確定していたため、マウスも旧一覧と同じ時点に揃えた。更新候補で2行目を押したままAXを読み、旧候補と同じく一覧が閉じ、欄が2になったことを確認した。通常の下キー、Esc、Undo／Redo、保存と別起動を再試験した。この変更の対象は選択変更で閉じるSequenceの一覧。Parameter ControlとStyleの描画・入力と共用部品の回帰は `0388cc95…` の結果を引き継ぐ。[旧候補の押下中](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-selection-baseline-mouse/confirmed-before-mouse-up.ax>) · [更新候補の押下中](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-selection-release-mouse/confirmed-before-mouse-up.ax>)

更新候補の展開済みarm64実行ファイルのSHA-256は `9692509a110fcd8bcce46f0425d4d90b47dc69311b4ea8b6adf4c184d5f5927a`、アドホック署名済みZIPは `e3266530fb7c5e7320547583546db9d911357dde617576e0bb95950c7b982f2f`。空の場所に展開して署名を照合した。標準Releaseの全160 CTestと、Reskiaなしの比較用Releaseの全159 CTestが成功した。[更新候補のハッシュ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/track-group-selection/sha256.txt>) · [ReleaseのCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/track-group-selection/ctest.log>) · [比較用構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-track-group-selection-ctest.log>)

更新候補を通常のCore Audio設定で起動し、`Producer Research.pro` の作業コピーから `00 Track Survey.sgp` を開いた。MacBook Proのスピーカーで、停止中の起動確認時に3,140 callbacks、外部コールバック欠落0件と描画期限超過0件を記録した。この起動試験の範囲はデバイスの初期化と画面表示。ProjectとSegmentのSHA-256はそれぞれ `5bbb52417dd49eea8bcb1ab06858f2648d63c92ac203b9abf7632ec3bc2005b6` と `980df9dce071d01806b7f957cf2d1fe1436366f670c6542e4b25f58529f5b9c0`。[通常起動のログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-open-track-survey-final.log>) · [Track Surveyの表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/current-track-survey.a4bj0aro/window.ax>)

## 次の参照欄

同じ候補の英語1280 pt・2×で、UIF-06-77の `Project2.pro`（SHA-256 `3fcfdd9226ce236f195123494bfbdf347bd22043f04b85f4abac6a671bc1765d`）と `Segment1.sgp`（`f465437cf706b216aed8eb227be6831bef694bc3906b6d69e3c326f76c07b896`）の作業コピーを開いた。Chordmap Trackの第1小節のEmptyを選びF11で表示した参照欄は `776,518,222,18` pt。矢印を押すと `776,536,222,79` ptの空一覧が開いた。Esc後のフォーカスはChordmap欄。操作前後の3ファイルのハッシュが一致した。次の実装はこの空一覧から進める。[参照欄の画像・ログと素材](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/track-group-next-chordmap-before/>)
