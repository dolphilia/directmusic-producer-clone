# Add Parameterの親フォーム

## 描画と候補

標準Releaseは背景と2つの枠、Stage／Object／PChannels／Parameterのラベル、DMOs／ToolsのラジオとOK／Cancelを専用Reskia面に提示する。3つの候補欄は既存の専用面を使い、親の面にはその領域を含めない。PChannelsはAppKitの読み取り専用フィールドで値とアクセシビリティを提供し、Reskiaの簡易ベベルを使う。StageやObjectを切り替えたときに値、ParameterとOKの有効状態を更新する既存処理は共用する。標準Releaseの親フォームから旧描画と読み取り専用のJUCE TextEditorを外した。[親フォーム](../../apps/desktop/src/editors/AddParameterDialog.h) · [候補欄の先行受入](macos-juce-retirement-add-parameter-2026-11-30.md)

先行候補の実行ファイルは `9b9cfe04fff268ae38a911d065cd4d1ca4e8b6ca0d39e17edb98c95d103f69fe`。標準Releaseのad hoc署名済みarm64 ZIPは `4819c23bb43202483259bba9573eb896a2327902a245e021809454593b1a1e16`、新規展開した実行ファイルは `6071c62f1b0e21f85d3a4cfcbfe58f45f149ff4c7b913d007e86b4b16ba678e8`、同梱Reskiaは `f921f0b1c0ceb420b7ed676a2e8eceeadbd1b95ff70075544b8b7da61c94db0d`。展開後に署名を検証した。標準160件と比較構成159件のCTestが通過した。[候補とコンパイル依存](../../local/juce-retirement-dec01/add-parameter-parent-final-candidate/) · [標準CTest](../../local/juce-retirement-dec01/add-parameter-parent-final-release-ctest.log) · [比較構成CTest](../../local/juce-retirement-dec01/add-parameter-parent-final-compat-ctest.log)

## 操作と保存

Toolsの素材は `Param Proof.pro`（`5e1823df85497975f85a51761dbbc87e9db2594fa1d7eb47a01dc880f03e9fe4`）の `Velocity Arrangement.sgp`（`a71c458fd5bac3af074e6be039791e6d02c259ef6991b94590fc053dff82d997`）。Velocity曲線の右クリックメニューから開いた。DMOsの初期状態はSegmentのAudioPath、Waves Reverb / Buffer 2で、ParameterとOKが無効だった。Stage一覧をEscで閉じ、ラジオをクリックと左右キーで往復した。ToolsのSegment ToolGraphで2個目のVelocity Toolを選ぶとPChannelsに10とVelocity Gainを表示した。PChannelsへの文字入力で値が変わらないことを確認した。Cancelで素材のハッシュを保持し、再度開いてVelocity Gainを確定した。Undo／Redo、保存と別起動を照合し、保存SGPは先行と全バイト一致した。SHA-256は `22a46ed3a563a2ee22480612d17ee437315f9e2b6313571f9425ac3d5ebb1f02`。[先行の画面と保存](../../local/juce-retirement-dec01/add-parameter-parent-old-tools-en2/) · [標準候補の画面と保存](../../local/juce-retirement-dec01/add-parameter-parent-final-tools-en2/)

Echoの素材は `Case.pro`（`8c6a27cef1f122f5672b442a81f74af5d1eca099155666d4676ee1b5bcaf583f`）の `SfxAlarm.sgp`（`9bae2902087344ec7211444e09655cbb9722aac0ed57b9b53e1c04badd2e3a51`）。Echo曲線から開き、Parameter一覧のEscでWetDryMixを保持した。Feedbackを選び、Cancelで素材を保持した。同じ入口からFeedbackを確定し、Undo／Redo、保存と別起動を照合した。保存SGPは先行と全バイト一致し、SHA-256は `0287c25ca3757006a0b08c1b152cd262d683820afd393ab63c4f570b68f4c8e0`。[先行のEcho](../../local/juce-retirement-dec01/add-parameter-parent-old-echo-en2/) · [標準候補のEcho](../../local/juce-retirement-dec01/add-parameter-parent-final-echo-en2/)

## RIFFと音声

独立したRIFF検査では、ToolsがPChannel 10のVelocity Gain、EchoがPChannel 11のFeedbackを1件ずつ追加し、曲線は空のまま保存したことを確認した。Toolsの音声用作業コピーは、既存DLSのGUIDに `Velocity PCM.dlp` の相対パスを両候補で同じように補ってから起動した。0〜6,144 tickのToolsは384,000フレーム、0〜2,248 tickのEchoは70,237フレームで、編集前・編集後とも各素材の新旧WAVが全バイト一致した。両入口・両候補で実機48 kHzのCore Audio callbackに信号と再演奏があり、両Stopのピークは0だった。音響録音・聴取と物理画面間の倍率移動は全体受入へ引き継ぐ。[独立RIFF・範囲WAV・実機Core Audio](../../local/juce-retirement-dec01/add-parameter-parent-audio/summary.json)

## 表示・診断・復旧

日英1×／2×で396×218 ptの窓、初期の無効状態、一覧の重ね順とボタンを照合した。Toolsの英語2×では初期画像の345,312画素のうち7,840画素、Velocity Gainを選んだ画像の7,508画素に差があった。同じ状態のStage欄19,944画素は全画素一致した。PChannelsの数値10は先行と文字幅が一致し、上端が2×で5 px下がった。[画素の比較](../../local/juce-retirement-dec01/add-parameter-parent-layout.txt)

診断PNGは792×380 px、SHA-256は `ba253f89223f50acb6621baec78b246108c69750e832769d8273f76d6fd49dc8`。同じ初期状態の通常画像からタイトルバーを除いた内容との画素差は5,274／300,960だった。Toolsの初回サーフェス失敗ではAppKitの状態表示を採取した。Echoでは2×→1×→2×で失敗を注入し、直前のReskiaフレームの保持と2×への復帰後のAX全出力の一致を確認した。窓内容の最大RGB差は7だった。両条件で復旧後にTabと矢印キーを使い、通常試行と同じレーンを保存して別起動した。[診断PNG](../../local/juce-retirement-dec01/add-parameter-parent-final-diagnostic-window/) · [初回の復旧](../../local/juce-retirement-dec01/add-parameter-parent-final-initial/) · [倍率変更の復旧](../../local/juce-retirement-dec01/add-parameter-parent-final-resize/)
