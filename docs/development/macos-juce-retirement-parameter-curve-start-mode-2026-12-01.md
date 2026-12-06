# VelocityカーブのStart ModeのJUCE描画退役

段階2の1bで、VelocityカーブのStart ModeをTypeと同じ `ClassicComboPaint`、SkParagraph、`ClassicChoicePopup` に接続した。標準macOS ReleaseではAppKitが専用面を提示し、一覧では選択行が閉じた欄に重なる。 `ProducerProperties::Row` は既存の値と履歴を引き継ぎ、`param.flags` の0、1、2を編集処理へ渡す。準備済みの行を別のプロパティに再利用するときは一覧を閉じる。JUCEのコンボは比較構成と他の汎用行に残る。EchoのTypeと開始条件は専用フォームにある。[欄と診断入口](../../apps/desktop/src/editors/ProducerProperties.cpp) · [AppKitの提示](../../apps/desktop/src/appearance/ClassicChoicePopup_mac.mm)

## 候補と素材

| 対象 | SHA-256 |
|---|---|
| 比較実行ファイル | `f93b3cfaa7f254673181c07310db3492ae6b5d305da067a93270d7c8518d91b5` |
| 比較ZIP | `b5dd5543c15cf68813d15719572f42d689f82abe6edc3420a5b0b0b902a51784` |
| 新実行ファイル | `562e83d11090a76a552d23fb43a76736bbdf8ab289a8cc03c97a9073cba11e50` |
| 新ZIP | `2ca1c9af06766c1f5e3feae25ffd6e328cef0d7bae67e1d04afb07b22f8e66bc` |
| 固定Reskia | `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d` |
| Param Proof.pro | `5e1823df85497975f85a51761dbbc87e9db2594fa1d7eb47a01dc880f03e9fe4` |
| Velocity Arrangement.sgp | `474a7a7009da1a41210759ba3c9e5707fc7f949e8ad32d447f3dcdfe7834f8c0` |
| Velocity PCM.dlp | `b0e6fcc0d01496a2adf6b53429d4bd17c4ffcbb8151450bfecf6622d8d68e89d` |
| 比較のUI設定 | `a2bd2538cf35ba8fc63b159d4acba7eccd7f23f86c444014b5a9e8c4af5f8a15` |

アドホック署名済みZIPを空の場所に展開し、`codesign --verify --deep --strict` とarm64を確認した。標準Releaseの全160 CTestとReskia無効の比較構成の全159 CTestに合格した。専用描画ターゲットの `ClassicComboPaint.cpp` と `ClassicChoicePopup_mac.mm` のコンパイル依存にJUCEヘッダーは0件。未stripの `libproducer_sequence_raster.a` にJUCEの未定義シンボルは0件だった。[新候補、署名とコンパイル依存](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/parameter-curve-start-mode-native/>) · [比較構成のCTest](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/compat-parameter-curve-start-mode-ctest.log>)

## 英語1280 pt・2×の通常操作と診断

両候補に3素材の別作業コピーを用意した。`--open`、`--ui-settings`、`--monitor-probe` で起動し、画面試験では `PRODUCER_APPKIT_WINDOWS`、`PRODUCER_APPKIT_RESKIA_FRAME`、`PRODUCER_RESKIA_CONTROLS`、`PRODUCER_RESKIA_EDITORS`、`PRODUCER_RESKIA_TRACE` を `1` に設定した。画面試験は音声ハードウェアを開かない試験用ライブラリを使う。Treeから `Velocity Arrangement.sgp` を開いてVelocityカーブを選び、F11でPropertiesを出し、Typeの下へスクロールする。[通常操作と保存の再現手順](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/compare-parameter-curve-start-mode.py>)

欄は両候補で `899,498,370,24` pt。Stored Valueが選択済みの一覧は `899,496,370,70` ptで、Stored Value、Start From Current、Neutral Valueの順序と各22 ptのクリック領域が一致した。Start From Currentを選んで開くと一覧の上端が22 pt上がり、選択行が欄の位置に重なった。初回の旧・新比較では欄35,520画素中1,025画素、一覧103,600画素中2,416画素にRGB差があり、差分はそれぞれ文字、文字とチェックの範囲に収まった。 `--snapshot-alert-choices` の診断PNGと通常のAppKitパネルの差は103,600画素中240画素で最大RGB差1だった。[旧候補の画像とログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-start-mode-edit-old-en2/>) · [新候補の画像・実行ログ・診断PNG](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-start-mode-edit-new-en2/>) · [矩形と画素差](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-start-mode-report-en2.json>)

EscでStored Valueとフォーカスを保持した。Start From CurrentとNeutral Valueを順に選び、各選択で保存した。Undo 2回で1と0、Redo 2回で1と2を照合し、別起動でNeutral Valueを確認した。独立RIFF比較で変わるのは `prcc` のフラグだけで、Linear、tick 0〜1536、端点0.25／0.75を維持した。最終保存SGPのSHA-256は両候補とも `072d07bda73434870efc54b246dd30c7ae8765ec55c6260cf21c65d71ae60251`。[独立RIFF照合](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/verify-parameter-curve-start-mode.py>)

## 日英900／1280 pt・1×／2×と復旧

4条件で欄・一覧の矩形、3候補の順番・クリック領域と重ね順、Escとフォーカス復帰を比較した。各条件で作業ファイルと保存・Undo／Redo・別起動の全ハッシュが一致した。日本語の欄は `519,498,370,24` pt、一覧は `519,496,370,70` pt。2×で測定した日本語の閉じた欄と3候補の文字幅は旧・新で一致した。英語2×は文字幅の差が最大1画素だった。配置と別に、輪郭とフォーカス線の画素差を画像に記録した。[英語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-start-mode-report-en1.json>) · [日本語1×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-start-mode-report-ja1.json>) · [日本語2×](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-start-mode-report-ja2.json>) · [日本語の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-start-mode-glyph-bounds-ja2.txt>) · [英語の文字幅](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-start-mode-glyph-bounds-en2.txt>)

英語2×で `PRODUCER_COMBO_SURFACE_FAILURE` と `PRODUCER_COMBO_POPUP_SURFACE_FAILURE` を `initial` に設定し、AppKitの `Choices unavailable` を撮影した。倍率往復の試験では両変数を `resize` にし、メイン窓は既定のホスト設定を使った。2×→1×→2×の往復で前のReskiaフレームが保持されたログを確認した。復旧後の2×一覧は往復前と矩形と103,600画素がすべて一致した。両試験とも復旧後に2つの値に変更し、履歴、保存・別起動のファイルハッシュが通常試験と一致した。[初回失敗・復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-start-mode-initial-failure-en2/>) · [倍率変更・復旧](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-start-mode-resize-failure-en2/>)

## 未知値・音声とTypeの再試験

フラグだけを99にしたSGPのSHA-256は `397867abf9565da092b30cfd2816db021faebffc2584f32790e13e6ac084b1da`。両候補で英語2×のPreserved: 99を確認した。既知値への変更と保存、Undoで99への復帰、Redo後の別起動を照合した。[未知値の比較](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-start-mode-report-preserved-en2.json>)

0〜6144 tickの48 kHz・16-bitステレオWAVは各384,000フレーム。保存値0、1、2のそれぞれで旧・新が全バイト一致した。値1と2の出力はこの素材では同じで、SHA-256は `eb531c40e4ef147722614db9bf136431dd95085f858e09d4cc3e022f1a4c293d`。保存値2の通常再生をCore Audioで確認し、両候補で自然終了、DLS 384,000フレーム、非無音372,000フレーム、コールバック欠落・期限超過・ルーティング欠落は各0件だった。実機試験では画面試験用の音声ライブラリを外した。[WAVとCore Audioの結果](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-start-mode-audio/report.json>)

共用する行と診断入口の変更に対し、受入済みTypeを英語2×で再試験した。直前の候補との通常画像4枚、配置、クリック領域、Esc、履歴、保存と別起動が一致した。同じAppKitサーフェスの診断PNGとの最大RGB差は1だった。[Typeの再試験](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-curve-type-report-start-mode-regression-en2.json>) · [Typeの診断PNGと実行ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-start-mode-type-regression-en2/>)

英語2×では、Esc後にReturnで一覧を開き、下矢印とReturnでStart From Currentを確定した。旧・新の結果は、両方の保存値、二段のUndo／Redoと別起動を含む全段階で、マウス操作の作業ファイルのハッシュと一致した。標準ReleaseのVelocityのStart Modeを受け入れた。次はEchoの専用フォームで、SfxAlarmの時計時刻のカーブからTypeを照合する。[旧のキー操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-start-mode-keyboard-reference-en2/>) · [新のキー操作](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/transport-retirement-tests/dls-region-wave-tests/parameter-start-mode-keyboard-en2/>)

当日の実機でオンラインの物理画面は1台だった。倍率の異なる物理ディスプレイ間の移動と音響録音・聴取は統合試験で照合する。製品全体の未strip実行ファイルには旧JUCE描画のシンボルが残る。[画面とバンドルの監査ログ](</Volumes/RTL9210B-CG/directmusic-producer-clone/scratch/juce-retirement.ve8TlH/parameter-curve-start-mode-native/>)
