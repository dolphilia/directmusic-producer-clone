# Track Group Assignmentの共用フォームの描画退役

2026-12-02（日本時間）、段階2。Parameter Control、Sequence、Styleが共用するTrack Group Assignmentの枠、ラベル、説明を `TrackGroupForm` に移した。標準構成では `NativeEditorCanvas` が枠と文字をReskiaで描いてAppKitに提示する。ラベルは既存のアクセシビリティ接続を使い、フォーカスと一覧の確定はフォームと同階層の選択欄が受け持つ。比較構成ではフォーム内に従来のグループ枠とラベルを置く。[フォームと接続](../../apps/desktop/src/editors/ProducerProperties.cpp#L1509) · [共用枠の描画](../../apps/desktop/src/appearance/PropertyFrame.cpp)

## 候補と素材

先行候補は浮動Propertiesの縦スクロールバーを移行した `f43bb567…`。署名済みZIPを空のディレクトリに展開し、arm64とアドホック署名を検証した。描画切替の環境変数を指定せず、候補ごとに独立したProjectの作業コピーを開いた。標準ReleaseのCTest 160件、比較構成159件が通過した。再利用した `PropertyFrame.cpp` のコンパイル依存にJUCEヘッダーは含まれない。[候補とハッシュ](../../local/juce-retirement-dec01/track-group-form.s7rJle/sha256) · [標準CTest](../../local/juce-retirement-dec01/track-group-form.s7rJle/release-ctest.log) · [比較CTest](../../local/juce-retirement-dec01/track-group-form.s7rJle/compat-ctest.log) · [コンパイル依存](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/paint-deps.txt)

| 対象 | SHA-256 |
| --- | --- |
| 展開済みarm64実行ファイル | `225bad0c188ee8b57b191598618c1352e669998238a1ea0ad8c2b8d23259b8e4` |
| アドホック署名済みZIP | `970edf1a9703c4ca49d91e7b00e1a08bdb42c97aae848c45cf7dea5f5498263f` |
| 入力 `Param Proof.pro` | `5e1823df85497975f85a51761dbbc87e9db2594fa1d7eb47a01dc880f03e9fe4` |
| 入力 `Velocity Arrangement.sgp` | `474a7a7009da1a41210759ba3c9e5707fc7f949e8ad32d447f3dcdfe7834f8c0` |
| 入力 `Windows Focus Baseline.pro` | `5af8367449ffdbb4ce9c66e6d34201bb96b19c8886df48c14a734184f3d9092e` |
| 入力 `EditPosition.sgp` | `5e89930a86d29878499001fc5aa84841f235cd88464d9134824db26079d07495` |
| 入力 `External Style Study.pro` | `23a548cb4d4adcf5dbabbeff3ac1c43ecaf0a7c9b3760d14fbffe44c5debfee2` |
| 入力 `External Style Segment.sgp` | `b7a3e399e6d912a2b207d076458a22a7f15bd5ae70d42a10eb55920de767c6e5` |

## 操作と表示

Treeから `Velocity Arrangement.sgp` を開き、Velocity曲線を選んでF11、Track Group Assignmentを開いた。2×と1×でTrack Groupラベル、説明、選択欄のAX矩形を比較した。英語2×の選択欄は3,468画素、1×は867画素、英語2×の開いた一覧は18,360画素がそれぞれ全画素一致した。英語2×の本文72 ptの領域では112,320画素中9,650にRGB差があり、枠と文字の描画差を含む。2行の説明はReskiaの段落配置で先行より上寄りになった。2×の診断PNGで一覧が説明と枠の手前に重なることを確認した。[操作手順](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/drive.py) · [英語1×](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/form-parameter-en-1x.txt) · [英語2×](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/form-parameter-en-2x.txt) · [英語の一覧の差分](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/popup-parameter-en-2x.txt) · [英語の診断PNG](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/native-parameter-en/diagnostic.png)

日本語でもラベル、説明、選択欄のAX矩形が先行と一致し、1×／2×の選択欄と2×の一覧は全画素一致した。フォーム全体のRGB差は1×の28,080画素中3,701、2×の112,320画素中10,888だった。説明文は既存の英語表記を引き継ぐ。日英とも、Endで32までスクロールし、EscでGroup 1を保持して選択欄へ戻った。2行目をクリックしてGroup 2を確定し、Undo／Redoと保存後の別起動で1／2／2を確認した。[日本語1×](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/form-parameter-ja-1x.txt) · [日本語2×](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/form-parameter-ja-2x.txt) · [日本語の一覧の差分](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/popup-parameter-ja-2x.txt) · [日本語の診断PNG](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/native-parameter-ja/diagnostic.png)

暗い画素の外接幅は英語ラベルが116画素、日本語ラベルが128画素で、どちらも先行と一致した。説明の最大幅は425画素から426画素、各行の上端は3画素上だった。[2×の文字位置と幅](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/ink-parameter-2x.txt)

Sequenceは `EditPosition.sgp` のSequenceトラック見出し、Styleは `External Style Segment.sgp` のStyleトラック見出しからF11で開いた。どちらも英語2×で、閉じた欄と独立パネルの一覧がそれぞれ全画素一致した。Esc後はGroup 1を保持して欄へ戻った。Sequenceは2行目を押したまま一覧が閉じてGroup 2になり、Styleは下矢印の後も一覧を表示し、ReturnでGroup 2になった。両方でUndo／Redo、保存後の別起動を確認した。[Sequenceの画素比較](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/form-sequence-en-2x.txt) · [Sequenceのマウス押下中のAX](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/native-sequence-en/confirmed-before-mouse-up.ax) · [Styleの画素比較](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/form-style-en-2x.txt) · [Styleの操作と保存](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/native-style-en/)

## 独立RIFF検査

3文書の保存SGPは先行と全バイト一致した。各入力SGPから変わったのは対象トラックの `trkh` にあるグループマスク `0x00000001` → `0x00000002` の1バイトで、Projectと参照素材のハッシュは維持した。[RIFF検査スクリプト](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/track-group-saved.py) · [RIFFとハッシュの照合](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/independent-riff-and-audio.log)

| 保存SGP | グループのオフセット | SHA-256 |
| --- | ---: | --- |
| `Velocity Arrangement.sgp` | 1860 | `4903ac23633452bfaa9014d8f54b8441ec507dbb8de74aabdb477155500a0f40` |
| `EditPosition.sgp` | 252 | `52889a28042a5e52fb1c4ac6fbbc9bbd60b611ae02045102d7be83a2b74fdc97` |
| `External Style Segment.sgp` | 252 | `beb3cc89cd31f1561f79e2cb95b61063f8f0de3a44c4bf71738dc6324cae6fc6` |

## サーフェス作成失敗と復旧

`PRODUCER_TRACK_GROUP_FORM_SURFACE_FAILURE=initial` は初回のAppKit状態表示、`resize` は同じディスプレイでの2×→1×→2×の往復中に前のReskiaフレームを保持したことをログに記録した。両試行で復旧後の埋め込み一覧は通常時と全画素一致した。フォームは1×の28,080画素が一致し、2×では112,320画素中4,717に差があり、最大RGB差は11だった。復旧後も一覧のEscと確定、フォーカス復帰、Undo／Redo、保存・別起動を通した。両試行の保存SGPは通常時と全バイト一致した。[初回のログ](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/fault-initial/runtime.log) · [倍率変更のログ](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/fault-resize/runtime.log) · [復旧後の画素比較](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/fault-render-compare.txt)

## 音声と保管

Group 2で保存した `Param Proof.pro` の作業コピーを候補ごとに別起動し、0〜6,144 tickの範囲を48 kHzのステレオ16-bit WAVに書き出した。384,000フレームのWAVは先行と全バイト一致した。SHA-256は `c4201a7d5e96715a95cb408da027a586328c6b8858a14a9e774599ebe7cd93b4`。新候補はMacBook Proのスピーカーを出力先とした48 kHzのCore Audio callbackで255回の呼び出し、初回26,624フレームのDLS生成、停止後2回ともピーク0を記録した。音響録音・聴取、倍率の異なる物理ディスプレイ間の移動、独立NSPanelを含む診断PNGは統合試験へ引き継ぐ。[WAVとCore Audioの手順](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/audio-test.zsh) · [Core Audioの結果](../../local/juce-retirement-dec01/track-group-form-proof.jv7NyO/audio/native/core.json)

署名済み候補と再現素材、保存SGP、画像、音声をCT2000X8に保管した。コピー先の署名、保存値、全ファイルのSHA-256を照合した。[保管台帳](../../local/external-storage/juce-retirement-track-group-form-2026-12-02.tsv)
