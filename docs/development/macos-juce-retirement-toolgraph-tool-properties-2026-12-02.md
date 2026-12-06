# ToolGraph DesignerのTool Properties

## 描画経路と候補

標準ReleaseのTool Propertiesは、共用の `TextChoiceContent` が背景・見出し・本文・入力枠・ボタンをReskiaで描き、専用NSViewに提示する。AppKitは文字入力・選択・フォーカスとアクセシビリティを担当する。Tool classは読み取り専用で、収まらないGUIDは従来と同じく末尾を表示し、AXには全値を出す。既存のウィンドウはモーダル結果を仲介し、ToolGraphの保存・履歴コマンドは両構成から共用する。旧 `AppOwnedAlertWindow` のTool Propertiesは比較構成だけに残る。フォーム・共用操作部品のラスタはJUCEのコンパイル依存と未定義シンボルが各0件だった。[実装](../../apps/desktop/src/editors/ToolGraphEditor.cpp#L1296) · [依存とシンボルの記録](../../local/juce-retirement-dec01/tool-properties-final-candidate/)

先行候補の実行ファイルは `b8575e4d9d7e1ff88d3ff1112a215af3c3cc33b5105ebfcfcad78652c1dd50d4`。標準Releaseのad hoc署名済みarm64 ZIPは `62b3a2757123b16adfabbc40882fa794cf0ca7c4aacccfc2045df0e60c5bd943`、空の場所へ展開した実行ファイルは `f45aa17d74caba0721fce20ae4f67d407860e727e5eb73d9b1ba82898d105ac4`、Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開後に `codesign --verify --deep --strict` を実行した。CTestは標準160件、比較構成159件が通過した。[署名候補とSHA-256](../../local/juce-retirement-dec01/tool-properties-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/tool-properties-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/tool-properties-compat-ctest.log)

## 表示と編集

`Container ToolGraph Proof.pro`（`6aebb1dced38a4d164833eb03b2f507edd99b41a1ac4e3111462f2956713312a`）を試行ごとにコピーし、`--open`、`--ui-settings`、`--monitor-probe` で起動した。Treeで `Velocity Order.tgp`（`ed2ae6ff33b669035cbfad286624f18d42186f03b11272a8950fea1aaffb5682`）を開き、割当表の列見出しをダブルクリックした。別素材では同じTGPの第1Toolの `tolh` クラスGUIDだけを `5BEF1A7A-2D65-8A4B-913A-7753954D1193` へ置き換えた。未対応ToolのフォームでクラスとPChannelを表示し、対応Toolのフォームで名前とGainも表示した。[先行候補の設定と画面](../../local/juce-retirement-dec01/tool-properties-parent-baseline-en2/) · [移行候補の設定・操作・画像](../../local/juce-retirement-dec01/tool-properties-final-full/)

英語1280 ptと日本語900 ptのそれぞれ1×／2×で照合した。各条件で両候補の対応Toolの窓が350×334 pt、未対応Toolが400×234 ptで、位置も一致した。欄とボタンの描画位置は維持し、AppKitのAX矩形はベベルの外周を含む各辺1 pt分広い。英語2×ではタイトルと本文の文字幅が対応Toolで220、181 px、未対応Toolで220、716 pxと一致した。画素差は対応Toolで467,600画素中46,961、未対応Toolで374,400画素中32,037だった。輪郭の差、入力文字の幅とベースライン、OKのフォーカス枠が残る。対応ToolのGUID欄は幅内に収まる末尾を表示する。[日英の位置・文字幅・画素](../../local/juce-retirement-dec01/tool-properties-layout.txt)

TabでOK、Cancel、Tool class、PChannels、Name、Gainを一周し、Tool classで文字入力してもGUIDを保持した。編集中のEscでファイル一式を保持した。範囲外Gain、重複PChannel、重複名の警告を閉じると元の値を再表示した。AllからNoneへ切り替え、次に1, 2を割り当て、名前 `Velocity Pair` とGain `0.62500000` を保存した。UndoとRedoでそれぞれの保存値を再現し、別プロセスでも復元した。未対応ToolでPChannel 2を保存し、同じクラスとペイロードを別プロセスで読み戻した。[先行候補の操作・保存](../../local/juce-retirement-dec01/tool-properties-reference/) · [移行候補の警告・履歴・保存](../../local/juce-retirement-dec01/tool-properties-final-full/)

## 診断と復旧

`--snapshot-project-choice` で表示中のフォームから700×668 pxの診断PNGを採取した。SHA-256は `76dc447331616c9ccf2ef8020fe874ac453f40dbb19b91c02349c5242e0c9cdb`。通常画面との差は467,600画素中648で、各チャンネルの差は1階調以下だった。`PRODUCER_TOOL_PROPERTIES_SURFACE_FAILURE=initial` では初回にAppKitの状態表示が出て、Reskiaの表示へ復旧した。復旧後はGainを入力してEscで取り消し、再度開いて確定・保存し、Undoで入力TGPに戻した。[診断画像と通常画面](../../local/juce-retirement-dec01/tool-properties-diagnostic/) · [初回失敗の画面と復旧後の履歴](../../local/juce-retirement-dec01/tool-properties-initial/)

`PRODUCER_TOOL_PROPERTIES_SURFACE_FAILURE=resize` では、同じ画面を2×→1×→2×に変更した。再作成に失敗した際は前のReskiaフレームを保持し、2×へ戻った画面は往復前と467,600画素すべて一致した。復旧後にGainを確定・保存し、Undoで入力TGPに戻した。[倍率往復時の画面・ログ・保存値](../../local/juce-retirement-dec01/tool-properties-resize/)

共用するAudioPath DesignerのFileOutputとWaves ReverbのEffect Propertiesを開き、読み取り専用のEffect Type、名前欄、ボタンと取消しを再確認した。[AudioPathの再試験](../../local/juce-retirement-dec01/tool-properties-shared-effect-regression/)

## RIFFと音声

独立RIFF読取りで、None保存に `off ` があり、再割当後は第1ToolのPChannelが1, 2、第2Toolが1であることを確認した。第1Toolは `UNAM` が `Velocity Pair`、`data` 内のGainが0.625だった。先行候補と移行候補でNone、編集、Undo、Redo、未知GUIDの素材と割当変更後のTGPが全バイト一致した。未知Toolのクラスとペイロード、第2ToolのRIFFを維持した。[RIFFと保存結果](../../local/juce-retirement-dec01/tool-properties-audio/summary.json)

独立TGPを保存した状態では、両候補の0〜3,072 tick、48 kHzステレオ96,000フレームの範囲WAVが全状態で同じだった。SHA-256は `12ad8f006c36f7022b2f629fa9354696828a592d22ed2a31bb9777617093bf6e`。両候補ともMacBook Proのスピーカーを使った48 kHzのCore Audioで再生・Stop・再演奏し、有音は53,204フレーム、2回のStop後のピークは0だった。[独立TGP保存後のWAVとコールバック](../../local/juce-retirement-dec01/tool-properties-audio/summary.json)

続けてAssign to Primaryで、編集済みのToolGraphを `Alias Arrangement.sgp` に組み込み、両候補で保存した。SGPのSHA-256は両候補とも `7a7eb221c2b55aae1e1f0305c3a04dc5dc337c3764a4c386d27760fe5e55f5ea` で、独立TGPと同じチャンクを含む。別起動で書き出した同じ範囲のWAVは、初期、None、編集済み、未知Toolそれぞれで両候補が全バイト一致した。編集済みのSHA-256 `85b979e1667b23203c6b786fedf072475b96936d34c6f101bdf8a928e37a9215` は初期とNoneの両方から変化した。実機Core Audioでは先行274、移行254コールバックを採取し、ピークは両方0.009934675879776、2回のStop後は0だった。音響録音・聴取と倍率の異なる物理ディスプレイ間の移動は最終統合で確認する。[割当・保存・別起動のWAVとCore Audio](../../local/juce-retirement-dec01/tool-properties-assigned-audio/summary.json)
