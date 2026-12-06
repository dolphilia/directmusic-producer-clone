# AudioPathのAdd/Remove Busesの比較基準

段階2の1bで、旧描画が残る利用可能バスと使用中バスの2一覧を英語1280 pt・2×で採取した。比較用の署名済み候補は実行ファイル `587ffebb567dc5b6767352e6f4da42e01d64ffda3d7581cfbd0a1c1436dbc64f`、ZIP `d0028e71fedecabcaccbbc85ee9fda540c2f8d331458008a476a0d37620e9f9f`。既存のバス編集試験のbaselineから別作業コピーを作り、 `--open`、`--ui-settings`、`--monitor-probe` と画面比較用のAppKit・Reskia設定で開いた。[素材の来歴](reconstruction-r7-audiopath-buses-2026-11-12.md) · [入力の全ハッシュと起動設定](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-baseline-retry-en2/>)

Treeの `Bus Study.aup` を開き、AudioPath Designerの入力BufferのBusセルを選び、ReturnでAdd/Remove Busesを開いた。左右の一覧の行は148×21 pt。利用可能側の6行と使用中のLeft／Right、Reverb Sendを選択した状態でのAddの無効を記録した。LeftをRemoveしてResetし、Escで開く前の全ファイルのハッシュを保持した。再度開いてLeftをRemoveし、Rightのみを確定して保存した。Undoは全ファイルが元の状態と一致し、Redoは変更保存と一致した。[操作、矩形、フォーカス、画像と保存値](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-baseline-retry-en2/>) · [再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/probe-audiopath-bus-lists.py>)

| 対象 | SHA-256 |
|---|---|
| 入力Project `Bus Routing Proof.pro` | `c012f4c53dcebf9d97d979c7019aba7baab1d06b17cf88f930b793777f9fd41b` |
| 入力 `Bus Study.aup` | `50f80ac1294316403181fb3188e678be37f31de4cd42f886d2304a3e8e049bf1` |
| 確定後の `Bus Study.aup` | `b92f8e092ae6b736f3fdfec7d03837d06f8b345d6f58fe45faea3b70cd399a1a` |

確定後のRIFFの `bsid` は1件で値は1（Right）。比較候補のログに `AudioPath list background` と `AudioPath bus dialog rows` があり、旧描画から親窓への合成を確認した。[旧描画のログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-baseline-retry-en2/normal.log>) · [計画の再開地点](../plans/macos-juce-rendering-retirement-plan.md#現在の再開地点)

## 2一覧の移行とビルド

利用可能と使用中の各一覧で、背景、行、選択を `ChoiceListPaint`、文字・省略をSkParagraphへ渡し、専用のAppKitビューに提示した。既存のListBoxは矩形、選択、キー、AXとツールチップの文字列を仲介する。データを持つ既存フォーマットの長い一覧には `NativeScrollbar` を使用する。Sendは既存の選択と追加無効を保持し、選択時は白、通常時は灰色で表示する。ボタン、見出し、親のアラート、ツールチップの提示には別の描画経路が残る。[一覧ホスト](../../apps/desktop/src/editors/AudioPathEditor.cpp#L195) · [共用部品の描画](../../apps/desktop/src/appearance/ChoiceListPaint.cpp)

| 対象 | SHA-256 |
|---|---|
| 作業候補のarm64実行ファイル | `ab5d46f6ee5095b0beb97d38d3179c64e1ead591b287768f01a52cb509d46c11` |
| 作業候補ZIP | `1c9896744746a3bdd34942c4991a0587f32ac1abc7166568ea3e87d2905e627f` |
| 固定Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |

署名済みZIPを空の場所に展開し、arm64とアドホック署名を確認した。標準Releaseの全160 CTestと比較構成の全159 CTestが成功した。作業候補の一覧の旧描画コールバックは、行と背景ともに即座に戻る。実行ログで `AudioPath bus dialog rows` は0回だった。描画アーカイブの未解決シンボルと共用描画・組版オブジェクトの依存にJUCE参照は0件だった。[候補、署名と標準CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/audiopath-bus-lists-native/>) · [比較構成CTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-audiopath-bus-lists-native-ctest.log>) · [旧コールバックの逆アセンブル](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/audiopath-bus-lists-native/old-paint-callbacks.txt>)

## 通常表示、編集と保存

英語1280 pt・2×と日本語900 pt・2×で、6つの候補と左右の行矩形、クリック、重ね順、キー操作とフォーカスを照合した。Reverb Sendをクリックし、下矢印でChorus Sendに進んでもAddは無効だった。両バスを削除するとOKとRemoveが無効になり、MonoとStereoを空一覧から追加すると従来どおり1行と2行になった。Reset、取り消し、Rightのみの確定・履歴・保存と別起動を比較した。Rightのみの編集では標準Bufferからユーザー定義Bufferに変換される際のGUIDを揃えるとAUPの全バイトが一致した。RIFFのチャンネル数2、`bsid=1`、PChannelのルートと未知チャンクを照合した。[比較候補の画像と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-reference-en2/>) · [英語2×の作業候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-native-en2/>) · [日本語2×の作業候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-native-ja2/>)

2×の初期画像では各92,352画素のうち利用可能側で3,552画素、使用中側で688画素に差があり、文字の範囲に収まった。英語2×の通常色5行で文字幅と左端は一致し、上端は0〜1画素差だった。`--snapshot-audiopath-choices` で1,014×598画素のAppKit内容を撮影し、通常画面との差は利用可能側12,068画素、使用中側12,155画素で最大RGB差2だった。[字形の測定](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-list-glyphs-en2.txt>) · [診断PNGと通常画面](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-native-en2/>)

同じ操作を英語1280 pt・1×と日本語900 pt・1×でも照合した。4条件で行とボタンの位置・寸法・有効状態、キーとフォーカス、取消し、履歴と別起動が一致した。1×の初期画像は各23,088画素のうち利用可能1,497画素、使用中290画素に輪郭差があった。[英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-native-en1/>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-native-ja1/>) · [再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-audiopath-bus-lists-ui.py>)

## サーフェスの失敗と復旧

`PRODUCER_AUDIOPATH_BUS_LIST_SURFACE_FAILURE=initial` で両一覧の最初のサーフェス作成を失敗させ、両側のAppKit状態表示を撮影した。別試行では `resize` で同一画面を2×→1×→2×と切り替え、前のReskiaフレームを2一覧が保持した。往復後は両一覧の各92,352画素が完全に一致した。両試行で復旧後に選択、Mono／Stereo、履歴、Rightのみの保存と別起動まで通常試行と同じ結果を確認した。[初回の状態表示](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-native-initial-fault/>) · [倍率往復と保存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-native-resize-fault/>)

## 既存データの長い一覧

Rightに確定した比較候補のAUPの `bsid` を既存ID 32〜43の12件に差し替え、両候補で同じ素材を開いた。生成AUPのSHA-256は `744d6e14f6456f69242d4ee42035fd3e23b89cd9546bf35295cb7bdc16bf643b`。使用中の一覧をホイールで先頭から末尾へ移動して戻した。上下端の行、矩形・フォーカス・スクロールバーは一致し、初期の使用中一覧では92,352画素中3,246画素に文字の差があった。OKで閉じた後の無変更保存で4ファイルのバイトを全て保持した。[入力生成と操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-audiopath-bus-unknown-list.py>) · [旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-unknown-reference/>) · [作業候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-unknown-native/>)

## 埋め込みAudioPath

Treeの `Bus Cue` を展開して子のAudioPathを開き、入力BufferのBusセルから同じ一覧を表示した。Leftを外した状態でEscを押すと全素材のハッシュを保持した。Rightのみを確定して保存すると `Bus Cue.sgp` が更新され、独立した `Bus Study.aup` は保持された。別起動で埋め込み側にRightを復元した。両候補のSGPからDMAPを独立に読み出し、新規BufferのGUIDを揃えると一致した。SGPのDMAP以外のバイトは元のままで、画面の位置、クリック領域とフォーカスも一致した。[旧候補の埋め込み試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-reference-embedded-confirmed/>) · [作業候補の埋め込み試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-native-embedded-confirmed/>)

## 範囲WAV、Core Audioと共用入口

独立したAudioPathのRightのみの編集を両候補でAssign to Primaryで適用し、Save ProjectとSegmentの保存確認を通じて保存した。確定後のDMAPは候補ごとにAUPと一致した。0〜3,072 tickを48 kHz・16 bit・ステレオで書き出すと、96,000フレームのWAVはSHA-256 `13d478ef5632c1e4b15b3723a813de239339aced07e6ccbaa729cf6b03ca3b97` で一致した。左は全サンプル0、右は元のStereo出力の右と全サンプルが一致した。別起動後の実機再生は両候補とも48 kHz・512 frames、DLS 48,000 frame、非無音47,400 frame、ピーク0.01301で、外部コールバック欠落・締切超過・配送欠落は各0件だった。[旧候補の範囲WAVと実機](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-reference-audio-confirmed/>) · [作業候補の範囲WAVと実機](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-native-audio-confirmed/>) · [RIFF、PCM、画面の照合結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-verification.json>)

診断入口を共用するAdd Buffer、Insert Effect、Insert Sendの欄と候補一覧も英語2×で旧・新の候補を比較した。計6画像は全画素一致し、取り消し後の全素材ハッシュを保持した。[共用入口の旧候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-combo-reference/>) · [共用入口の作業候補](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/audiopath-bus-lists-combo-regression/>)

候補 `ab5d46f6…` で2一覧の描画を受け入れた。物理ディスプレイ間の移動と音響録音・聴取は統合試験に引き継ぐ。[計画の再開地点](../plans/macos-juce-rendering-retirement-plan.md#現在の再開地点)
